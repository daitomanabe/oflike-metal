#pragma once

#include <atomic>

#include <JuceHeader.h>

#include "Physics/PhysicsEngine.h"

namespace KineticFluxMod
{
constexpr int numRoutes = 4;

enum Source : int
{
    sourceNone = 0,
    sourceSpeed,
    sourcePosX,
    sourcePosY,
    sourceHeadingX,
    sourceHeadingY,
    sourceAngularVelocity,
    sourceImpactEnv,
    sourceProximity,
    sourcePosZ,
    sourceHeadingZ,
};

enum Target : int
{
    targetNone = 0,
    targetCutoff,
    targetPan,
    targetResonance,
};

inline const juce::StringArray& sourceNames()
{
    static const juce::StringArray names {
        "None",
        "Speed",
        "Position X",
        "Position Y",
        "Heading X",
        "Heading Y",
        "Angular Velocity",
        "Impact Env",
        "Proximity",
        "Position Z",
        "Heading Z",
    };
    return names;
}

inline const juce::StringArray& targetNames()
{
    static const juce::StringArray names {
        "None",
        "Cutoff",
        "Pan",
        "Resonance",
    };
    return names;
}

inline juce::String routeSourceParamId(int routeIndexZeroBased)
{
    jassert(routeIndexZeroBased >= 0 && routeIndexZeroBased < numRoutes);
    return "route" + juce::String(routeIndexZeroBased + 1) + "Source";
}

inline juce::String routeTargetParamId(int routeIndexZeroBased)
{
    jassert(routeIndexZeroBased >= 0 && routeIndexZeroBased < numRoutes);
    return "route" + juce::String(routeIndexZeroBased + 1) + "Target";
}

inline juce::String routeAmountParamId(int routeIndexZeroBased)
{
    jassert(routeIndexZeroBased >= 0 && routeIndexZeroBased < numRoutes);
    return "route" + juce::String(routeIndexZeroBased + 1) + "Amount";
}

inline juce::String routeLagParamId(int routeIndexZeroBased)
{
    jassert(routeIndexZeroBased >= 0 && routeIndexZeroBased < numRoutes);
    return "route" + juce::String(routeIndexZeroBased + 1) + "LagMs";
}
} // namespace KineticFluxMod

class KineticFluxAudioProcessor final : public juce::AudioProcessor
{
public:
    KineticFluxAudioProcessor();
    ~KineticFluxAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    struct UiState
    {
        float posX = 0.0f;
        float posY = 0.0f;
        float posZ = 0.0f;
        float speed = 0.0f;
        float proximity = 0.0f;
        float lastImpact = 0.0f;

        int ballCount = 1;
        int driverBallIndex = -1;
        std::array<float, PhysicsEngine::maxBalls> ballPosX {};
        std::array<float, PhysicsEngine::maxBalls> ballPosY {};
        std::array<float, PhysicsEngine::maxBalls> ballPosZ {};
        std::array<float, PhysicsEngine::maxBalls> ballSpeed {};
        std::array<int, PhysicsEngine::maxBalls> ballEnabled {};
    };

    UiState getUiState() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void rebuildPhysicsIfNeeded();
    void stepPhysicsUntilNextBoundary(int maxStepsToProtectAudioThread);
    void advancePhysicsOneStep();
    float triggerPendingImpacts();

    float dbToGain(float db) const;

   #if JucePlugin_Build_Standalone
    class OscOutputThread;
    class VirtualMidiOutputThread;
   #endif

    // Timing
    double currentSampleRate = 44100.0;
    double physicsHz = 60.0;
    double samplesPerPhysicsStep = 735.0;
    double samplesUntilNextPhysicsStep = 0.0;

    // Physics
    PhysicsEngine physics;
    FlowState flowPrev {};
    FlowState flowNext {};
    std::array<ImpactEvent, PhysicsEngine::maxImpactEvents> pendingImpacts {};
    std::size_t pendingImpactCount = 0;

    // DSP (minimal engine)
    float oscPhase = 0.0f;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::ADSR impactEnv;
    float impactVelocity = 0.0f;
    std::array<float, KineticFluxMod::numRoutes> routeSmoothers {};

    // UI snapshot (atomics written by audio thread)
    std::atomic<float> uiPosX { 0.0f };
    std::atomic<float> uiPosY { 0.0f };
    std::atomic<float> uiPosZ { 0.0f };
    std::atomic<float> uiSpeed { 0.0f };
    std::atomic<float> uiProximity { 0.0f };
    std::atomic<float> uiLastImpact { 0.0f };

    std::atomic<int> uiBallCount { 1 };
    std::atomic<int> uiDriverBallIndex { -1 };
    std::array<std::atomic<float>, PhysicsEngine::maxBalls> uiBallPosX {};
    std::array<std::atomic<float>, PhysicsEngine::maxBalls> uiBallPosY {};
    std::array<std::atomic<float>, PhysicsEngine::maxBalls> uiBallPosZ {};
    std::array<std::atomic<float>, PhysicsEngine::maxBalls> uiBallSpeed {};
    std::array<std::atomic<int>, PhysicsEngine::maxBalls> uiBallEnabled {};

   #if JucePlugin_Build_Standalone
    std::unique_ptr<OscOutputThread> oscOutputThread;

    std::unique_ptr<juce::MidiOutput> virtualMidiOut;
    std::unique_ptr<VirtualMidiOutputThread> virtualMidiOutputThread;

    double lastBlockStartMs = 0.0;

    static constexpr int midiCcPerBall = 6;
    static constexpr int midiCcValueCount = static_cast<int>(PhysicsEngine::maxBalls) * midiCcPerBall;

    std::array<int, midiCcValueCount> lastMidiCcValues {};
    int lastMidiCcBase = -1;
    int lastMidiChannel = -1;
    bool lastMidiCcEnabled = false;

    struct ScheduledShortMidi
    {
        std::int64_t sampleTime = 0;
        std::array<juce::uint8, 3> data {};
        juce::uint8 size = 0;
    };

    static constexpr int scheduledMidiCapacity = 8192;
    std::array<ScheduledShortMidi, scheduledMidiCapacity> scheduledMidiHeap {};
    int scheduledMidiHeapSize = 0;

    std::int64_t processedSamplesFallback = 0;
   #endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KineticFluxAudioProcessor)
};
