// Accuracy report of the analysis engine on synthetic drum strikes (Monte Carlo, fixed seeds).
//
//   synth_report            all scenarios, Markdown table on stdout
//   synth_report clean      only the clean single-mode grid

#include "TestSignals.h"

#include <drumtuna/Engine.h>
#include <drumtuna/Presets.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

using namespace drumtuna;

namespace
{

struct Trial
{
    std::vector<float> signal;
    double rate = 48000.0;
    DrumType drum = DrumType::RackTom;
    std::vector<double> truthsHz; // any of these counts as correct; the nearest is used
};

struct Row
{
    std::string name;
    int runs = 0;
    int detected = 0;
    std::vector<double> errorsCents;
    double sumAbsHz = 0.0;
    std::string note;
    int clipped = 0; // detected strikes flagged as clipped
};

double pickRate(synth::Random& random)
{
    static constexpr double rates[] { 44100.0, 48000.0, 96000.0 };
    return rates[random.next() % 3];
}

Row runScenario(std::string name, int runs, const std::function<Trial(synth::Random&)>& make)
{
    Row row { std::move(name), runs, 0, {}, 0.0, {}, 0 };
    for (int run = 0; run < runs; ++run)
    {
        synth::Random random(1000 + static_cast<std::uint64_t>(run) * 7919);
        const auto trial = make(random);
        const auto results = test::analyze(trial.signal, trial.rate, makeConfig(trial.drum, AnalysisTarget::Fundamental, 18.0));
        if (results.size() != 1 || ! results[0].valid)
            continue;

        ++row.detected;
        if (results[0].clipped)
            ++row.clipped;
        double best = 1.0e9;
        double bestHz = 0.0;
        for (const double truth : trial.truthsHz)
        {
            const double error = centsBetween(truth, results[0].frequencyHz);
            if (std::abs(error) < std::abs(best))
            {
                best = error;
                bestHz = truth;
            }
        }
        row.errorsCents.push_back(best);
        row.sumAbsHz += std::abs(results[0].frequencyHz - bestHz);
    }
    return row;
}

Trial strikeTrial(synth::Random& random, DrumType drum, double lowHz, double highHz, bool center, double snrDb, bool pink)
{
    Trial trial;
    trial.rate = pickRate(random);
    trial.drum = drum;
    synth::Strike strike;
    strike.f0Hz = random.uniform(lowHz, highHz);
    strike.modes = synth::membraneModes(random, center ? synth::centerStrike(random) : synth::offCenterStrike(random), random.uniform(0.2, 0.6), 0.05);
    strike.attackNoise = 0.4;
    trial.signal = test::singleStrike(trial.rate, strike, random);
    if (snrDb < 200.0)
        test::addNoiseAtSnr(trial.signal, trial.rate, snrDb, random, pink);
    trial.truthsHz = { strike.f0Hz };
    return trial;
}

void printRow(const Row& row)
{
    auto errors = row.errorsCents;
    double bias = 0.0;
    for (const double e : errors)
        bias += e;
    const auto n = static_cast<double>(std::max<std::size_t>(1, errors.size()));
    bias /= n;
    double variance = 0.0;
    for (const double e : errors)
        variance += (e - bias) * (e - bias);
    const double deviation = errors.size() > 1 ? std::sqrt(variance / (n - 1.0)) : 0.0;

    std::vector<double> absolute;
    for (const double e : errors)
        absolute.push_back(std::abs(e));
    std::sort(absolute.begin(), absolute.end());
    const double p95 = absolute.empty() ? 0.0 : absolute[static_cast<std::size_t>(0.95 * static_cast<double>(absolute.size() - 1))];
    const double worst = absolute.empty() ? 0.0 : absolute.back();

    std::printf("| %s | %d | %.1f %% | %+.2f | %.2f | %.2f | %.2f | %.3f | %s |\n", row.name.c_str(), row.runs,
                100.0 * row.detected / std::max(1, row.runs), bias, deviation, p95, worst, row.sumAbsHz / n, row.note.c_str());
}

Row cleanGrid()
{
    Row row { "Clean, one mode: 8 frequencies x 3 rates x 3 decays", 0, 0, {}, 0.0, {} };
    for (const double rate : { 44100.0, 48000.0, 96000.0 })
        for (const double hz : { 45.0, 60.0, 80.0, 100.0, 150.0, 200.0, 300.0, 400.0 })
            for (const double decay : { 0.15, 0.4, 1.0 })
            {
                synth::Random random(10);
                synth::Strike strike;
                strike.f0Hz = hz;
                strike.modes = { { 1.0, 1.0, decay, 0.7 } };
                const auto drum = hz <= 110.0 ? DrumType::Kick : hz <= 320.0 ? DrumType::RackTom : DrumType::Snare;
                const auto results = test::analyze(test::singleStrike(rate, strike, random), rate,
                                                   makeConfig(drum, AnalysisTarget::Fundamental, 18.0));
                ++row.runs;
                if (results.size() != 1 || ! results[0].valid)
                    continue;
                ++row.detected;
                row.errorsCents.push_back(centsBetween(hz, results[0].frequencyHz));
                row.sumAbsHz += std::abs(results[0].frequencyHz - hz);
            }
    return row;
}

void noiseOnly()
{
    synth::Random random(77);
    const double rate = 48000.0;
    std::vector<float> noise(static_cast<std::size_t>(60.0 * rate), 0.0f);
    synth::addPinkNoise(noise, 0.01, random);
    synth::addWhiteNoise(noise, 0.003, random);
    const auto results = test::analyze(noise, rate, makeConfig(DrumType::RackTom, AnalysisTarget::Fundamental, 18.0));
    std::printf("\nNoise only (60 s of pink and white noise at about -40 dBFS): %zu false onsets.\n", results.size());
}

void averagedStrikes(int runs)
{
    // Five strikes, each with its own pitch scatter of 3 cents, averaged by the engine.
    std::vector<double> errors;
    for (int run = 0; run < runs; ++run)
    {
        synth::Random random(5000 + static_cast<std::uint64_t>(run));
        const double rate = 48000.0;
        const double truth = random.uniform(90.0, 250.0);
        std::vector<float> signal(static_cast<std::size_t>(4.0 * rate), 0.0f);
        for (int i = 0; i < 5; ++i)
        {
            synth::Strike strike;
            strike.f0Hz = truth * std::exp2(3.0 * random.gaussian() / 1200.0);
            strike.modes = synth::membraneModes(random, synth::centerStrike(random), 0.4, 0.05);
            strike.attackNoise = 0.4;
            synth::addStrike(signal, static_cast<std::size_t>((0.3 + 0.7 * i) * rate), rate, strike, random);
        }
        test::addNoiseAtSnr(signal, rate, 30.0, random);

        EngineSettings settings;
        settings.strikesToAverage = 5;
        Engine engine;
        engine.prepare(rate);
        engine.setSettings(settings);
        for (std::size_t start = 0; start < signal.size(); start += 512)
            engine.process(signal.data() + start, std::min<std::size_t>(512, signal.size() - start));
        if (engine.snapshot().averageCount == 5)
            errors.push_back(centsBetween(truth, engine.snapshot().averageHz));
    }

    double squares = 0.0;
    for (const double e : errors)
        squares += e * e;
    const auto n = static_cast<double>(errors.size());
    std::printf("\nAverage of 5 strikes, 3 cents of scatter per strike: %zu/%d averages complete, "
                "error RMS %.2f cents (theory for a perfect estimator: %.2f).\n",
                errors.size(), runs, std::sqrt(squares / n), 3.0 / std::sqrt(5.0));
}

} // namespace

int main(int argc, char** argv)
{
    const bool cleanOnly = argc > 1 && std::string_view(argv[1]) == "clean";
    constexpr int runs = 200;

    std::printf("| Scenario | Runs | Detected | Bias (cents) | Std (cents) | p95 abs (cents) | Max abs (cents) | Mean abs (Hz) | Note |\n");
    std::printf("|---|---|---|---|---|---|---|---|---|\n");
    printRow(cleanGrid());
    if (cleanOnly)
        return 0;

    for (const double snr : { 30.0, 20.0, 10.0 })
        printRow(runScenario("Tom, center, 6 modes + attack, white noise SNR " + std::to_string(static_cast<int>(snr)) + " dB", runs,
                             [snr](synth::Random& r) { return strikeTrial(r, DrumType::RackTom, 80.0, 300.0, true, snr, false); }));
    printRow(runScenario("Tom, center, pink noise SNR 20 dB", runs,
                         [](synth::Random& r) { return strikeTrial(r, DrumType::RackTom, 80.0, 300.0, true, 20.0, true); }));
    printRow(runScenario("Tom, off center ((1,1) loudest), SNR 30 dB", runs,
                         [](synth::Random& r) { return strikeTrial(r, DrumType::RackTom, 80.0, 200.0, false, 30.0, false); }));
    printRow(runScenario("Kick, center, SNR 30 dB", runs,
                         [](synth::Random& r) { return strikeTrial(r, DrumType::Kick, 45.0, 100.0, true, 30.0, false); }));
    printRow(runScenario("Snare, center, SNR 30 dB", runs,
                         [](synth::Random& r) { return strikeTrial(r, DrumType::Snare, 160.0, 400.0, true, 30.0, false); }));

    for (const double glide : { 0.01, 0.02, 0.05 })
    {
        auto row = runScenario("Glide " + std::to_string(static_cast<int>(glide * 100)) + " % (tau 50-150 ms), SNR 30 dB", runs,
                               [glide](synth::Random& r) {
                                   auto trial = strikeTrial(r, DrumType::RackTom, 90.0, 250.0, true, 200.0, false);
                                   synth::Random again(r.next());
                                   synth::Strike strike;
                                   strike.f0Hz = trial.truthsHz[0];
                                   strike.modes = synth::membraneModes(again, synth::centerStrike(again), again.uniform(0.3, 0.6), 0.05);
                                   strike.glide = glide;
                                   strike.glideDecaySec = again.uniform(0.05, 0.15);
                                   trial.signal = test::singleStrike(trial.rate, strike, again);
                                   test::addNoiseAtSnr(trial.signal, trial.rate, 30.0, again);
                                   return trial;
                               });
        row.note = "truth: settled pitch";
        printRow(row);
    }

    for (const double roomDb : { -20.0, -12.0, -6.0 })
    {
        auto row = runScenario("Kick + room mode at 57 Hz, " + std::to_string(static_cast<int>(roomDb)) + " dB, RT60 1-2 s", runs,
                               [roomDb](synth::Random& r) {
                                   Trial trial;
                                   trial.rate = 48000.0;
                                   trial.drum = DrumType::Kick;
                                   synth::Strike kick;
                                   do
                                       kick.f0Hz = r.uniform(45.0, 95.0);
                                   while (std::abs(centsBetween(57.2, kick.f0Hz)) < 100.0);
                                   kick.modes = synth::membraneModes(r, synth::centerStrike(r), r.uniform(0.25, 0.5), 0.05);
                                   trial.signal = test::singleStrike(trial.rate, kick, r);
                                   test::addResonance(trial.signal, trial.rate, 57.2, r.uniform(0.15, 0.3), roomDb);
                                   test::addNoiseAtSnr(trial.signal, trial.rate, 30.0, r);
                                   trial.truthsHz = { kick.f0Hz };
                                   return trial;
                               });
        row.note = roomDb > -10.0 ? "known limit: room almost as loud as the kick" : "room driven by the kick, kick a semitone or more from 57 Hz";
        printRow(row);
    }

    for (const double resonanceDb : { -20.0, -14.0, -8.0 })
    {
        auto row = runScenario("Floor tom + sympathetic kick below it, " + std::to_string(static_cast<int>(resonanceDb)) + " dB", runs,
                               [resonanceDb](synth::Random& r) {
                                   Trial trial;
                                   trial.rate = 48000.0;
                                   trial.drum = DrumType::FloorTom;
                                   synth::Strike tom;
                                   tom.f0Hz = r.uniform(85.0, 120.0);
                                   tom.modes = synth::membraneModes(r, synth::centerStrike(r), r.uniform(0.25, 0.5), 0.05);
                                   trial.signal = test::singleStrike(trial.rate, tom, r);
                                   test::addResonance(trial.signal, trial.rate, tom.f0Hz / r.uniform(1.45, 1.75), 0.4, resonanceDb);
                                   test::addNoiseAtSnr(trial.signal, trial.rate, 30.0, r);
                                   trial.truthsHz = { tom.f0Hz };
                                   return trial;
                               });
        row.note = resonanceDb > -10.0 ? "known limit: resonance almost as loud as the tom" : "kick driven by the tom, at a membrane mode ratio below it";
        printRow(row);
    }

    {
        auto row = runScenario("Two heads coupled: (0,1) split by 3-15 Hz, SNR 30 dB", runs, [](synth::Random& r) {
            Trial trial;
            trial.rate = 48000.0;
            trial.drum = DrumType::RackTom;
            const double f0 = r.uniform(90.0, 220.0);
            const double split = r.uniform(3.0, 15.0);
            synth::Strike strike;
            strike.f0Hz = f0;
            strike.modes = synth::membraneModes(r, synth::centerStrike(r), r.uniform(0.25, 0.5), 0.05);
            auto second = strike.modes[0];
            second.ratio = (f0 + split) / f0;
            second.amplitude *= r.uniform(0.4, 0.9);
            strike.modes.push_back(second);
            trial.signal = test::singleStrike(trial.rate, strike, r);
            test::addNoiseAtSnr(trial.signal, trial.rate, 30.0, r);
            trial.truthsHz = { f0, f0 + split };
            return trial;
        });
        row.note = "error to the nearest of the two peaks";
        printRow(row);
    }

    for (const double drive : { 2.0, 4.0 })
    {
        auto row = runScenario("Clipped input, drive +" + std::to_string(static_cast<int>(std::round(20.0 * std::log10(drive)))) + " dB",
                               runs, [drive](synth::Random& r) {
                                   auto trial = strikeTrial(r, DrumType::RackTom, 80.0, 300.0, true, 40.0, false);
                                   synth::hardClip(trial.signal, drive * 2.0);
                                   return trial;
                               });
        row.note = std::to_string(row.clipped) + " of " + std::to_string(row.detected)
                   + " flagged as clipped (the plugin leaves them out of the average)";
        printRow(row);
    }

    noiseOnly();
    averagedStrikes(runs);
    return 0;
}
