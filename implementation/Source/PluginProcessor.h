#pragma once

#include <atomic>

#include <JuceHeader.h>

#include "Granular/GranularEngine.h"
#include "Physics/PhysicsEngine.h"
#include "Sequencer/StepSequencer.h"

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

    bool loadGranularSampleFromFile(const juce::File& file);
    juce::String getLoadedSampleName() const;

    struct SequencerCaptureEvent
    {
        int pattern = 0;
        int lane = 0;
        int step = 0;
        juce::uint8 velocity = 0;
    };

    int getSequencerUiStep() const noexcept;
    int getSequencerUiPattern() const noexcept;

    KineticFluxSequencer::Step getSequencerStep(int pattern, int lane, int step) const;
    KineticFluxSequencer::Lane getSequencerLane(int pattern, int lane) const;
    int getSequencerPatternLength(int pattern) const;

    void setSequencerStep(int pattern,
                          int lane,
                          int step,
                          const KineticFluxSequencer::Step& value);
    void setSequencerLane(int pattern, int lane, const KineticFluxSequencer::Lane& value);
    void setSequencerPatternLength(int pattern, int length);

    void clearSequencerPattern(int pattern);
    void randomizeSequencerPattern(int pattern, int seed);
    void rotateSequencerPattern(int pattern, int direction, int amount);

    void copySequencerPattern(int pattern);
    void pasteSequencerPattern(int pattern);

    void clearSequencerLane(int pattern, int lane);
    void fillSequencerLane(int pattern, int lane);
    void randomizeSequencerLane(int pattern, int lane, int seed, int densityPercent);
    void rotateSequencerLane(int pattern, int lane, int direction, int amount);
    void copySequencerLane(int pattern, int lane);
    void pasteSequencerLane(int pattern, int lane);

    void setSequencerChainEnabled(bool enabled);
    void setSequencerChainLength(int length);
    void setSequencerChainOrder(int slot, int patternIndex);

    bool getSequencerChainEnabled() const;
    int getSequencerChainLength() const;
    int getSequencerChainOrder(int slot) const;

    bool popSequencerCaptureEvent(SequencerCaptureEvent& event);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void rebuildPhysicsIfNeeded();
    void stepPhysicsUntilNextBoundary(int maxStepsToProtectAudioThread);
    void advancePhysicsOneStep();
    float triggerPendingImpacts();

    float dbToGain(float db) const;

   #if JucePlugin_Build_Standalone
    class OscOutputThread;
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

    // DSP (granular)
    GranularEngine granular;

    // DSP (FX)
    juce::dsp::StateVariableTPTFilter<float> fxFilter;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> fxDelay;
    juce::dsp::Reverb fxReverb;

    std::array<float, KineticFluxMod::numRoutes> routeSmoothers {};

    juce::AudioFormatManager formatManager;
    mutable juce::SpinLock sampleSwapLock;
    juce::AudioBuffer<float> pendingGranularSource;
    double pendingGranularSourceSampleRate = 44100.0;
    bool pendingGranularSourceReady = false;
    juce::String loadedSampleName;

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
   #endif

    std::int64_t processedSamplesFallback = 0;

    // --- Step Sequencer (storage is message-thread; runtime is audio-thread) ---
    juce::ValueTree sequencerStateTree;
    KineticFluxSequencer::Storage sequencerStorage;

    enum class SequencerCommandType : juce::uint8
    {
        setStep = 0,
        setLane,
        setPatternLength,
        clearPattern,
        randomizePattern,
        rotatePattern,
        setChain,
    };

    struct SequencerCommand
    {
        SequencerCommandType type = SequencerCommandType::setStep;
        juce::uint8 pattern = 0;
        juce::uint8 lane = 0;
        juce::uint8 step = 0;
        juce::uint8 a = 0;
        juce::uint8 b = 0;
        juce::uint8 c = 0;
        juce::int8 d = 0;
        juce::uint32 seed = 0;
        juce::uint8 direction = 0;
        juce::uint8 amount = 0;
    };

    static constexpr int sequencerCommandCapacity = 16384;
    juce::AbstractFifo sequencerCommandFifo { sequencerCommandCapacity };
    std::array<SequencerCommand, sequencerCommandCapacity> sequencerCommandQueue {};

    KineticFluxSequencer::Storage sequencerRuntime;
    int sequencerClipboard = -1;
    KineticFluxSequencer::Pattern sequencerClipboardPattern;
    bool sequencerClipboardValid = false;

    int sequencerLaneClipboard = -1;
    KineticFluxSequencer::Lane sequencerClipboardLane;
    std::array<KineticFluxSequencer::Step, KineticFluxSequencer::maxSteps> sequencerClipboardLaneSteps {};
    bool sequencerClipboardLaneValid = false;

    struct MidiClockState
    {
        bool running = false;
        std::int64_t tickCount = 0;
        std::int64_t lastTickSample = -1;
        double samplesPerTick = 0.0;
    };

    MidiClockState midiClock;

    std::int64_t sequencerOriginSample = 0;
    std::int64_t sequencerLastStep = -1;
    int sequencerChainPos = 0;
    int sequencerPatternPos = 0;
    int sequencerPatternLen = 16;
    bool sequencerWasPlaying = false;
    bool sequencerLastReset = false;
    bool sequencerLastRecord = false;
    std::uint32_t sequencerRngState = 0x12345678u;

    static constexpr int captureEventCapacity = 2048;
    juce::AbstractFifo captureEventFifo { captureEventCapacity };
    std::array<SequencerCaptureEvent, captureEventCapacity> captureEventQueue {};

    std::atomic<int> uiSequencerStep { 0 };
    std::atomic<int> uiSequencerPattern { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KineticFluxAudioProcessor)
};
