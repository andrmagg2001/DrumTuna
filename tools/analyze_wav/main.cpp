// Analyzes a WAV recording strike by strike, with the same engine as the plugin.
//
//   analyze_wav <file.wav> [--drum kick|snare|tom|floor] [--mode strike|lugs] [--lugs N]
//               [--strikes-per-lug N] [--channel N|mix] [--threshold dB] [--a4 Hz] [--csv out.csv]

#include <dr_wav.h>

#include <drumtuna/Engine.h>
#include <drumtuna/Notes.h>
#include <drumtuna/Presets.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

using namespace drumtuna;

namespace
{

struct Options
{
    std::string path;
    DrumType drum = DrumType::RackTom;
    Mode mode = Mode::Strike;
    int lugs = 0;
    int strikesPerLug = 2;
    int channel = -1; // -1: mix all channels
    double thresholdDb = 18.0;
    double a4Hz = defaultA4Hz;
    std::string csvPath;
};

[[noreturn]] void usage()
{
    std::fprintf(stderr, "usage: analyze_wav <file.wav> [--drum kick|snare|tom|floor] [--mode strike|lugs] [--lugs N]\n"
                         "                   [--strikes-per-lug N] [--channel N|mix] [--threshold dB] [--a4 Hz] [--csv out.csv]\n");
    std::exit(2);
}

Options parse(int argc, char** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view arg = argv[i];
        auto value = [&]() -> std::string_view {
            if (i + 1 >= argc)
                usage();
            return argv[++i];
        };

        if (arg == "--drum")
        {
            const auto drum = value();
            if (drum == "kick") options.drum = DrumType::Kick;
            else if (drum == "snare") options.drum = DrumType::Snare;
            else if (drum == "tom") options.drum = DrumType::RackTom;
            else if (drum == "floor") options.drum = DrumType::FloorTom;
            else usage();
        }
        else if (arg == "--mode")
        {
            const auto mode = value();
            if (mode == "strike") options.mode = Mode::Strike;
            else if (mode == "lugs") options.mode = Mode::Lugs;
            else usage();
        }
        else if (arg == "--lugs") options.lugs = std::atoi(std::string(value()).c_str());
        else if (arg == "--strikes-per-lug") options.strikesPerLug = std::atoi(std::string(value()).c_str());
        else if (arg == "--channel")
        {
            const auto channel = value();
            options.channel = channel == "mix" ? -1 : std::atoi(std::string(channel).c_str());
        }
        else if (arg == "--threshold") options.thresholdDb = std::atof(std::string(value()).c_str());
        else if (arg == "--a4") options.a4Hz = std::atof(std::string(value()).c_str());
        else if (arg == "--csv") options.csvPath = value();
        else if (! arg.starts_with("--") && options.path.empty()) options.path = arg;
        else usage();
    }
    if (options.path.empty())
        usage();
    return options;
}

std::string noteText(double hz, double a4Hz)
{
    const auto note = nearestNote(hz, a4Hz);
    char text[32];
    std::snprintf(text, sizeof text, "%s%d %+5.1f", std::string(noteName(note.midi)).c_str(), noteOctave(note.midi), note.cents);
    return text;
}

} // namespace

int main(int argc, char** argv)
{
    const auto options = parse(argc, argv);

    unsigned int channels = 0;
    unsigned int sampleRate = 0;
    drwav_uint64 frames = 0;
    float* data = drwav_open_file_and_read_pcm_frames_f32(options.path.c_str(), &channels, &sampleRate, &frames, nullptr);
    if (data == nullptr)
    {
        std::fprintf(stderr, "cannot read %s\n", options.path.c_str());
        return 1;
    }
    if (options.channel >= static_cast<int>(channels))
    {
        std::fprintf(stderr, "the file has %u channels\n", channels);
        drwav_free(data, nullptr);
        return 1;
    }

    std::vector<float> mono(static_cast<std::size_t>(frames));
    for (std::size_t i = 0; i < mono.size(); ++i)
    {
        if (options.channel >= 0)
        {
            mono[i] = data[i * channels + static_cast<std::size_t>(options.channel)];
            continue;
        }
        float sum = 0.0f;
        for (std::size_t c = 0; c < channels; ++c)
            sum += data[i * channels + c];
        mono[i] = sum / static_cast<float>(channels);
    }
    drwav_free(data, nullptr);

    EngineSettings settings;
    settings.drum = options.drum;
    settings.mode = options.mode;
    settings.lugCount = options.lugs > 0 ? options.lugs : presetFor(options.drum).defaultLugs;
    settings.strikesPerLug = options.strikesPerLug;
    settings.strikesToAverage = StrikeAverager::maxStrikes;
    settings.thresholdDb = options.thresholdDb;
    settings.a4Hz = options.a4Hz;

    // Per-strike details (with spectral peaks) from the analyzer, summaries from the engine.
    StrikeAnalyzer analyzer;
    analyzer.prepare(sampleRate);
    analyzer.setConfig(makeConfig(options.drum, options.mode == Mode::Lugs ? AnalysisTarget::LugMode : AnalysisTarget::Fundamental,
                                  options.thresholdDb));
    Engine engine;
    engine.prepare(sampleRate);
    engine.setSettings(settings);

    std::FILE* csv = options.csvPath.empty() ? nullptr : std::fopen(options.csvPath.c_str(), "w");
    if (csv != nullptr)
        std::fprintf(csv, "time_s,valid,frequency_hz,note,cents,confidence,level_dbfs,clipped,glide_corrected,peaks\n");

    std::printf("%s: %u Hz, %u channel(s), %.2f s, %s, %s mode\n\n", options.path.c_str(), sampleRate, channels,
                static_cast<double>(frames) / sampleRate, std::string(presetFor(options.drum).name).c_str(),
                options.mode == Mode::Lugs ? "lug" : "strike");
    std::printf("  #   time s   frequency Hz   note      conf  level dBFS  flags   strongest peaks (Hz/dB)\n");

    int index = 0;
    std::vector<double> strikesHz;
    constexpr std::size_t block = 512;
    for (std::size_t start = 0; start < mono.size(); start += block)
    {
        const auto n = std::min(block, mono.size() - start);
        engine.process(mono.data() + start, n);
        analyzer.process(mono.data() + start, n, [&](const StrikeResult& r) {
            ++index;
            std::string flags = r.valid ? "" : "no-pitch ";
            if (r.clipped) flags += "CLIP ";
            if (r.glideCorrected) flags += "glide ";
            std::printf("%3d %8.3f   %12.2f   %-12s %4.2f  %10.1f  %-7s", index, r.onsetTimeSec, r.frequencyHz,
                        r.valid ? noteText(r.frequencyHz, options.a4Hz).c_str() : "-", r.confidence, r.levelDb, flags.c_str());
            std::string peaks;
            for (std::size_t p = 0; p < r.numPeaks && p < 5; ++p)
            {
                char text[40];
                std::snprintf(text, sizeof text, "%s%.1f/%.0f", p == 0 ? "" : " ", r.peaks[p].frequencyHz, r.peaks[p].levelDb);
                peaks += text;
                std::printf(" %.1f/%.0f", r.peaks[p].frequencyHz, r.peaks[p].levelDb);
            }
            std::printf("\n");
            if (r.valid)
                strikesHz.push_back(r.frequencyHz);
            if (csv != nullptr)
            {
                const auto note = nearestNote(r.frequencyHz > 0.0 ? r.frequencyHz : 1.0, options.a4Hz);
                std::fprintf(csv, "%.4f,%d,%.4f,%s%d,%.2f,%.3f,%.2f,%d,%d,%s\n", r.onsetTimeSec, r.valid ? 1 : 0, r.frequencyHz,
                             std::string(noteName(note.midi)).c_str(), noteOctave(note.midi), note.cents, r.confidence, r.levelDb,
                             r.clipped ? 1 : 0, r.glideCorrected ? 1 : 0, peaks.c_str());
            }
        });
    }
    if (csv != nullptr)
        std::fclose(csv);

    std::printf("\n%d strikes, %zu with a pitch.\n", index, strikesHz.size());
    if (strikesHz.empty())
        return 0;

    // Median and spread over all strikes, in cents.
    auto sorted = strikesHz;
    std::sort(sorted.begin(), sorted.end());
    const double median = sorted[sorted.size() / 2];
    double squares = 0.0;
    for (const double hz : strikesHz)
        squares += centsBetween(median, hz) * centsBetween(median, hz);
    std::printf("Median %.2f Hz (%s), spread %.2f cents RMS around the median.\n", median, noteText(median, options.a4Hz).c_str(),
                std::sqrt(squares / static_cast<double>(strikesHz.size())));

    const auto& state = engine.snapshot();
    if (options.mode == Mode::Lugs)
    {
        std::printf("\nLugs (mean %.2f Hz, spread %.1f cents):\n", state.lugMeanHz, state.lugSpreadCents);
        for (int lug = 0; lug < state.lugCount; ++lug)
        {
            const auto& l = state.lugs[static_cast<std::size_t>(lug)];
            if (l.measured)
                std::printf("  lug %2d  %8.2f Hz  %+6.1f cents  (%d strikes)\n", lug + 1, l.hz, l.centsFromMean, l.strikes);
            else
                std::printf("  lug %2d  not measured\n", lug + 1);
        }
    }
    return 0;
}
