#pragma once

#include <JuceHeader.h>

#include <array>
#include <cstdint>
#include <utility>

class GranularEngine final
{
public:
    struct GrainParams
    {
        // 0..1 position in the source buffer.
        float position01 = 0.5f;
        int durationSamples = 4410;
        float pitchRatio = 1.0f;
        float gain = 0.2f;
        float pan = 0.0f; // -1..+1
    };

    void prepare(double sampleRate);
    void reset() noexcept;

    [[nodiscard]] bool hasSource() const noexcept { return sourceLength > 0 && sourceChannels > 0; }

    void setSourceSample(const juce::AudioBuffer<float>& buffer, double sourceSampleRate);
    void setSourceSample(juce::AudioBuffer<float>&& buffer, double sourceSampleRate);
    void generateDefaultSample(double sampleRate, double seconds = 2.5);

    void scheduleGrain(std::int64_t sampleTime, const GrainParams& params) noexcept;

    // Call once per output sample.
    std::pair<float, float> processSample(std::int64_t sampleTime) noexcept;

private:
    struct ScheduledGrain
    {
        std::int64_t sampleTime = 0;
        GrainParams params {};
    };

    struct Grain
    {
        bool active = false;
        float pos = 0.0f;
        float step = 1.0f;
        int remaining = 0;
        int total = 0;
        float gain = 0.0f;
        float panL = 0.707f;
        float panR = 0.707f;
    };

    float readSourceSample(int channel, float pos) const noexcept;
    void spawnGrain(const GrainParams& params) noexcept;

    double sampleRateHz = 44100.0;
    double sourceSampleRateHz = 44100.0;

    juce::AudioBuffer<float> source;
    int sourceLength = 0;
    int sourceChannels = 0;

    static constexpr int maxGrains = 128;
    std::array<Grain, maxGrains> grains {};
    int nextGrainIndex = 0;

    static constexpr int maxScheduled = 16384;
    std::array<ScheduledGrain, maxScheduled> scheduledHeap {};
    int scheduledHeapSize = 0;
};
