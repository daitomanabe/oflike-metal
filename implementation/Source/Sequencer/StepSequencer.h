#pragma once

#include <JuceHeader.h>

#include <array>
#include <cstdint>

namespace KineticFluxSequencer
{
static constexpr int maxPatterns = 16;
static constexpr int maxLanes = 8;
static constexpr int maxSteps = 64;

enum class StepCondition : juce::uint8
{
    always = 0,
    fillOnly,
    notFill,
};

struct Step
{
    bool enabled = false;
    juce::uint8 velocity = 100;       // 1..127
    juce::uint8 probability = 127;    // 0..127 (127 == 100%)
    juce::int8 micro = 0;             // percent of step length (-50..50)
    juce::uint8 ratchet = 1;          // 1..8
    StepCondition condition = StepCondition::always;
};

struct Lane
{
    int length = 16;           // 1..maxSteps
    bool mute = false;
    bool solo = false;
    juce::uint8 swing = 0;     // 0..100, applied on off-steps for this lane (optional)
};

struct Pattern
{
    int length = 16; // 1..maxSteps
    std::array<Lane, maxLanes> lanes {};
    std::array<Step, maxLanes * maxSteps> steps {};
};

struct Chain
{
    bool enabled = false;
    int length = 1; // 1..maxPatterns
    std::array<int, maxPatterns> order {};
};

struct Storage
{
    std::array<Pattern, maxPatterns> patterns {};
    Chain chain {};
};

Step& stepAt(Pattern& pattern, int lane, int step) noexcept;
const Step& stepAt(const Pattern& pattern, int lane, int step) noexcept;

void makeDefault(Storage& storage) noexcept;

juce::String encodePattern(const Pattern& pattern);
bool decodePattern(const juce::String& encoded, Pattern& pattern);

juce::ValueTree toValueTree(const Storage& storage);
bool fromValueTree(const juce::ValueTree& tree, Storage& storage);
} // namespace KineticFluxSequencer
