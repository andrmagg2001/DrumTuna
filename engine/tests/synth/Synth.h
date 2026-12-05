#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

// Synthetic drum signals for tests. Everything is deterministic for a given seed.
namespace drumtuna::synth
{

// PCG32. Small, fast and identical on every platform, unlike the std:: distributions.
class Random
{
public:
    explicit Random(std::uint64_t seed)
    {
        next();
        state += seed;
        next();
    }

    std::uint32_t next()
    {
        const std::uint64_t old = state;
        state = old * 6364136223846793005ULL + 1442695040888963407ULL;
        const auto shifted = static_cast<std::uint32_t>(((old >> 18U) ^ old) >> 27U);
        const auto rotation = static_cast<std::uint32_t>(old >> 59U);
        return (shifted >> rotation) | (shifted << ((32U - rotation) & 31U));
    }

    // Uniform in (0, 1).
    double uniform() { return (static_cast<double>(next()) + 0.5) / 4294967296.0; }
    double uniform(double low, double high) { return low + (high - low) * uniform(); }

    double gaussian()
    {
        if (hasSpare)
        {
            hasSpare = false;
            return spare;
        }
        const double radius = std::sqrt(-2.0 * std::log(uniform()));
        const double angle = 2.0 * std::numbers::pi * uniform();
        spare = radius * std::sin(angle);
        hasSpare = true;
        return radius * std::cos(angle);
    }

private:
    std::uint64_t state = 0;
    bool hasSpare = false;
    double spare = 0.0;
};

// Modes (m,n) of an ideal circular membrane: (0,1), (1,1), (2,1), (0,2), (3,1), (1,2).
// Frequencies are proportional to the zeros of the Bessel function J_m.
inline constexpr std::array<int, 6> modeOrder { 0, 1, 2, 0, 3, 1 };
inline constexpr std::array<double, 6> besselZeros { 2.4048, 3.8317, 5.1356, 5.5201, 6.3802, 7.0156 };
inline constexpr std::array<double, 6> membraneRatios { 1.0, 1.593, 2.136, 2.295, 2.653, 2.917 };

// Bessel function of the first kind J_m(x), by its power series (fine for x below 10).
inline double besselJ(int m, double x)
{
    double factorialM = 1.0;
    for (int i = 2; i <= m; ++i)
        factorialM *= i;
    double term = std::pow(0.5 * x, m) / factorialM;
    double sum = term;
    for (int k = 1; k < 40; ++k)
    {
        term *= -(0.25 * x * x) / (k * (k + m));
        sum += term;
    }
    return sum;
}

struct Mode
{
    double ratio = 1.0;     // frequency relative to the fundamental
    double amplitude = 1.0;
    double decaySec = 0.3;  // amplitude time constant
    double phase = 0.0;
};

struct Strike
{
    double f0Hz = 150.0;
    std::vector<Mode> modes { Mode {} };
    double glide = 0.0;            // relative pitch excess at the onset (0.05 = 5 % sharp)
    double glideDecaySec = 0.1;
    double attackNoise = 0.0;      // noise burst amplitude relative to the modes
    double attackNoiseSec = 0.003;
    double durationSec = 1.0;
    double gain = 0.5;
};

// Modes of a membrane struck at strikeRadius (0 = center, 1 = rim). A point strike excites each mode
// in proportion to the mode shape there, |J_m(j_mn r)|: the center excites only the (0,n) modes.
// The (0,1) mode radiates best, so it decays faster than (1,1); higher modes decay faster still.
// perturbation moves each ratio by up to that fraction, as air loading does on a real drum.
inline std::vector<Mode> membraneModes(Random& random, double strikeRadius, double decaySec, double perturbation = 0.0)
{
    static constexpr std::array<double, 6> decayFactors { 0.6, 1.0, 0.8, 0.5, 0.6, 0.45 };
    std::vector<Mode> modes;
    for (std::size_t i = 0; i < membraneRatios.size(); ++i)
    {
        Mode mode;
        mode.ratio = i == 0 ? 1.0 : membraneRatios[i] * (1.0 + random.uniform(-perturbation, perturbation));
        // A small floor stands for the imperfect symmetry of real heads and strikes.
        mode.amplitude = (std::abs(besselJ(modeOrder[i], besselZeros[i] * strikeRadius)) + 0.03) * random.uniform(0.8, 1.2);
        mode.decaySec = decaySec * decayFactors[i] * random.uniform(0.8, 1.2);
        mode.phase = random.uniform(0.0, 2.0 * std::numbers::pi);
        modes.push_back(mode);
    }
    return modes;
}

// Typical strike positions for the tests.
inline double centerStrike(Random& random) { return random.uniform(0.0, 0.15); }
inline double offCenterStrike(Random& random) { return random.uniform(0.3, 0.45); }
inline double lugStrike(Random& random) { return random.uniform(0.65, 0.8); }

// Adds a strike to out, starting at sample start.
inline void addStrike(std::vector<float>& out, std::size_t start, double rateHz, const Strike& strike, Random& random)
{
    const auto length = static_cast<std::size_t>(strike.durationSec * rateHz);
    double amplitudeSum = 0.0;
    for (const auto& mode : strike.modes)
        amplitudeSum += mode.amplitude;

    for (std::size_t i = 0; i < length && start + i < out.size(); ++i)
    {
        const double t = static_cast<double>(i) / rateHz;
        // Phase of f(t) = f (1 + glide e^(-t / tau)), integrated in closed form.
        const double glidePhase = strike.glide * strike.glideDecaySec * (1.0 - std::exp(-t / strike.glideDecaySec));
        double value = 0.0;
        for (const auto& mode : strike.modes)
        {
            const double frequency = strike.f0Hz * mode.ratio;
            value += mode.amplitude * std::exp(-t / mode.decaySec)
                     * std::sin(2.0 * std::numbers::pi * frequency * (t + glidePhase) + mode.phase);
        }
        value /= amplitudeSum;
        if (strike.attackNoise > 0.0 && t < strike.attackNoiseSec)
            value += strike.attackNoise * random.gaussian() * (1.0 - t / strike.attackNoiseSec);
        out[start + i] += static_cast<float>(strike.gain * value);
    }
}

// The answer of another resonator to the sound in x: a nearby drum head ringing in sympathy, or a room
// mode. x drives a two-pole resonator at hz; the response is scaled so its RMS over the 0.5 s after
// start sits relativeDb from the RMS of x over the same span.
inline std::vector<float> resonance(const std::vector<float>& x, std::size_t start, double rateHz, double hz, double decaySec,
                                    double relativeDb)
{
    const double radius = std::exp(-1.0 / (decaySec * rateHz));
    const double feedback = 2.0 * radius * std::cos(2.0 * std::numbers::pi * hz / rateHz);
    std::vector<double> y(x.size(), 0.0);
    for (std::size_t i = 2; i < x.size(); ++i)
        y[i] = feedback * y[i - 1] - radius * radius * y[i - 2] + static_cast<double>(x[i]);

    const auto span = static_cast<std::size_t>(0.5 * rateHz);
    double driveSum = 0.0;
    double answerSum = 0.0;
    for (std::size_t i = start; i < std::min(x.size(), start + span); ++i)
    {
        driveSum += static_cast<double>(x[i]) * static_cast<double>(x[i]);
        answerSum += y[i] * y[i];
    }
    const double scale = std::sqrt(driveSum / std::max(answerSum, 1.0e-30)) * std::pow(10.0, relativeDb / 20.0);
    std::vector<float> out(x.size());
    for (std::size_t i = 0; i < x.size(); ++i)
        out[i] = static_cast<float>(y[i] * scale);
    return out;
}

inline double rms(const std::vector<float>& x, std::size_t start, std::size_t length)
{
    double sum = 0.0;
    std::size_t count = 0;
    for (std::size_t i = start; i < std::min(x.size(), start + length); ++i, ++count)
        sum += static_cast<double>(x[i]) * static_cast<double>(x[i]);
    return count > 0 ? std::sqrt(sum / static_cast<double>(count)) : 0.0;
}

inline void addWhiteNoise(std::vector<float>& out, double rmsLevel, Random& random)
{
    for (auto& sample : out)
        sample += static_cast<float>(rmsLevel * random.gaussian());
}

// Pink noise from Paul Kellet's filter, scaled to the requested RMS.
inline void addPinkNoise(std::vector<float>& out, double rmsLevel, Random& random)
{
    std::vector<double> pink(out.size());
    double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    double sum = 0.0;
    for (auto& value : pink)
    {
        const double white = random.gaussian();
        b0 = 0.99886 * b0 + white * 0.0555179;
        b1 = 0.99332 * b1 + white * 0.0750759;
        b2 = 0.96900 * b2 + white * 0.1538520;
        b3 = 0.86650 * b3 + white * 0.3104856;
        b4 = 0.55000 * b4 + white * 0.5329522;
        b5 = -0.7616 * b5 - white * 0.0168980;
        value = b0 + b1 + b2 + b3 + b4 + b5 + b6 + white * 0.5362;
        b6 = white * 0.115926;
        sum += value * value;
    }
    const double scale = rmsLevel / std::sqrt(sum / static_cast<double>(pink.size()));
    for (std::size_t i = 0; i < out.size(); ++i)
        out[i] += static_cast<float>(pink[i] * scale);
}

// Applies gain and clips to full scale, like an overdriven input.
inline void hardClip(std::vector<float>& x, double gain)
{
    for (auto& sample : x)
        sample = static_cast<float>(std::clamp(static_cast<double>(sample) * gain, -1.0, 1.0));
}

} // namespace drumtuna::synth
