#pragma once

#include "IntervalPlanner.h"
#include "LugSession.h"
#include "Notes.h"
#include "Presets.h"
#include "StrikeAnalyzer.h"
#include "StrikeAverager.h"
#include "Types.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace drumtuna
{

enum class Mode
{
    Strike, // strike near the center: fundamental, averaged over consecutive strikes
    Lugs    // strike near each lug in turn: deviation of every lug from the mean
};

struct EngineSettings
{
    DrumType drum = DrumType::RackTom;
    Mode mode = Mode::Strike;
    int lugCount = 6;
    int strikesPerLug = 2;
    int strikesToAverage = 4;
    double thresholdDb = 18.0;
    KitSlot slot = KitSlot::Tom1;
    KitSlot referenceSlot = KitSlot::Tom1;
    IntervalScheme scheme = IntervalScheme::Fourths;
    bool snapToNotes = true;
    double a4Hz = defaultA4Hz;

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wfloat-equal"
#endif
    bool operator==(const EngineSettings&) const = default; // exact on purpose: any change re-applies
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
};

enum class CommandType
{
    ResetAverage,
    SelectLug,
    ResetLugs,
    ClearSlot,
    ClearKit,
    RestoreKit
};

struct Command
{
    CommandType type = CommandType::ResetAverage;
    int index = 0;
    std::array<double, numKitSlots> kitHz {};
    std::uint64_t id = 0; // lets the sender tell when the engine has applied it
};

struct StrikeInfo
{
    bool valid = false;
    double hz = 0.0;
    double confidence = 0.0;
    double levelDb = -300.0;
    bool clipped = false;
    bool glideCorrected = false;
    double timeSec = 0.0;
};

struct EngineSnapshot
{
    std::uint64_t strikeCount = 0; // every detected strike, valid or not
    std::uint64_t lastCommandId = 0;
    double timeSec = 0.0;
    double inputLevelDb = -300.0;
    double noiseFloorDb = -300.0;
    bool clipping = false; // clipped during the last second
    bool capturing = false;

    StrikeInfo lastStrike;

    int averageCount = 0;
    int averageCapacity = 0;
    double averageHz = 0.0;
    double averageSpreadCents = 0.0;
    std::array<double, StrikeAverager::maxStrikes> averageStrikesHz {}; // the strikes in the average, oldest first

    int lugCount = 0;
    int strikesPerLug = 0;
    int currentLug = 0;
    std::array<LugState, maxLugs> lugs {};
    double lugMeanHz = 0.0;
    double lugSpreadCents = 0.0;

    std::array<SlotTarget, numKitSlots> kit {};
};

// Everything the analysis thread runs: strike analysis, averaging, lug sessions and kit planning.
// Not thread safe: settings, commands and process() must come from the same thread.
class Engine
{
public:
    // A pause longer than this between strikes (a key being turned) starts a new average.
    static constexpr double restartAfterSec = 3.0;

    void prepare(double sampleRateHz)
    {
        analyzer.prepare(sampleRateHz);
        levelFallPerSample = 24.0 / sampleRateHz;
        state = {};
        lastValidStrikeSec = -1.0e9;
        applySettings(true);
    }

    void setSettings(const EngineSettings& newSettings)
    {
        if (newSettings == settings)
            return;

        const bool restart = newSettings.drum != settings.drum || newSettings.mode != settings.mode
                             || newSettings.lugCount != settings.lugCount;
        const bool otherDrum = newSettings.slot != settings.slot;
        settings = newSettings;
        if (otherDrum)
            averager.reset(); // strikes on the next drum must not blend with the previous one
        applySettings(restart);
    }

    const EngineSettings& currentSettings() const { return settings; }

    void apply(const Command& command)
    {
        switch (command.type)
        {
            case CommandType::ResetAverage:
                averager.reset();
                break;
            case CommandType::SelectLug:
                lugs.select(command.index);
                break;
            case CommandType::ResetLugs:
                lugs.reset();
                break;
            case CommandType::ClearSlot:
                if (command.index >= 0 && command.index < numKitSlots)
                    kitHz[static_cast<std::size_t>(command.index)] = 0.0;
                break;
            case CommandType::ClearKit:
                kitHz.fill(0.0);
                break;
            case CommandType::RestoreKit:
                kitHz = command.kitHz;
                break;
        }
        state.lastCommandId = command.id;
        updateLugReference();
        publishAverage();
        publishLugs();
        replan();
    }

    void process(const float* x, std::size_t n)
    {
        float peak = 0.0f;
        for (std::size_t i = 0; i < n; ++i)
            peak = std::max(peak, std::abs(x[i]));

        const double blockDb = toDecibels(static_cast<double>(peak));
        state.inputLevelDb = std::max(blockDb, state.inputLevelDb - levelFallPerSample * static_cast<double>(n));

        analyzer.process(x, n, [this](const StrikeResult& result) { onStrike(result); });

        state.timeSec = analyzer.timeSec();
        state.clipping = state.timeSec - analyzer.lastClipTimeSec() < 1.0;
        state.noiseFloorDb = analyzer.noiseFloorDb();
        state.capturing = analyzer.isCapturing();
    }

    const EngineSnapshot& snapshot() const { return state; }

private:
    void applySettings(bool restart)
    {
        averager.setLength(settings.strikesToAverage);
        lugs.configure(settings.lugCount, settings.strikesPerLug);
        if (restart)
        {
            averager.reset();
            lugs.reset();
        }
        updateLugReference();
        publishAverage();
        publishLugs();
        replan();
    }

    void updateLugReference()
    {
        const auto target = settings.mode == Mode::Lugs ? AnalysisTarget::LugMode : AnalysisTarget::Fundamental;
        analyzer.setConfig(makeConfig(settings.drum, target, settings.thresholdDb, lugs.meanHz()));
    }

    void onStrike(const StrikeResult& result)
    {
        ++state.strikeCount;
        state.lastStrike = { result.valid, result.frequencyHz, result.confidence, result.levelDb,
                             result.clipped, result.glideCorrected, result.onsetTimeSec };
        // A clipped strike is shown, flagged, and never counted: its pitch cannot be trusted.
        if (! result.valid || result.clipped)
            return;

        if (settings.mode == Mode::Strike)
        {
            if (result.onsetTimeSec - lastValidStrikeSec > restartAfterSec)
                averager.reset();
            averager.add(result.frequencyHz);
            if (averager.count() > 0)
                kitHz[static_cast<std::size_t>(settings.slot)] = averager.averageHz();
            publishAverage();
            replan();
        }
        else
        {
            lugs.add(result.frequencyHz);
            updateLugReference();
            publishLugs();
        }
        lastValidStrikeSec = result.onsetTimeSec;
    }

    void publishAverage()
    {
        state.averageCount = averager.count();
        state.averageCapacity = averager.capacity();
        state.averageHz = averager.averageHz();
        state.averageSpreadCents = averager.spreadCents();
        state.averageStrikesHz.fill(0.0);
        averager.strikesHz(state.averageStrikesHz);
    }

    void publishLugs()
    {
        state.lugCount = lugs.lugs();
        state.strikesPerLug = lugs.strikesPerLug();
        state.currentLug = lugs.currentLug();
        state.lugs = lugs.states();
        state.lugMeanHz = lugs.meanHz();
        state.lugSpreadCents = lugs.spreadCents();
    }

    void replan()
    {
        state.kit = planIntervals(kitHz, settings.referenceSlot, settings.scheme, settings.snapToNotes, settings.a4Hz);
    }

    EngineSettings settings;
    StrikeAnalyzer analyzer;
    StrikeAverager averager;
    LugSession lugs;
    std::array<double, numKitSlots> kitHz {};
    EngineSnapshot state;
    double levelFallPerSample = 0.0;
    double lastValidStrikeSec = -1.0e9;
};

} // namespace drumtuna
