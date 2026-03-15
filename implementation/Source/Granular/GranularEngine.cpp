#include "GranularEngine.h"

#include <algorithm>
#include <cmath>

namespace
{
float equalPowerLeft(float pan) noexcept
{
    const float x = (pan + 1.0f) * 0.5f;
    return std::sqrt(std::max(0.0f, 1.0f - x));
}

float equalPowerRight(float pan) noexcept
{
    const float x = (pan + 1.0f) * 0.5f;
    return std::sqrt(std::max(0.0f, x));
}

float clamp01(float v) noexcept
{
    return std::max(0.0f, std::min(1.0f, v));
}
} // namespace

void GranularEngine::prepare(double sampleRate)
{
    sampleRateHz = (sampleRate > 0.0) ? sampleRate : 44100.0;
    reset();
}

void GranularEngine::reset() noexcept
{
    scheduledHeapSize = 0;
    nextGrainIndex = 0;
    for (auto& g : grains)
        g.active = false;
}

void GranularEngine::setSourceSample(const juce::AudioBuffer<float>& buffer, double sourceSampleRate)
{
    sourceSampleRateHz = (sourceSampleRate > 0.0) ? sourceSampleRate : sampleRateHz;
    source = buffer;
    sourceChannels = source.getNumChannels();
    sourceLength = source.getNumSamples();
}

void GranularEngine::setSourceSample(juce::AudioBuffer<float>&& buffer, double sourceSampleRate)
{
    sourceSampleRateHz = (sourceSampleRate > 0.0) ? sourceSampleRate : sampleRateHz;
    source = std::move(buffer);
    sourceChannels = source.getNumChannels();
    sourceLength = source.getNumSamples();
}

void GranularEngine::generateDefaultSample(double sampleRate, double seconds)
{
    const double sr = (sampleRate > 0.0) ? sampleRate : 44100.0;
    const int length = std::max(1, static_cast<int>(std::llround(sr * std::max(0.1, seconds))));

    juce::AudioBuffer<float> buf;
    buf.setSize(1, length);
    buf.clear();

    auto* w = buf.getWritePointer(0);

    double ph1 = 0.0;
    double ph2 = 0.0;
    double ph3 = 0.0;

    const double f1 = 110.0;
    const double f2 = 220.0 * 1.013;
    const double f3 = 330.0 * 0.997;

    juce::Random rng(0xC0FFEE);

    for (int i = 0; i < length; ++i)
    {
        const float t01 = static_cast<float>(i) / static_cast<float>(std::max(1, length - 1));
        const float fadeIn = std::min(1.0f, t01 * 12.0f);
        const float fadeOut = std::min(1.0f, (1.0f - t01) * 4.0f);
        const float env = fadeIn * fadeOut;

        ph1 += f1 / sr;
        ph2 += f2 / sr;
        ph3 += f3 / sr;
        ph1 -= std::floor(ph1);
        ph2 -= std::floor(ph2);
        ph3 -= std::floor(ph3);

        const float s1 = static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * ph1));
        const float s2 = static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * ph2));
        const float s3 = static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * ph3));

        const float n = (rng.nextFloat() * 2.0f - 1.0f) * 0.15f;
        const float s = (0.55f * s1 + 0.25f * s2 + 0.15f * s3 + n) * env;

        w[i] = s;
    }

    setSourceSample(std::move(buf), sr);
}

void GranularEngine::scheduleGrain(std::int64_t sampleTime, const GrainParams& params) noexcept
{
    if (scheduledHeapSize >= maxScheduled)
        return;

    const auto cmp = [](const ScheduledGrain& a, const ScheduledGrain& b)
    {
        return a.sampleTime > b.sampleTime; // min-heap by sampleTime
    };

    scheduledHeap[static_cast<std::size_t>(scheduledHeapSize)] = ScheduledGrain { sampleTime, params };
    ++scheduledHeapSize;
    std::push_heap(scheduledHeap.begin(), scheduledHeap.begin() + scheduledHeapSize, cmp);
}

float GranularEngine::readSourceSample(int channel, float pos) const noexcept
{
    if (sourceLength <= 0 || sourceChannels <= 0)
        return 0.0f;

    if (channel < 0)
        channel = 0;
    if (channel >= sourceChannels)
        channel = sourceChannels - 1;

    if (pos < 0.0f)
        pos = 0.0f;

    const float maxPos = static_cast<float>(sourceLength - 1);
    if (pos > maxPos)
        pos = std::fmod(pos, static_cast<float>(sourceLength));

    const int i0 = std::min(sourceLength - 1, static_cast<int>(pos));
    const int i1 = (i0 + 1) % sourceLength;
    const float frac = pos - static_cast<float>(i0);

    const auto* r = source.getReadPointer(channel);
    const float a = r[i0];
    const float b = r[i1];
    return a + (b - a) * frac;
}

void GranularEngine::spawnGrain(const GrainParams& params) noexcept
{
    if (sourceLength <= 0 || sourceChannels <= 0)
        return;

    Grain g {};

    const float pos01 = clamp01(params.position01);
    g.pos = pos01 * static_cast<float>(std::max(1, sourceLength - 1));

    const float sourceToOutput = static_cast<float>(sourceSampleRateHz / std::max(1.0, sampleRateHz));
    g.step = std::max(0.01f, std::min(8.0f, params.pitchRatio * sourceToOutput));
    g.total = std::max(1, params.durationSamples);
    g.remaining = g.total;
    g.gain = std::max(0.0f, params.gain);

    const float pan = std::max(-1.0f, std::min(1.0f, params.pan));
    g.panL = equalPowerLeft(pan);
    g.panR = equalPowerRight(pan);

    // Find a free slot (or steal in round-robin).
    for (int tries = 0; tries < maxGrains; ++tries)
    {
        const int idx = (nextGrainIndex + tries) % maxGrains;
        if (!grains[static_cast<std::size_t>(idx)].active)
        {
            g.active = true;
            grains[static_cast<std::size_t>(idx)] = g;
            nextGrainIndex = (idx + 1) % maxGrains;
            return;
        }
    }

    // Steal oldest in round-robin.
    const int idx = nextGrainIndex % maxGrains;
    g.active = true;
    grains[static_cast<std::size_t>(idx)] = g;
    nextGrainIndex = (idx + 1) % maxGrains;
}

std::pair<float, float> GranularEngine::processSample(std::int64_t sampleTime) noexcept
{
    const auto cmp = [](const ScheduledGrain& a, const ScheduledGrain& b)
    {
        return a.sampleTime > b.sampleTime; // min-heap by sampleTime
    };

    while (scheduledHeapSize > 0 && scheduledHeap.front().sampleTime <= sampleTime)
    {
        std::pop_heap(scheduledHeap.begin(), scheduledHeap.begin() + scheduledHeapSize, cmp);
        const auto item = scheduledHeap[static_cast<std::size_t>(scheduledHeapSize - 1)];
        --scheduledHeapSize;
        spawnGrain(item.params);
    }

    float outL = 0.0f;
    float outR = 0.0f;

    for (auto& g : grains)
    {
        if (!g.active)
            continue;

        const int age = g.total - g.remaining;
        const float phase = (g.total > 1) ? (static_cast<float>(age) / static_cast<float>(g.total)) : 0.0f;
        const float env = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * phase);

        float sL = 0.0f;
        float sR = 0.0f;

        if (sourceChannels == 1)
        {
            const float s = readSourceSample(0, g.pos);
            sL = s;
            sR = s;
        }
        else
        {
            sL = readSourceSample(0, g.pos);
            sR = readSourceSample(1, g.pos);
        }

        const float amp = env * g.gain;
        outL += sL * amp * g.panL;
        outR += sR * amp * g.panR;

        g.pos += g.step;
        if (g.pos >= static_cast<float>(sourceLength))
            g.pos -= static_cast<float>(sourceLength);

        if (--g.remaining <= 0)
            g.active = false;
    }

    return { outL, outR };
}
