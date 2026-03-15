#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>
#include <vector>

#if JucePlugin_Build_Standalone
 #include <juce_osc/juce_osc.h>
#endif

namespace
{
constexpr int maxPhysicsStepsPerBlockSafety = 64;

float clamp01(float v)
{
    return std::max(0.0f, std::min(1.0f, v));
}

float clampf(float v, float lo, float hi)
{
    return std::max(lo, std::min(hi, v));
}
} // namespace

#if JucePlugin_Build_Standalone
class KineticFluxAudioProcessor::OscOutputThread final : public juce::Thread
{
public:
    explicit OscOutputThread(KineticFluxAudioProcessor& p)
        : juce::Thread("KineticFlux OSC")
        , processor(p)
    {
    }

    void run() override
    {
        juce::OSCSender sender;

        constexpr const char* host = "127.0.0.1";
        constexpr int port = 9000;

        int connectRetries = 0;
        while (!threadShouldExit())
        {
            if (!sender.connect(host, port))
            {
                if (++connectRetries >= 3)
                    connectRetries = 0;
                wait(1000);
                continue;
            }

            break;
        }

        while (!threadShouldExit())
        {
            const auto s = processor.getUiState();

            juce::OSCMessage driver("/kineticflux/driver");
            driver.addInt32(s.driverBallIndex);
            driver.addInt32(s.ballCount);
            driver.addFloat32(s.posX);
            driver.addFloat32(s.posY);
            driver.addFloat32(s.posZ);
            driver.addFloat32(s.speed);
            driver.addFloat32(s.proximity);
            driver.addFloat32(s.lastImpact);
            sender.send(driver);

            juce::OSCMessage balls("/kineticflux/balls");
            balls.addInt32(s.ballCount);
            balls.addInt32(s.driverBallIndex);
            for (std::size_t i = 0; i < PhysicsEngine::maxBalls; ++i)
            {
                balls.addInt32(s.ballEnabled[i]);
                balls.addFloat32(s.ballPosX[i]);
                balls.addFloat32(s.ballPosY[i]);
                balls.addFloat32(s.ballPosZ[i]);
                balls.addFloat32(s.ballSpeed[i]);
            }
            sender.send(balls);

            wait(16);
        }

        sender.disconnect();
    }

private:
    KineticFluxAudioProcessor& processor;
};
#endif

KineticFluxAudioProcessor::KineticFluxAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
    formatManager.registerBasicFormats();
    loadedSampleName = "Built-in";

#if JucePlugin_Build_Standalone
    oscOutputThread = std::make_unique<OscOutputThread>(*this);
    oscOutputThread->startThread();
#endif

    const auto existing = apvts.state.getChildWithName("SEQUENCER");
    if (existing.isValid() && KineticFluxSequencer::fromValueTree(existing, sequencerStorage))
    {
        sequencerStateTree = existing;
    }
    else
    {
        KineticFluxSequencer::makeDefault(sequencerStorage);
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        if (existing.isValid())
            apvts.state.removeChild(existing, nullptr);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    sequencerRuntime = sequencerStorage;
}

KineticFluxAudioProcessor::~KineticFluxAudioProcessor()
{
#if JucePlugin_Build_Standalone
    if (oscOutputThread != nullptr)
    {
        oscOutputThread->stopThread(1000);
        oscOutputThread.reset();
    }
#endif
}

const juce::String KineticFluxAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool KineticFluxAudioProcessor::acceptsMidi() const
{
    return JucePlugin_WantsMidiInput;
}

bool KineticFluxAudioProcessor::producesMidi() const
{
    return JucePlugin_ProducesMidiOutput;
}

bool KineticFluxAudioProcessor::isMidiEffect() const
{
    return JucePlugin_IsMidiEffect;
}

double KineticFluxAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int KineticFluxAudioProcessor::getNumPrograms()
{
    return 1;
}

int KineticFluxAudioProcessor::getCurrentProgram()
{
    return 0;
}

void KineticFluxAudioProcessor::setCurrentProgram(int)
{
}

const juce::String KineticFluxAudioProcessor::getProgramName(int)
{
    return {};
}

void KineticFluxAudioProcessor::changeProgramName(int, const juce::String&)
{
}

void KineticFluxAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    samplesPerPhysicsStep = currentSampleRate / physicsHz;
    samplesUntilNextPhysicsStep = samplesPerPhysicsStep;

    physics.prepare(1.0f, 1.0f, 1.0f);
    physics.setBallCount(static_cast<int>(apvts.getRawParameterValue("ballCount")->load()));
    routeSmoothers.fill(0.0f);

    const float gravityX = apvts.getRawParameterValue("gravityX")->load();
    const float gravityY = apvts.getRawParameterValue("gravityY")->load();
    const float gravityZ = apvts.getRawParameterValue("gravityZ")->load();
    const float restitution = apvts.getRawParameterValue("restitution")->load();
    const float friction = apvts.getRawParameterValue("friction")->load();
    const float linearDamping = apvts.getRawParameterValue("linearDamping")->load();
    const float angularDamping = apvts.getRawParameterValue("angularDamping")->load();
    physics.setSceneParams(gravityX, gravityY, gravityZ, restitution, friction, linearDamping, angularDamping);

    const int motionModeIndex = static_cast<int>(apvts.getRawParameterValue("motionMode")->load());
    const float cruiseSpeed = apvts.getRawParameterValue("cruiseSpeed")->load();
    const auto motionMode = (motionModeIndex == 1) ? PhysicsEngine::MotionMode::constantSpeed : PhysicsEngine::MotionMode::dampedPhysics;
    physics.setMotionMode(motionMode, cruiseSpeed);

    const int containerShapeIndex = static_cast<int>(apvts.getRawParameterValue("containerShape")->load());
    const auto containerShape = static_cast<PhysicsEngine::ContainerShape>(containerShapeIndex);
    physics.setContainerShape(containerShape);

    // Prime flowPrev (t0) and flowNext (t1) so interpolation works across block boundaries.
    {
        const float speedRef = apvts.getRawParameterValue("speedRef")->load();
        const float angularVelRef = apvts.getRawParameterValue("angularVelRef")->load();
        const float proximityMax = apvts.getRawParameterValue("proximityMax")->load();

        int mostActiveIndex = -1;
        const auto balls = physics.getBallStates(speedRef, &mostActiveIndex);

        int driverIndex = mostActiveIndex;
        const int driverMode = static_cast<int>(apvts.getRawParameterValue("driverMode")->load());
        const int selectedBall = static_cast<int>(apvts.getRawParameterValue("selectedBall")->load());

        if (driverMode == 1
            && selectedBall >= 0
            && selectedBall < static_cast<int>(PhysicsEngine::maxBalls)
            && balls[static_cast<std::size_t>(selectedBall)].enabled)
        {
            driverIndex = selectedBall;
        }

        flowPrev = physics.getFlowForBallIndex(driverIndex, speedRef, angularVelRef, proximityMax);
    }

    advancePhysicsOneStep();

    const juce::dsp::ProcessSpec spec {
        currentSampleRate,
        static_cast<juce::uint32>(std::max(1, samplesPerBlock)),
        2
    };

    granular.prepare(currentSampleRate);
    if (!granular.hasSource())
    {
        granular.generateDefaultSample(currentSampleRate);
        const juce::SpinLock::ScopedLockType lock(sampleSwapLock);
        loadedSampleName = "Built-in";
    }

    fxFilter.prepare(spec);
    fxFilter.reset();

    constexpr double maxDelaySeconds = 3.0;
    fxDelay.setMaximumDelayInSamples(static_cast<int>(std::ceil(currentSampleRate * maxDelaySeconds)));
    fxDelay.prepare(spec);
    fxDelay.reset();
    fxDelay.setDelay(0.0f);

    fxReverb.prepare(spec);
    fxReverb.reset();

    processedSamplesFallback = 0;

    sequencerRuntime = sequencerStorage;
    sequencerCommandFifo.reset();
    captureEventFifo.reset();

    midiClock = MidiClockState {};
    sequencerOriginSample = 0;
    sequencerLastStep = -1;
    sequencerChainPos = 0;
    sequencerPatternPos = 0;
    sequencerPatternLen = 16;
    sequencerWasPlaying = false;
    sequencerLastReset = false;
    sequencerLastRecord = false;
    sequencerRngState = 0x12345678u;
}

void KineticFluxAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool KineticFluxAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}
#endif

void KineticFluxAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
#if 0
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const juce::MidiBuffer incomingMidi(midiMessages);
    midiMessages.clear();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numChannels < 2)
        return;

#if JucePlugin_Build_Standalone
    const double blockStartMs = juce::Time::getMillisecondCounterHiRes();
    lastBlockStartMs = blockStartMs;

    auto sendVirtualMidi = [&](const juce::MidiMessage& m, int sampleOffset)
    {
        if (virtualMidiOutputThread == nullptr)
            return;

        const double t = blockStartMs + (static_cast<double>(sampleOffset) * 1000.0 / currentSampleRate);
        virtualMidiOutputThread->enqueueShortMessage(m, t);
    };
#else
    auto sendVirtualMidi = [&](const juce::MidiMessage&, int)
    {
    };
#endif

    std::int64_t blockStartSample = processedSamplesFallback;
    double hostBpm = 0.0;
    bool hostIsPlaying = false;

    if (auto* playHead = getPlayHead())
    {
        if (const auto pos = playHead->getPosition())
        {
            if (const auto timeInSamples = pos->getTimeInSamples())
                blockStartSample = *timeInSamples;

            if (const auto bpm = pos->getBpm())
                hostBpm = *bpm;

            hostIsPlaying = pos->getIsPlaying();
        }
    }

    const std::int64_t blockEndSample = blockStartSample + numSamples;

    auto scheduledLess = [](const ScheduledShortMidi& a, const ScheduledShortMidi& b)
    {
        return a.sampleTime > b.sampleTime; // min-heap by sampleTime
    };

    auto popScheduled = [&]() -> ScheduledShortMidi
    {
        std::pop_heap(scheduledMidiHeap.begin(), scheduledMidiHeap.begin() + scheduledMidiHeapSize, scheduledLess);
        const auto item = scheduledMidiHeap[static_cast<std::size_t>(scheduledMidiHeapSize - 1)];
        --scheduledMidiHeapSize;
        return item;
    };

    while (scheduledMidiHeapSize > 0)
    {
        const auto& top = scheduledMidiHeap[0];

        if (top.sampleTime < blockStartSample)
        {
            (void) popScheduled();
            continue;
        }

        if (top.sampleTime >= blockEndSample)
            break;

        const auto item = popScheduled();
        const int offset = static_cast<int>(item.sampleTime - blockStartSample);

        const juce::MidiMessage msg(item.data.data(), static_cast<int>(item.size));
        midiMessages.addEvent(msg, offset);
        sendVirtualMidi(msg, offset);
    }

    // Scene params (safe to read atomically on audio thread).
    const float gravityX = apvts.getRawParameterValue("gravityX")->load();
    const float gravityY = apvts.getRawParameterValue("gravityY")->load();
    const float gravityZ = apvts.getRawParameterValue("gravityZ")->load();
    const float restitution = apvts.getRawParameterValue("restitution")->load();
    const float friction = apvts.getRawParameterValue("friction")->load();
    const float linearDamping = apvts.getRawParameterValue("linearDamping")->load();
    const float angularDamping = apvts.getRawParameterValue("angularDamping")->load();
    physics.setSceneParams(gravityX, gravityY, gravityZ, restitution, friction, linearDamping, angularDamping);
    const int ballCount = static_cast<int>(apvts.getRawParameterValue("ballCount")->load());
    physics.setBallCount(ballCount);

    const int motionModeIndex = static_cast<int>(apvts.getRawParameterValue("motionMode")->load());
    const float cruiseSpeed = apvts.getRawParameterValue("cruiseSpeed")->load();
    const auto motionMode = (motionModeIndex == 1) ? PhysicsEngine::MotionMode::constantSpeed : PhysicsEngine::MotionMode::dampedPhysics;
    physics.setMotionMode(motionMode, cruiseSpeed);

    const int containerShapeIndex = static_cast<int>(apvts.getRawParameterValue("containerShape")->load());
    const auto containerShape = static_cast<PhysicsEngine::ContainerShape>(containerShapeIndex);
    physics.setContainerShape(containerShape);

    const float baseFreq = apvts.getRawParameterValue("baseFreq")->load();
    const float cutoffMin = apvts.getRawParameterValue("cutoffMin")->load();
    const float cutoffMax = apvts.getRawParameterValue("cutoffMax")->load();
    const float resonance = apvts.getRawParameterValue("resonance")->load();
    const float droneDb = apvts.getRawParameterValue("droneLevelDb")->load();
    const float impactDb = apvts.getRawParameterValue("impactLevelDb")->load();
    const float outDb = apvts.getRawParameterValue("outputGainDb")->load();

    const float envAttack = apvts.getRawParameterValue("envAttack")->load();
    const float envDecay = apvts.getRawParameterValue("envDecay")->load();
    impactEnv.setParameters(juce::ADSR::Parameters { envAttack, envDecay, 0.0f, 0.05f });

    const float impactRef = std::max(0.001f, apvts.getRawParameterValue("impactRef")->load());

    const float droneGain = dbToGain(droneDb);
    const float impactGain = dbToGain(impactDb);
    const float outputGain = dbToGain(outDb);

    std::array<int, KineticFluxMod::numRoutes> routeSource {};
    std::array<int, KineticFluxMod::numRoutes> routeTarget {};
    std::array<float, KineticFluxMod::numRoutes> routeAmount {};
    std::array<float, KineticFluxMod::numRoutes> routeLagCoeff {};

    bool anyRouteTargetsResonance = false;

    for (int i = 0; i < KineticFluxMod::numRoutes; ++i)
    {
        routeSource[static_cast<std::size_t>(i)] = static_cast<int>(apvts.getRawParameterValue(KineticFluxMod::routeSourceParamId(i))->load());
        routeTarget[static_cast<std::size_t>(i)] = static_cast<int>(apvts.getRawParameterValue(KineticFluxMod::routeTargetParamId(i))->load());
        routeAmount[static_cast<std::size_t>(i)] = apvts.getRawParameterValue(KineticFluxMod::routeAmountParamId(i))->load();

        const float lagMs = apvts.getRawParameterValue(KineticFluxMod::routeLagParamId(i))->load();
        if (lagMs <= 0.0f)
        {
            routeLagCoeff[static_cast<std::size_t>(i)] = 1.0f;
        }
        else
        {
            const float lagSec = lagMs / 1000.0f;
            const float a = std::exp(-1.0f / (lagSec * static_cast<float>(currentSampleRate)));
            routeLagCoeff[static_cast<std::size_t>(i)] = 1.0f - a;
        }

        if (routeTarget[static_cast<std::size_t>(i)] == KineticFluxMod::targetResonance)
            anyRouteTargetsResonance = true;
    }

    const float baseResNorm = resonanceToNorm(resonance);
    if (!anyRouteTargetsResonance)
        filter.setResonance(resonance);

    const float midiNoteLengthMs = apvts.getRawParameterValue("midiNoteLengthMs")->load();
    const int noteLengthSamples = std::max(1, static_cast<int>(std::round((midiNoteLengthMs / 1000.0f) * static_cast<float>(currentSampleRate))));

    const int midiChannel = juce::jlimit(1, 16, static_cast<int>(apvts.getRawParameterValue("midiChannel")->load()));
    const std::array<int, PhysicsEngine::maxBalls> midiNotes {
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall1")->load()),
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall2")->load()),
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall3")->load()),
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall4")->load()),
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall5")->load()),
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall6")->load()),
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall7")->load()),
        static_cast<int>(apvts.getRawParameterValue("midiNoteBall8")->load()),
    };

    const int seqModeIndex = static_cast<int>(apvts.getRawParameterValue("seqMode")->load());
    const int seqClockIndex = static_cast<int>(apvts.getRawParameterValue("seqClock")->load());
    const bool seqPlay = apvts.getRawParameterValue("seqPlay")->load() >= 0.5f;
    const bool seqReset = apvts.getRawParameterValue("seqReset")->load() >= 0.5f;
    const int seqPatternParam = static_cast<int>(apvts.getRawParameterValue("seqPattern")->load());
    const bool seqFill = apvts.getRawParameterValue("seqFill")->load() >= 0.5f;
    const bool seqRecordParam = apvts.getRawParameterValue("seqRecord")->load() >= 0.5f;
    const bool seqClearOnRecord = apvts.getRawParameterValue("seqClearOnRecord")->load() >= 0.5f;
    const auto seqSeedParam = static_cast<std::uint32_t>(apvts.getRawParameterValue("seqSeed")->load());

    const bool outputImpact = (seqModeIndex == 0) || (seqModeIndex == 2) || (seqModeIndex == 3);
    const bool outputSequencer = (seqModeIndex == 1) || (seqModeIndex == 2);
    const bool recordImpacts = seqRecordParam || (seqModeIndex == 3);

#if JucePlugin_Build_Standalone
    const bool midiCcEnabled = apvts.getRawParameterValue("midiCcEnabled")->load() >= 0.5f;
    const int midiCcBase = juce::jlimit(0, 80, static_cast<int>(apvts.getRawParameterValue("midiCcBase")->load()));

    const float speedRefParam = apvts.getRawParameterValue("speedRef")->load();
    const float angularVelRefParam = apvts.getRawParameterValue("angularVelRef")->load();
    const float proximityMaxMetersParam = apvts.getRawParameterValue("proximityMax")->load();
#endif

    const bool quantizeEnabled = apvts.getRawParameterValue("quantizeEnabled")->load() >= 0.5f;
    const int quantizeGridIndex = static_cast<int>(apvts.getRawParameterValue("quantizeGrid")->load());
    const int quantizeModeIndex = static_cast<int>(apvts.getRawParameterValue("quantizeMode")->load());
    const double quantizeSwing01 = juce::jlimit(0.0, 1.0, static_cast<double>(apvts.getRawParameterValue("quantizeSwing")->load()) / 100.0);

    double gridBpm = static_cast<double>(apvts.getRawParameterValue("quantizeBpm")->load());
    if (seqClockIndex == 1 && hostBpm > 0.0)
        gridBpm = hostBpm;

    int stepsPerBeat = 4;
    switch (quantizeGridIndex)
    {
        case 0: stepsPerBeat = 1; break; // 1/4
        case 1: stepsPerBeat = 2; break; // 1/8
        case 2: stepsPerBeat = 3; break; // 1/8T
        case 3: stepsPerBeat = 4; break; // 1/16
        case 4: stepsPerBeat = 6; break; // 1/16T
        case 5: stepsPerBeat = 8; break; // 1/32
        default: break;
    }

    const int stepTicks = juce::jlimit(1, 24, 24 / std::max(1, stepsPerBeat));

    const double safeBpm = std::max(1.0, gridBpm);
    const double samplesPerBeat = (60.0 / safeBpm) * currentSampleRate;
    const double gridSamplesFromBpm = std::max(1.0, samplesPerBeat / static_cast<double>(stepsPerBeat));
    const bool isTripletGrid = (quantizeGridIndex == 2) || (quantizeGridIndex == 4);
    const bool globalSwingApplies = !isTripletGrid && stepsPerBeat >= 2 && quantizeSwing01 > 0.0;

    auto nextRngU32 = [&]() -> std::uint32_t
    {
        std::uint32_t x = (sequencerRngState != 0u) ? sequencerRngState : 0x12345678u;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        sequencerRngState = x;
        return x;
    };

    auto nextRng01 = [&]() -> float
    {
        return static_cast<float>((nextRngU32() >> 8) & 0x00FFFFFFu) * (1.0f / 16777216.0f);
    };

    auto pushCaptureEvent = [&](int pattern, int lane, int step, juce::uint8 velocity)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        captureEventFifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return;

        auto& item = captureEventQueue[static_cast<std::size_t>(start1)];
        item.pattern = pattern;
        item.lane = lane;
        item.step = step;
        item.velocity = velocity;

        captureEventFifo.finishedWrite(1);
    };

    auto pushScheduled = [&](const juce::MidiMessage& m, std::int64_t sampleTime)
    {
        const int sz = m.getRawDataSize();
        if (sz <= 0 || sz > 3)
            return;

        if (scheduledMidiHeapSize >= scheduledMidiCapacity)
            return;

        ScheduledShortMidi item;
        item.sampleTime = sampleTime;
        item.size = static_cast<juce::uint8>(sz);

        const auto* data = m.getRawData();
        for (int i = 0; i < sz; ++i)
            item.data[static_cast<std::size_t>(i)] = static_cast<juce::uint8>(data[i]);

        scheduledMidiHeap[static_cast<std::size_t>(scheduledMidiHeapSize)] = item;
        ++scheduledMidiHeapSize;
        std::push_heap(scheduledMidiHeap.begin(), scheduledMidiHeap.begin() + scheduledMidiHeapSize, scheduledLess);
    };

    auto scheduleMidiAtSample = [&](const juce::MidiMessage& m, std::int64_t sampleTime)
    {
        sampleTime = std::max(sampleTime, blockStartSample);
        const auto offset = sampleTime - blockStartSample;
        if (offset >= 0 && offset < static_cast<std::int64_t>(numSamples))
        {
            const int sampleOffset = static_cast<int>(offset);
            midiMessages.addEvent(m, sampleOffset);
            sendVirtualMidi(m, sampleOffset);
            return;
        }

        pushScheduled(m, sampleTime);
    };

    auto quantizeSampleTime = [&](std::int64_t sampleTime, double gridSamples, bool applySwing) -> std::int64_t
    {
        if (!quantizeEnabled)
            return sampleTime;

        const double x = static_cast<double>(sampleTime - sequencerOriginSample) / gridSamples;
        const double k = (quantizeModeIndex == 0) ? std::ceil(x - 1.0e-12) : std::floor(x + 0.5);

        const auto step = static_cast<std::int64_t>(std::llround(k));
        auto q = sequencerOriginSample + static_cast<std::int64_t>(std::llround(static_cast<double>(step) * gridSamples));

        if (applySwing && globalSwingApplies && (step & 1) != 0)
        {
            const auto swingSamples = static_cast<std::int64_t>(std::llround((gridSamples / 3.0) * quantizeSwing01));
            q += std::max<std::int64_t>(0, swingSamples);
        }

        return std::max(sampleTime, q);
    };

    auto applySequencerCommand = [&](const SequencerCommand& cmd)
    {
        const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, static_cast<int>(cmd.pattern));
        auto& pat = sequencerRuntime.patterns[static_cast<std::size_t>(patIndex)];

        switch (cmd.type)
        {
            case SequencerCommandType::setStep:
            {
                const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, static_cast<int>(cmd.lane));
                const int stepIndex = juce::jlimit(0, KineticFluxSequencer::maxSteps - 1, static_cast<int>(cmd.step));
                auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);
                s.enabled = cmd.a != 0;
                s.velocity = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(cmd.b)));
                s.probability = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(cmd.c)));
                s.micro = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(cmd.d)));
                s.ratchet = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(cmd.direction)));
                const auto cond = juce::jlimit(0, 2, static_cast<int>(cmd.amount));
                s.condition = static_cast<KineticFluxSequencer::StepCondition>(cond);
                break;
            }

            case SequencerCommandType::setLane:
            {
                const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, static_cast<int>(cmd.lane));
                auto& lane = pat.lanes[static_cast<std::size_t>(laneIndex)];
                lane.length = juce::jlimit(1, KineticFluxSequencer::maxSteps, static_cast<int>(cmd.a));
                lane.mute = cmd.b != 0;
                lane.solo = cmd.c != 0;
                lane.swing = static_cast<juce::uint8>(juce::jlimit(0, 100, static_cast<int>(cmd.direction)));
                break;
            }

            case SequencerCommandType::setPatternLength:
                pat.length = juce::jlimit(1, KineticFluxSequencer::maxSteps, static_cast<int>(cmd.a));
                break;

            case SequencerCommandType::clearPattern:
            {
                for (auto& s : pat.steps)
                {
                    s.enabled = false;
                    s.velocity = 100;
                    s.probability = 127;
                    s.micro = 0;
                    s.ratchet = 1;
                    s.condition = KineticFluxSequencer::StepCondition::always;
                }
                break;
            }

            case SequencerCommandType::randomizePattern:
            {
                juce::Random r(static_cast<int>(cmd.seed));
                for (int laneIndex = 0; laneIndex < KineticFluxSequencer::maxLanes; ++laneIndex)
                {
                    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
                    {
                        auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);
                        const bool on = r.nextFloat() < 0.25f;
                        s.enabled = on;
                        s.velocity = static_cast<juce::uint8>(juce::jlimit(1, 127, 60 + r.nextInt(68)));
                        s.probability = 127;
                        s.micro = 0;
                        s.ratchet = 1;
                        s.condition = KineticFluxSequencer::StepCondition::always;
                    }
                }
                break;
            }

            case SequencerCommandType::rotatePattern:
            {
                const int amt = juce::jlimit(0, KineticFluxSequencer::maxSteps - 1, static_cast<int>(cmd.amount));
                if (amt <= 0)
                    break;

                const bool right = cmd.direction != 0;

                for (int laneIndex = 0; laneIndex < KineticFluxSequencer::maxLanes; ++laneIndex)
                {
                    std::array<KineticFluxSequencer::Step, KineticFluxSequencer::maxSteps> tmp {};
                    for (int s = 0; s < KineticFluxSequencer::maxSteps; ++s)
                        tmp[static_cast<std::size_t>(s)] = KineticFluxSequencer::stepAt(pat, laneIndex, s);

                    for (int s = 0; s < KineticFluxSequencer::maxSteps; ++s)
                    {
                        const int src = right ? ((s - amt + KineticFluxSequencer::maxSteps) % KineticFluxSequencer::maxSteps)
                                              : ((s + amt) % KineticFluxSequencer::maxSteps);
                        KineticFluxSequencer::stepAt(pat, laneIndex, s) = tmp[static_cast<std::size_t>(src)];
                    }
                }
                break;
            }

            case SequencerCommandType::setChain:
            {
                if (cmd.a == 0)
                {
                    sequencerRuntime.chain.enabled = cmd.b != 0;
                    sequencerRuntime.chain.length = juce::jlimit(1, KineticFluxSequencer::maxPatterns, static_cast<int>(cmd.c));
                }
                else
                {
                    const int slot = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, static_cast<int>(cmd.lane));
                    const int v = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, static_cast<int>(cmd.step));
                    sequencerRuntime.chain.order[static_cast<std::size_t>(slot)] = v;
                }
                break;
            }

            default: break;
        }
    };

    auto drainSequencerCommands = [&]()
    {
        for (;;)
        {
            int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
            sequencerCommandFifo.prepareToRead(sequencerCommandCapacity, start1, size1, start2, size2);
            const int total = size1 + size2;
            if (total <= 0)
                break;

            for (int i = 0; i < size1; ++i)
                applySequencerCommand(sequencerCommandQueue[static_cast<std::size_t>(start1 + i)]);

            for (int i = 0; i < size2; ++i)
                applySequencerCommand(sequencerCommandQueue[static_cast<std::size_t>(start2 + i)]);

            sequencerCommandFifo.finishedRead(total);
        }
    };

    drainSequencerCommands();

    auto resetSequencerTransport = [&](std::int64_t originSample)
    {
        sequencerOriginSample = originSample;
        sequencerLastStep = -1;
        sequencerChainPos = 0;
        sequencerPatternPos = 0;
        sequencerPatternLen = 16;
        sequencerRngState = (seqSeedParam != 0u) ? (seqSeedParam ^ 0xA3C59AC3u) : 0x12345678u;
    };

    const bool resetEdge = seqReset && !sequencerLastReset;
    sequencerLastReset = seqReset;

    if (resetEdge)
        resetSequencerTransport(blockStartSample);

    const bool playingInternalHost = (seqClockIndex == 1) ? hostIsPlaying : seqPlay;
    const bool playing = (seqClockIndex == 2) ? midiClock.running : playingInternalHost;

    if (playing && !sequencerWasPlaying && seqClockIndex != 2)
        resetSequencerTransport(blockStartSample);

    if (recordImpacts && !sequencerLastRecord && seqClearOnRecord)
    {
        const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, seqPatternParam);
        for (auto& s : sequencerRuntime.patterns[static_cast<std::size_t>(patIndex)].steps)
            s.enabled = false;
        pushCaptureEvent(patIndex, -1, -1, 0);
    }
    sequencerLastRecord = recordImpacts;

    auto emitSequencerStep = [&](std::int64_t stepIndex, std::int64_t stepStartSample, double stepSamples)
    {
        juce::ignoreUnused(stepIndex);
        if (!outputSequencer)
            return;

        const int basePattern = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, seqPatternParam);
        int patternIndex = basePattern;
        if (sequencerRuntime.chain.enabled)
        {
            const int chainLen = juce::jlimit(1, KineticFluxSequencer::maxPatterns, sequencerRuntime.chain.length);
            const int slot = juce::jlimit(0, chainLen - 1, sequencerChainPos);
            patternIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, sequencerRuntime.chain.order[static_cast<std::size_t>(slot)]);
        }

        auto& pat = sequencerRuntime.patterns[static_cast<std::size_t>(patternIndex)];
        const int patLen = juce::jlimit(1, KineticFluxSequencer::maxSteps, pat.length);
        const int patPos = juce::jlimit(0, patLen - 1, sequencerPatternPos);

        sequencerPatternLen = patLen;

        uiSequencerPattern.store(patternIndex, std::memory_order_relaxed);
        uiSequencerStep.store(patPos, std::memory_order_relaxed);

        bool anySolo = false;
        for (int laneIndex = 0; laneIndex < std::min(ballCount, KineticFluxSequencer::maxLanes); ++laneIndex)
            anySolo = anySolo || pat.lanes[static_cast<std::size_t>(laneIndex)].solo;

        const bool isOffStep = (patPos & 1) != 0;

        for (int laneIndex = 0; laneIndex < std::min(ballCount, KineticFluxSequencer::maxLanes); ++laneIndex)
        {
            const auto& lane = pat.lanes[static_cast<std::size_t>(laneIndex)];
            if (lane.mute)
                continue;
            if (anySolo && !lane.solo)
                continue;

            const int laneLen = juce::jlimit(1, KineticFluxSequencer::maxSteps, lane.length);
            const int laneStep = patPos % laneLen;
            const auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, laneStep);
            if (!s.enabled)
                continue;

            if (s.condition == KineticFluxSequencer::StepCondition::fillOnly && !seqFill)
                continue;
            if (s.condition == KineticFluxSequencer::StepCondition::notFill && seqFill)
                continue;

            const float prob = static_cast<float>(s.probability) / 127.0f;
            if (prob < 1.0f && nextRng01() > prob)
                continue;

            const int note = juce::jlimit(0, 127, midiNotes[static_cast<std::size_t>(laneIndex)]);
            const int vel = juce::jlimit(1, 127, static_cast<int>(s.velocity));

            const double swing01Lane = (lane.swing > 0) ? (static_cast<double>(lane.swing) / 100.0) : quantizeSwing01;
            const bool swingThisLane = isOffStep && !isTripletGrid && stepsPerBeat >= 2 && swing01Lane > 0.0;
            const std::int64_t swingSamples = swingThisLane ? static_cast<std::int64_t>(std::llround((stepSamples / 3.0) * swing01Lane)) : 0;

            const std::int64_t stepBase = stepStartSample + std::max<std::int64_t>(0, swingSamples);
            const std::int64_t microSamples = static_cast<std::int64_t>(std::llround((stepSamples * static_cast<double>(s.micro)) / 100.0));

            const int ratchet = juce::jlimit(1, 8, static_cast<int>(s.ratchet));
            const double ratchetInterval = stepSamples / static_cast<double>(ratchet);

            for (int r = 0; r < ratchet; ++r)
            {
                const std::int64_t rep = static_cast<std::int64_t>(std::llround(static_cast<double>(r) * ratchetInterval));
                const std::int64_t onTime = stepBase + microSamples + rep;
                const std::int64_t offTime = onTime + static_cast<std::int64_t>(noteLengthSamples);

                const auto on = juce::MidiMessage::noteOn(midiChannel, note, static_cast<juce::uint8>(vel));
                const auto off = juce::MidiMessage::noteOff(midiChannel, note);

                scheduleMidiAtSample(on, onTime);
                scheduleMidiAtSample(off, offTime);
            }
        }

        ++sequencerPatternPos;
        if (sequencerPatternPos >= patLen)
        {
            sequencerPatternPos = 0;
            if (sequencerRuntime.chain.enabled)
            {
                const int chainLen = juce::jlimit(1, KineticFluxSequencer::maxPatterns, sequencerRuntime.chain.length);
                sequencerChainPos = (sequencerChainPos + 1) % chainLen;
            }
        }
    };

    // MIDI clock parsing (when enabled) can trigger steps at exact clock timestamps.
    if (seqClockIndex == 2)
    {
        for (const auto metadata : incomingMidi)
        {
            const auto msg = metadata.getMessage();
            const auto t = blockStartSample + static_cast<std::int64_t>(metadata.samplePosition);

            if (msg.isMidiStart())
            {
                midiClock.running = true;
                midiClock.tickCount = 0;
                midiClock.lastTickSample = t;
                midiClock.samplesPerTick = 0.0;
                resetSequencerTransport(t);
                emitSequencerStep(0, t, gridSamplesFromBpm);
                continue;
            }

            if (msg.isMidiStop())
            {
                midiClock.running = false;
                continue;
            }

            if (msg.isMidiContinue())
            {
                midiClock.running = true;
                continue;
            }

            if (msg.isSongPositionPointer())
            {
                const auto spp = static_cast<std::int64_t>(msg.getSongPositionPointerMidiBeat());
                midiClock.tickCount = spp * 6;
                continue;
            }

            if (msg.isMidiClock() && midiClock.running)
            {
                if (midiClock.lastTickSample >= 0)
                {
                    const auto dt = t - midiClock.lastTickSample;
                    if (dt > 0)
                    {
                        midiClock.samplesPerTick = (midiClock.samplesPerTick <= 0.0)
                            ? static_cast<double>(dt)
                            : (midiClock.samplesPerTick * 0.90 + static_cast<double>(dt) * 0.10);
                    }
                }

                midiClock.lastTickSample = t;
                ++midiClock.tickCount;

                if ((midiClock.tickCount % stepTicks) == 0)
                {
                    const auto stepIndex = midiClock.tickCount / stepTicks;
                    if (stepIndex > sequencerLastStep)
                    {
                        const double stepSamples = (midiClock.samplesPerTick > 0.0) ? (midiClock.samplesPerTick * stepTicks) : gridSamplesFromBpm;
                        emitSequencerStep(stepIndex, t, stepSamples);
                        sequencerLastStep = stepIndex;
                    }
                }
            }
        }
    }
    else if (playing && outputSequencer)
    {
        const double stepSamples = gridSamplesFromBpm;
        const auto startStep = static_cast<std::int64_t>(std::floor(static_cast<double>(blockStartSample - sequencerOriginSample) / stepSamples));
        const auto endStep = static_cast<std::int64_t>(std::floor(static_cast<double>((blockEndSample - 1) - sequencerOriginSample) / stepSamples));

        for (std::int64_t stepIndex = startStep; stepIndex <= endStep; ++stepIndex)
        {
            if (stepIndex <= sequencerLastStep)
                continue;

            const auto stepStart = sequencerOriginSample + static_cast<std::int64_t>(std::llround(static_cast<double>(stepIndex) * stepSamples));
            if (stepStart < blockStartSample)
                continue;

            emitSequencerStep(stepIndex, stepStart, stepSamples);
            sequencerLastStep = stepIndex;
        }
    }

    const bool playingNow = (seqClockIndex == 2) ? midiClock.running : playingInternalHost;
    sequencerWasPlaying = playingNow;

    int sampleIndex = 0;
    int safetySteps = 0;

    while (sampleIndex < numSamples)
    {
        if (samplesUntilNextPhysicsStep <= 0.0)
        {
            const auto impactCountThisStep = pendingImpactCount;
            std::array<ImpactEvent, PhysicsEngine::maxImpactEvents> impactsThisStep {};
            for (std::size_t i = 0; i < impactCountThisStep; ++i)
                impactsThisStep[i] = pendingImpacts[i];

            const float impactNormThisStep = triggerPendingImpacts();
            juce::ignoreUnused(impactNormThisStep);

            // Physics boundary is at sampleIndex: emit drum hits based on Impact events.
            // Mapping: on container impacts, each ball outputs its configured MIDI note (defaults: Ball 1..8 = 36..43).
            if (impactCountThisStep > 0)
            {
                const std::int64_t boundarySampleTime = blockStartSample + static_cast<std::int64_t>(sampleIndex);

                for (std::size_t i = 0; i < impactCountThisStep; ++i)
                {
                    const auto& ev = impactsThisStep[i];
                    if (ev.kind != ImpactEvent::Kind::container)
                        continue;

                    const int ball = static_cast<int>(ev.ballA);
                    if (ball < 0)
                        continue;

                    const int lane = juce::jlimit(0, static_cast<int>(PhysicsEngine::maxBalls) - 1, ball);
                    const int note = juce::jlimit(0, 127, midiNotes[static_cast<std::size_t>(lane)]);
                    const int vel = juce::jlimit(1, 127, static_cast<int>(std::round(clamp01(ev.impulse / impactRef) * 127.0f)));

                    if (recordImpacts && playing)
                    {
                        const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, seqPatternParam);
                        auto& pat = sequencerRuntime.patterns[static_cast<std::size_t>(patIndex)];
                        auto& laneState = pat.lanes[static_cast<std::size_t>(lane)];
                        const int laneLen = juce::jlimit(1, KineticFluxSequencer::maxSteps, laneState.length);

                        const auto qTime = quantizeSampleTime(boundarySampleTime, gridSamplesFromBpm, false);
                        const auto stepIndex = static_cast<std::int64_t>(
                            std::llround(static_cast<double>(qTime - sequencerOriginSample) / gridSamplesFromBpm));
                        const int stepInLane = static_cast<int>(juce::jlimit<std::int64_t>(0, laneLen - 1, stepIndex % laneLen));

                        auto& s = KineticFluxSequencer::stepAt(pat, lane, stepInLane);
                        s.enabled = true;
                        s.velocity = static_cast<juce::uint8>(vel);
                        s.probability = 127;
                        s.micro = 0;
                        s.ratchet = 1;
                        s.condition = KineticFluxSequencer::StepCondition::always;

                        pushCaptureEvent(patIndex, lane, stepInLane, static_cast<juce::uint8>(vel));
                    }

                    if (playing && outputImpact)
                    {
                        const auto onTime = quantizeSampleTime(boundarySampleTime, gridSamplesFromBpm, true);
                        const auto offTime = onTime + static_cast<std::int64_t>(noteLengthSamples);

                        const auto on = juce::MidiMessage::noteOn(midiChannel, note, static_cast<juce::uint8>(vel));
                        const auto off = juce::MidiMessage::noteOff(midiChannel, note);

                        scheduleMidiAtSample(on, onTime);
                        scheduleMidiAtSample(off, offTime);
                    }
                }
            }

#if JucePlugin_Build_Standalone
            if (midiCcEnabled)
            {
                if (!lastMidiCcEnabled || midiCcBase != lastMidiCcBase || midiChannel != lastMidiChannel)
                {
                    lastMidiCcValues.fill(-1);
                    lastMidiCcEnabled = true;
                    lastMidiCcBase = midiCcBase;
                    lastMidiChannel = midiChannel;
                }

                std::array<float, PhysicsEngine::maxBalls> impactPerBall {};
                if (impactCountThisStep > 0)
                {
                    for (std::size_t i = 0; i < impactCountThisStep; ++i)
                    {
                        const auto& ev = impactsThisStep[i];
                        const float norm = clamp01(ev.impulse / impactRef);

                        const int a = static_cast<int>(ev.ballA);
                        if (a >= 0 && a < static_cast<int>(PhysicsEngine::maxBalls))
                            impactPerBall[static_cast<std::size_t>(a)] = std::max(impactPerBall[static_cast<std::size_t>(a)], norm);

                        const int b = static_cast<int>(ev.ballB);
                        if (b >= 0 && b < static_cast<int>(PhysicsEngine::maxBalls))
                            impactPerBall[static_cast<std::size_t>(b)] = std::max(impactPerBall[static_cast<std::size_t>(b)], norm);
                    }
                }

                auto ccFromBipolar = [](float v)
                {
                    const float v01 = (juce::jlimit(-1.0f, 1.0f, v) + 1.0f) * 0.5f;
                    return juce::jlimit(0, 127, static_cast<int>(std::round(v01 * 127.0f)));
                };

                auto ccFromUnipolar = [](float v)
                {
                    return juce::jlimit(0, 127, static_cast<int>(std::round(clamp01(v) * 127.0f)));
                };

                for (int ball = 0; ball < ballCount; ++ball)
                {
                    const auto flow = physics.getFlowForBallIndex(ball, speedRefParam, angularVelRefParam, proximityMaxMetersParam);

                    const std::array<int, midiCcPerBall> ccValues {
                        ccFromBipolar(flow.posX),
                        ccFromBipolar(flow.posY),
                        ccFromBipolar(flow.posZ),
                        ccFromUnipolar(flow.speed),
                        ccFromUnipolar(flow.proximity),
                        ccFromUnipolar(impactPerBall[static_cast<std::size_t>(ball)]),
                    };

                    const int baseIndex = ball * midiCcPerBall;

                    for (int i = 0; i < static_cast<int>(ccValues.size()); ++i)
                    {
                        const int idx = baseIndex + i;
                        const int v = ccValues[static_cast<std::size_t>(i)];
                        if (v == lastMidiCcValues[static_cast<std::size_t>(idx)])
                            continue;

                        const int ccNumber = midiCcBase + idx;
                        const auto cc = juce::MidiMessage::controllerEvent(midiChannel, ccNumber, v);

                        midiMessages.addEvent(cc, sampleIndex);
                        sendVirtualMidi(cc, sampleIndex);

                        lastMidiCcValues[static_cast<std::size_t>(idx)] = v;
                    }
                }
            }
            else
            {
                lastMidiCcEnabled = false;
            }
#endif

            flowPrev = flowNext;
            advancePhysicsOneStep();
            samplesUntilNextPhysicsStep += samplesPerPhysicsStep;

            if (++safetySteps > maxPhysicsStepsPerBlockSafety)
                break;
        }

        const int remaining = numSamples - sampleIndex;
        const int segmentSamples = std::max(1, std::min(remaining, static_cast<int>(std::ceil(samplesUntilNextPhysicsStep))));

        const double progressSamples = samplesPerPhysicsStep - samplesUntilNextPhysicsStep;

        for (int i = 0; i < segmentSamples; ++i)
        {
            const float alpha = static_cast<float>((progressSamples + static_cast<double>(i)) / samplesPerPhysicsStep);
            const FlowState flow {
                lerp(flowPrev.posX, flowNext.posX, alpha),
                lerp(flowPrev.posY, flowNext.posY, alpha),
                lerp(flowPrev.posZ, flowNext.posZ, alpha),
                lerp(flowPrev.speed, flowNext.speed, alpha),
                lerp(flowPrev.headingX, flowNext.headingX, alpha),
                lerp(flowPrev.headingY, flowNext.headingY, alpha),
                lerp(flowPrev.headingZ, flowNext.headingZ, alpha),
                lerp(flowPrev.angularVelocity, flowNext.angularVelocity, alpha),
                lerp(flowPrev.proximity, flowNext.proximity, alpha)
            };

            const float impactEnvValue = impactEnv.getNextSample() * impactVelocity;

            float cutoffNorm = 0.0f;
            float pan = 0.0f;
            float resonanceNorm = baseResNorm;

            for (int r = 0; r < KineticFluxMod::numRoutes; ++r)
            {
                const auto ri = static_cast<std::size_t>(r);

                const int src = routeSource[ri];
                const int tgt = routeTarget[ri];
                const float amt = routeAmount[ri];

                if (src == KineticFluxMod::sourceNone || tgt == KineticFluxMod::targetNone || amt == 0.0f)
                    continue;

                float raw = 0.0f;
                switch (src)
                {
                    case KineticFluxMod::sourceSpeed: raw = flow.speed; break;
                    case KineticFluxMod::sourcePosX: raw = flow.posX; break;
                    case KineticFluxMod::sourcePosY: raw = flow.posY; break;
                    case KineticFluxMod::sourceHeadingX: raw = flow.headingX; break;
                    case KineticFluxMod::sourceHeadingY: raw = flow.headingY; break;
                    case KineticFluxMod::sourcePosZ: raw = flow.posZ; break;
                    case KineticFluxMod::sourceHeadingZ: raw = flow.headingZ; break;
                    case KineticFluxMod::sourceAngularVelocity: raw = flow.angularVelocity; break;
                    case KineticFluxMod::sourceImpactEnv: raw = impactEnvValue; break;
                    case KineticFluxMod::sourceProximity: raw = flow.proximity; break;
                    default: break;
                }

                float& smoothed = routeSmoothers[ri];
                const float coeff = routeLagCoeff[ri];
                smoothed += coeff * (raw - smoothed);

                const float v = smoothed * amt;

                switch (tgt)
                {
                    case KineticFluxMod::targetCutoff: cutoffNorm += v; break;
                    case KineticFluxMod::targetPan: pan += v; break;
                    case KineticFluxMod::targetResonance: resonanceNorm += v; break;
                    default: break;
                }
            }

            cutoffNorm = clamp01(cutoffNorm);
            pan = clampf(pan, -1.0f, 1.0f);
            resonanceNorm = clamp01(resonanceNorm);

            const float cutoffHz = hzFromNorm(cutoffMin, cutoffMax, cutoffNorm);
            filter.setCutoffFrequency(cutoffHz);

            if (anyRouteTargetsResonance)
                filter.setResonance(resonanceFromNorm(resonanceNorm));

            const float leftGain = equalPowerLeft(pan);
            const float rightGain = equalPowerRight(pan);

            oscPhase += baseFreq / static_cast<float>(currentSampleRate);
            oscPhase -= std::floor(oscPhase);
            float s = std::sin(juce::MathConstants<float>::twoPi * oscPhase);

            s *= (droneGain + impactGain * impactEnvValue);
            s = filter.processSample(0, s);
            s *= outputGain;

            buffer.setSample(0, sampleIndex + i, s * leftGain);
            buffer.setSample(1, sampleIndex + i, s * rightGain);
        }

        sampleIndex += segmentSamples;
        samplesUntilNextPhysicsStep -= static_cast<double>(segmentSamples);
    }

    processedSamplesFallback = blockEndSample;

    // Update UI snapshot from the latest known physics state (flowNext is "world now").
    uiPosX.store(flowNext.posX, std::memory_order_relaxed);
    uiPosY.store(flowNext.posY, std::memory_order_relaxed);
    uiPosZ.store(flowNext.posZ, std::memory_order_relaxed);
    uiSpeed.store(flowNext.speed, std::memory_order_relaxed);
    uiProximity.store(flowNext.proximity, std::memory_order_relaxed);
    uiLastImpact.store(uiLastImpact.load(std::memory_order_relaxed) * 0.98f, std::memory_order_relaxed);

    uiBallCount.store(ballCount, std::memory_order_relaxed);
    const float speedRef = apvts.getRawParameterValue("speedRef")->load();
    int mostActiveIndex = -1;
    const auto balls = physics.getBallStates(speedRef, &mostActiveIndex);

    int driverIndex = mostActiveIndex;
    const int driverMode = static_cast<int>(apvts.getRawParameterValue("driverMode")->load());
    const int selectedBall = static_cast<int>(apvts.getRawParameterValue("selectedBall")->load());

    if (driverMode == 1
        && selectedBall >= 0
        && selectedBall < static_cast<int>(PhysicsEngine::maxBalls)
        && balls[static_cast<std::size_t>(selectedBall)].enabled)
    {
        driverIndex = selectedBall;
    }

    uiDriverBallIndex.store(driverIndex, std::memory_order_relaxed);

    for (std::size_t i = 0; i < PhysicsEngine::maxBalls; ++i)
    {
        uiBallPosX[i].store(balls[i].posX, std::memory_order_relaxed);
        uiBallPosY[i].store(balls[i].posY, std::memory_order_relaxed);
        uiBallPosZ[i].store(balls[i].posZ, std::memory_order_relaxed);
        uiBallSpeed[i].store(balls[i].speed, std::memory_order_relaxed);
        uiBallEnabled[i].store(balls[i].enabled ? 1 : 0, std::memory_order_relaxed);
    }

    // Keep physics stable in pathological cases: cap the number of steps per block.
    // (If this cap hits, audio continues; physics will "slow down" for that block.)
#endif

    juce::ScopedNoDenormals noDenormals;

    const juce::MidiBuffer incomingMidi(midiMessages);
    midiMessages.clear();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numChannels < 2 || numSamples <= 0)
    {
        buffer.clear();
        return;
    }

    buffer.clear();

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    juce::dsp::AudioBlock<float> audioBlock(buffer);

    {
        const juce::SpinLock::ScopedTryLockType lock(sampleSwapLock);
        if (lock.isLocked() && pendingGranularSourceReady)
        {
            granular.setSourceSample(std::move(pendingGranularSource), pendingGranularSourceSampleRate);
            pendingGranularSourceReady = false;
            granular.reset();
        }
    }

    std::int64_t blockStartSample = processedSamplesFallback;
    double hostBpm = 0.0;
    bool hostIsPlaying = false;

    if (auto* playHead = getPlayHead())
    {
        if (const auto pos = playHead->getPosition())
        {
            if (const auto timeInSamples = pos->getTimeInSamples())
                blockStartSample = *timeInSamples;

            if (const auto bpm = pos->getBpm())
                hostBpm = *bpm;

            hostIsPlaying = pos->getIsPlaying();
        }
    }

    const std::int64_t blockEndSample = blockStartSample + numSamples;

    // Scene params (safe to read atomically on audio thread).
    const float gravityX = apvts.getRawParameterValue("gravityX")->load();
    const float gravityY = apvts.getRawParameterValue("gravityY")->load();
    const float gravityZ = apvts.getRawParameterValue("gravityZ")->load();
    const float restitution = apvts.getRawParameterValue("restitution")->load();
    const float friction = apvts.getRawParameterValue("friction")->load();
    const float linearDamping = apvts.getRawParameterValue("linearDamping")->load();
    const float angularDamping = apvts.getRawParameterValue("angularDamping")->load();
    physics.setSceneParams(gravityX, gravityY, gravityZ, restitution, friction, linearDamping, angularDamping);

    const int ballCount = static_cast<int>(apvts.getRawParameterValue("ballCount")->load());
    physics.setBallCount(ballCount);

    const int motionModeIndex = static_cast<int>(apvts.getRawParameterValue("motionMode")->load());
    const float cruiseSpeed = apvts.getRawParameterValue("cruiseSpeed")->load();
    const auto motionMode = (motionModeIndex == 1) ? PhysicsEngine::MotionMode::constantSpeed : PhysicsEngine::MotionMode::dampedPhysics;
    physics.setMotionMode(motionMode, cruiseSpeed);

    const int containerShapeIndex = static_cast<int>(apvts.getRawParameterValue("containerShape")->load());
    const auto containerShape = static_cast<PhysicsEngine::ContainerShape>(containerShapeIndex);
    physics.setContainerShape(containerShape);

    const int seqClockIndex = static_cast<int>(apvts.getRawParameterValue("seqClock")->load());
    const bool seqPlay = apvts.getRawParameterValue("seqPlay")->load() >= 0.5f;

    auto resetTransport = [&](std::int64_t originSample)
    {
        sequencerOriginSample = originSample;
        sequencerRngState = 0x12345678u;
        granular.reset();
    };

    if (seqClockIndex == 2)
    {
        for (const auto metadata : incomingMidi)
        {
            const auto msg = metadata.getMessage();
            const auto t = blockStartSample + static_cast<std::int64_t>(metadata.samplePosition);

            if (msg.isMidiStart())
            {
                midiClock.running = true;
                midiClock.tickCount = 0;
                midiClock.lastTickSample = t;
                midiClock.samplesPerTick = 0.0;
                resetTransport(t);
                continue;
            }

            if (msg.isMidiStop())
            {
                midiClock.running = false;
                granular.reset();
                continue;
            }

            if (msg.isMidiContinue())
            {
                midiClock.running = true;
                continue;
            }

            if (msg.isSongPositionPointer())
            {
                const auto spp = static_cast<std::int64_t>(msg.getSongPositionPointerMidiBeat());
                midiClock.tickCount = spp * 6;
                continue;
            }

            if (msg.isMidiClock() && midiClock.running)
            {
                if (midiClock.lastTickSample >= 0)
                {
                    const auto dt = t - midiClock.lastTickSample;
                    if (dt > 0)
                    {
                        midiClock.samplesPerTick = (midiClock.samplesPerTick <= 0.0)
                            ? static_cast<double>(dt)
                            : (midiClock.samplesPerTick * 0.90 + static_cast<double>(dt) * 0.10);
                    }
                }

                midiClock.lastTickSample = t;
                ++midiClock.tickCount;
            }
        }
    }

    const bool playingInternalHost = (seqClockIndex == 1) ? hostIsPlaying : seqPlay;
    const bool playing = (seqClockIndex == 2) ? midiClock.running : playingInternalHost;

    if (playing && !sequencerWasPlaying && seqClockIndex != 2)
        resetTransport(blockStartSample);
    if (!playing && sequencerWasPlaying)
        granular.reset();
    sequencerWasPlaying = playing;

    // Quantize grid
    const bool quantizeEnabled = apvts.getRawParameterValue("quantizeEnabled")->load() >= 0.5f;
    const int quantizeGridIndex = static_cast<int>(apvts.getRawParameterValue("quantizeGrid")->load());
    const int quantizeModeIndex = static_cast<int>(apvts.getRawParameterValue("quantizeMode")->load());
    const double quantizeSwing01 = juce::jlimit(0.0, 1.0, static_cast<double>(apvts.getRawParameterValue("quantizeSwing")->load()) / 100.0);

    double gridBpm = static_cast<double>(apvts.getRawParameterValue("quantizeBpm")->load());
    if (seqClockIndex == 1 && hostBpm > 0.0)
        gridBpm = hostBpm;
    if (seqClockIndex == 2 && midiClock.samplesPerTick > 0.0)
    {
        const double quarterSamples = midiClock.samplesPerTick * 24.0;
        if (quarterSamples > 1.0)
            gridBpm = (60.0 * currentSampleRate) / quarterSamples;
    }

    int stepsPerBeat = 4;
    switch (quantizeGridIndex)
    {
        case 0: stepsPerBeat = 1; break; // 1/4
        case 1: stepsPerBeat = 2; break; // 1/8
        case 2: stepsPerBeat = 3; break; // 1/8T
        case 3: stepsPerBeat = 4; break; // 1/16
        case 4: stepsPerBeat = 6; break; // 1/16T
        case 5: stepsPerBeat = 8; break; // 1/32
        default: break;
    }

    const double safeBpm = std::max(1.0, gridBpm);
    const double samplesPerBeat = (60.0 / safeBpm) * currentSampleRate;
    const double gridSamplesFromBpm = std::max(1.0, samplesPerBeat / static_cast<double>(stepsPerBeat));
    const bool isTripletGrid = (quantizeGridIndex == 2) || (quantizeGridIndex == 4);
    const bool globalSwingApplies = !isTripletGrid && stepsPerBeat >= 2 && quantizeSwing01 > 0.0;

    auto nextRngU32 = [&]() -> std::uint32_t
    {
        std::uint32_t x = (sequencerRngState != 0u) ? sequencerRngState : 0x12345678u;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        sequencerRngState = x;
        return x;
    };

    auto nextRng01 = [&]() -> float
    {
        return static_cast<float>((nextRngU32() >> 8) & 0x00FFFFFFu) * (1.0f / 16777216.0f);
    };

    auto nextRngSigned = [&]() -> float
    {
        return nextRng01() * 2.0f - 1.0f;
    };

    auto quantizeSampleTime = [&](std::int64_t sampleTime, double gridSamples, bool applySwing) -> std::int64_t
    {
        if (!quantizeEnabled)
            return sampleTime;

        const double x = static_cast<double>(sampleTime - sequencerOriginSample) / gridSamples;
        const double k = (quantizeModeIndex == 0) ? std::ceil(x - 1.0e-12) : std::floor(x + 0.5);
        auto q = sequencerOriginSample + static_cast<std::int64_t>(std::llround(k * gridSamples));

        if (applySwing && globalSwingApplies)
        {
            const auto step = static_cast<std::int64_t>(k);
            if ((step & 1) != 0)
            {
                const auto swingSamples = static_cast<std::int64_t>(std::llround((gridSamples / 3.0) * quantizeSwing01));
                q += swingSamples;
            }
        }

        return q;
    };

    // Granular params
    const float grainLevelDb = apvts.getRawParameterValue("grainLevelDb")->load();
    const float grainLevel = dbToGain(grainLevelDb);
    const float grainLengthMs = apvts.getRawParameterValue("grainLengthMs")->load();
    const int grainLengthSamples = std::max(1, static_cast<int>(std::llround((static_cast<double>(grainLengthMs) / 1000.0) * currentSampleRate)));

    const int grainsPerImpact = juce::jlimit(1, 8, static_cast<int>(apvts.getRawParameterValue("grainsPerImpact")->load()));
    const float grainPitchSemis = apvts.getRawParameterValue("grainPitchSemis")->load();
    const float grainPitchJitterSemis = apvts.getRawParameterValue("grainPitchJitterSemis")->load();
    const float grainPitchFromZSemis = apvts.getRawParameterValue("grainPitchFromZSemis")->load();
    const float grainPosJitter = apvts.getRawParameterValue("grainPosJitter")->load();

    // FX params
    const bool fxFilterEnabled = apvts.getRawParameterValue("fxFilterEnabled")->load() >= 0.5f;
    const int fxFilterTypeIndex = static_cast<int>(apvts.getRawParameterValue("fxFilterType")->load());
    const float fxFilterCutoffHzBase = apvts.getRawParameterValue("fxFilterCutoffHz")->load();
    const float fxFilterCutoffMinHz = apvts.getRawParameterValue("fxFilterCutoffMinHz")->load();
    const float fxFilterCutoffMaxHz = apvts.getRawParameterValue("fxFilterCutoffMaxHz")->load();
    const float fxFilterSpeedToCutoff = apvts.getRawParameterValue("fxFilterSpeedToCutoff")->load();
    const float fxFilterResonance = apvts.getRawParameterValue("fxFilterResonance")->load();

    const bool fxDistEnabled = apvts.getRawParameterValue("fxDistEnabled")->load() >= 0.5f;
    const float fxDistDriveDbBase = apvts.getRawParameterValue("fxDistDriveDb")->load();
    const float fxDistDriveFromPosDb = apvts.getRawParameterValue("fxDistDriveFromPosDb")->load();
    const int fxDistModSourceIndex = static_cast<int>(apvts.getRawParameterValue("fxDistModSource")->load());
    const float fxDistMix = apvts.getRawParameterValue("fxDistMix")->load();

    const bool fxDelayEnabled = apvts.getRawParameterValue("fxDelayEnabled")->load() >= 0.5f;
    const float fxDelayTimeMsBase = apvts.getRawParameterValue("fxDelayTimeMs")->load();
    const float fxDelayTimeFromPosMs = apvts.getRawParameterValue("fxDelayTimeFromPosMs")->load();
    const int fxDelayModSourceIndex = static_cast<int>(apvts.getRawParameterValue("fxDelayModSource")->load());
    const float fxDelayFeedback = apvts.getRawParameterValue("fxDelayFeedback")->load();
    const float fxDelayMix = apvts.getRawParameterValue("fxDelayMix")->load();

    const bool fxReverbEnabled = apvts.getRawParameterValue("fxReverbEnabled")->load() >= 0.5f;
    const float fxReverbMixBase = apvts.getRawParameterValue("fxReverbMix")->load();
    const float fxReverbMixFromPos = apvts.getRawParameterValue("fxReverbMixFromPos")->load();
    const int fxReverbModSourceIndex = static_cast<int>(apvts.getRawParameterValue("fxReverbModSource")->load());
    const float fxReverbRoom = apvts.getRawParameterValue("fxReverbRoomSize")->load();
    const float fxReverbDamping = apvts.getRawParameterValue("fxReverbDamping")->load();
    const float fxReverbWidth = apvts.getRawParameterValue("fxReverbWidth")->load();

    const float outDb = apvts.getRawParameterValue("outputGainDb")->load();
    const float outputGain = dbToGain(outDb);
    const float gainAll = grainLevel * outputGain;

    const float impactRef = std::max(0.001f, apvts.getRawParameterValue("impactRef")->load());
    const float speedRefParam = apvts.getRawParameterValue("speedRef")->load();
    const float angularVelRefParam = apvts.getRawParameterValue("angularVelRef")->load();
    const float proximityMaxMetersParam = apvts.getRawParameterValue("proximityMax")->load();

    auto lerp = [](float a, float b, float t)
    {
        return a + (b - a) * t;
    };

    auto flowAt = [&](float alpha) -> FlowState
    {
        alpha = clamp01(alpha);
        return FlowState {
            lerp(flowPrev.posX, flowNext.posX, alpha),
            lerp(flowPrev.posY, flowNext.posY, alpha),
            lerp(flowPrev.posZ, flowNext.posZ, alpha),
            lerp(flowPrev.speed, flowNext.speed, alpha),
            lerp(flowPrev.headingX, flowNext.headingX, alpha),
            lerp(flowPrev.headingY, flowNext.headingY, alpha),
            lerp(flowPrev.headingZ, flowNext.headingZ, alpha),
            lerp(flowPrev.angularVelocity, flowNext.angularVelocity, alpha),
            lerp(flowPrev.proximity, flowNext.proximity, alpha),
        };
    };

    auto mod01FromSource = [&](int sourceIndex, const FlowState& flow) -> float
    {
        switch (sourceIndex)
        {
            case 0: return clamp01(std::sqrt(flow.posX * flow.posX + flow.posY * flow.posY + flow.posZ * flow.posZ) * (1.0f / std::sqrt(3.0f))); // Radius
            case 1: return clamp01((flow.posX + 1.0f) * 0.5f); // Pos X
            case 2: return clamp01((flow.posY + 1.0f) * 0.5f); // Pos Y
            case 3: return clamp01((flow.posZ + 1.0f) * 0.5f); // Pos Z
            case 4: return clamp01(flow.speed);               // Speed
            case 5: return clamp01(flow.proximity);           // Proximity
            default: break;
        }

        return 0.0f;
    };

    auto hzFrom01 = [](float minHz, float maxHz, float t) -> float
    {
        const float lo = std::max(0.001f, std::min(minHz, maxHz));
        const float hi = std::max(lo, std::max(minHz, maxHz));
        const float k = clamp01(t);
        return lo * std::pow(hi / lo, k);
    };

    if (fxFilterEnabled)
    {
        fxFilter.setType((fxFilterTypeIndex == 1) ? juce::dsp::StateVariableTPTFilterType::highpass
                                                  : juce::dsp::StateVariableTPTFilterType::lowpass);
        fxFilter.setResonance(juce::jlimit(0.1f, 2.0f, fxFilterResonance));
    }

    if (fxReverbEnabled)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = clamp01(fxReverbRoom);
        rp.damping = clamp01(fxReverbDamping);
        rp.width = clamp01(fxReverbWidth);
        rp.freezeMode = 0.0f;

        // Wet/Dry will be finalized per segment (ball-modulated).
        rp.wetLevel = clamp01(fxReverbMixBase);
        rp.dryLevel = clamp01(1.0f - fxReverbMixBase);
        fxReverb.setParameters(rp);
    }
    fxReverb.setEnabled(fxReverbEnabled);

    if (fxDelayEnabled)
    {
        const float delaySamples = (fxDelayTimeMsBase / 1000.0f) * static_cast<float>(currentSampleRate);
        const float maxDelaySamples = static_cast<float>(fxDelay.getMaximumDelayInSamples());
        fxDelay.setDelay(juce::jlimit(0.0f, maxDelaySamples, delaySamples));
    }

    int sampleIndex = 0;
    int safetySteps = 0;

    while (sampleIndex < numSamples)
    {
        if (samplesUntilNextPhysicsStep <= 0.0)
        {
            const auto impactCountThisStep = pendingImpactCount;
            std::array<ImpactEvent, PhysicsEngine::maxImpactEvents> impactsThisStep {};
            for (std::size_t i = 0; i < impactCountThisStep; ++i)
                impactsThisStep[i] = pendingImpacts[i];

            (void) triggerPendingImpacts();

            const std::int64_t boundarySampleTime = blockStartSample + static_cast<std::int64_t>(sampleIndex);

            if (playing && impactCountThisStep > 0)
            {
                for (std::size_t i = 0; i < impactCountThisStep; ++i)
                {
                    const auto& ev = impactsThisStep[i];
                    if (ev.kind != ImpactEvent::Kind::container)
                        continue;

                    const int ball = static_cast<int>(ev.ballA);
                    if (ball < 0 || ball >= static_cast<int>(PhysicsEngine::maxBalls))
                        continue;

                    const auto flow = physics.getFlowForBallIndex(ball, speedRefParam, angularVelRefParam, proximityMaxMetersParam);

                    const float velNorm = clamp01(ev.impulse / impactRef);
                    const float pan = clampf(flow.posX, -1.0f, 1.0f);

                    const float basePos01 = clamp01((flow.posY + 1.0f) * 0.5f);
                    const float basePitchSemis = grainPitchSemis + clampf(flow.posZ, -1.0f, 1.0f) * grainPitchFromZSemis;

                    auto onTime = quantizeSampleTime(boundarySampleTime, gridSamplesFromBpm, true);
                    onTime = std::max(onTime, boundarySampleTime);

                    for (int g = 0; g < grainsPerImpact; ++g)
                    {
                        const float pos01 = clamp01(basePos01 + nextRngSigned() * grainPosJitter);
                        const float pitchSemis = basePitchSemis + nextRngSigned() * grainPitchJitterSemis;
                        const float pitchRatio = std::pow(2.0f, pitchSemis / 12.0f);

                        GranularEngine::GrainParams p;
                        p.position01 = pos01;
                        p.durationSamples = grainLengthSamples;
                        p.pitchRatio = pitchRatio;
                        p.gain = gainAll * velNorm;
                        p.pan = pan;

                        granular.scheduleGrain(onTime, p);
                    }
                }
            }

            flowPrev = flowNext;
            advancePhysicsOneStep();
            samplesUntilNextPhysicsStep += samplesPerPhysicsStep;

            if (++safetySteps > maxPhysicsStepsPerBlockSafety)
                break;
        }

        const int remaining = numSamples - sampleIndex;
        const int segmentSamples = std::max(1, std::min(remaining, static_cast<int>(std::ceil(samplesUntilNextPhysicsStep))));

        const double progressSamples = samplesPerPhysicsStep - samplesUntilNextPhysicsStep;
        const float alphaMid = static_cast<float>((progressSamples + 0.5 * static_cast<double>(segmentSamples)) / samplesPerPhysicsStep);
        const FlowState flowMid = flowAt(alphaMid);

        const float distMod01 = mod01FromSource(fxDistModSourceIndex, flowMid);
        const float distDriveDb = fxDistDriveDbBase + fxDistDriveFromPosDb * distMod01;
        const float distDrive = dbToGain(distDriveDb);

        const float delayMod01 = mod01FromSource(fxDelayModSourceIndex, flowMid);
        const float delayTimeMs = fxDelayTimeMsBase + fxDelayTimeFromPosMs * delayMod01;
        const float delaySamples = (delayTimeMs / 1000.0f) * static_cast<float>(currentSampleRate);

        if (fxDelayEnabled)
        {
            const float maxDelaySamples = static_cast<float>(fxDelay.getMaximumDelayInSamples());
            fxDelay.setDelay(juce::jlimit(0.0f, maxDelaySamples, delaySamples));
        }

        if (fxFilterEnabled)
        {
            const float speedCutoffHz = hzFrom01(fxFilterCutoffMinHz, fxFilterCutoffMaxHz, clamp01(flowMid.speed));
            const float cutoffHz = lerp(fxFilterCutoffHzBase, speedCutoffHz, clamp01(fxFilterSpeedToCutoff));
            fxFilter.setCutoffFrequency(juce::jlimit(20.0f, 20000.0f, cutoffHz));
        }

        if (fxReverbEnabled)
        {
            const float revMod01 = mod01FromSource(fxReverbModSourceIndex, flowMid);
            const float revMix = clamp01(fxReverbMixBase + fxReverbMixFromPos * revMod01);

            auto rp = fxReverb.getParameters();
            rp.wetLevel = revMix;
            rp.dryLevel = clamp01(1.0f - revMix);
            fxReverb.setParameters(rp);
        }

        {
            for (int i = 0; i < segmentSamples; ++i)
            {
                const auto t = blockStartSample + static_cast<std::int64_t>(sampleIndex + i);

                float l = 0.0f;
                float r = 0.0f;

                if (playing)
                {
                    const auto out = granular.processSample(t);
                    l = out.first;
                    r = out.second;
                }

                if (fxFilterEnabled)
                {
                    l = fxFilter.processSample(0, l);
                    r = fxFilter.processSample(1, r);
                }

                if (fxDistEnabled)
                {
                    const float dl = std::tanh(l * distDrive);
                    const float dr = std::tanh(r * distDrive);
                    const float mix = clamp01(fxDistMix);
                    l = l + (dl - l) * mix;
                    r = r + (dr - r) * mix;
                }

                if (fxDelayEnabled)
                {
                    const float mix = clamp01(fxDelayMix);
                    const float fb = clamp01(fxDelayFeedback);

                    const float delayedL = fxDelay.popSample(0);
                    const float delayedR = fxDelay.popSample(1);

                    fxDelay.pushSample(0, l + delayedL * fb);
                    fxDelay.pushSample(1, r + delayedR * fb);

                    l = l + (delayedL - l) * mix;
                    r = r + (delayedR - r) * mix;
                }

                left[sampleIndex + i] = l;
                right[sampleIndex + i] = r;
            }
        }

        if (fxReverbEnabled)
        {
            auto subBlock = audioBlock.getSubBlock(static_cast<std::size_t>(sampleIndex), static_cast<std::size_t>(segmentSamples));
            juce::dsp::ProcessContextReplacing<float> ctx(subBlock);
            fxReverb.process(ctx);
        }

        sampleIndex += segmentSamples;
        samplesUntilNextPhysicsStep -= static_cast<double>(segmentSamples);
    }

    processedSamplesFallback = blockEndSample;

    // Update UI snapshot from the latest known physics state (flowNext is "world now").
    uiPosX.store(flowNext.posX, std::memory_order_relaxed);
    uiPosY.store(flowNext.posY, std::memory_order_relaxed);
    uiPosZ.store(flowNext.posZ, std::memory_order_relaxed);
    uiSpeed.store(flowNext.speed, std::memory_order_relaxed);
    uiProximity.store(flowNext.proximity, std::memory_order_relaxed);
    uiLastImpact.store(uiLastImpact.load(std::memory_order_relaxed) * 0.98f, std::memory_order_relaxed);

    uiBallCount.store(ballCount, std::memory_order_relaxed);
    const float speedRef = apvts.getRawParameterValue("speedRef")->load();
    int mostActiveIndex = -1;
    const auto balls = physics.getBallStates(speedRef, &mostActiveIndex);

    int driverIndex = mostActiveIndex;
    const int driverMode = static_cast<int>(apvts.getRawParameterValue("driverMode")->load());
    const int selectedBall = static_cast<int>(apvts.getRawParameterValue("selectedBall")->load());

    if (driverMode == 1
        && selectedBall >= 0
        && selectedBall < static_cast<int>(PhysicsEngine::maxBalls)
        && balls[static_cast<std::size_t>(selectedBall)].enabled)
    {
        driverIndex = selectedBall;
    }

    uiDriverBallIndex.store(driverIndex, std::memory_order_relaxed);

    for (std::size_t i = 0; i < PhysicsEngine::maxBalls; ++i)
    {
        uiBallPosX[i].store(balls[i].posX, std::memory_order_relaxed);
        uiBallPosY[i].store(balls[i].posY, std::memory_order_relaxed);
        uiBallPosZ[i].store(balls[i].posZ, std::memory_order_relaxed);
        uiBallSpeed[i].store(balls[i].speed, std::memory_order_relaxed);
        uiBallEnabled[i].store(balls[i].enabled ? 1 : 0, std::memory_order_relaxed);
    }
}

bool KineticFluxAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* KineticFluxAudioProcessor::createEditor()
{
    return new KineticFluxAudioProcessorEditor(*this);
}

void KineticFluxAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void KineticFluxAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState == nullptr)
        return;
    if (!xmlState->hasTagName(apvts.state.getType()))
        return;
    apvts.replaceState(juce::ValueTree::fromXml(*xmlState));

    const auto existing = apvts.state.getChildWithName("SEQUENCER");
    if (existing.isValid() && KineticFluxSequencer::fromValueTree(existing, sequencerStorage))
    {
        sequencerStateTree = existing;
    }
    else
    {
        KineticFluxSequencer::makeDefault(sequencerStorage);
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        if (existing.isValid())
            apvts.state.removeChild(existing, nullptr);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    sequencerRuntime = sequencerStorage;
    sequencerClipboardValid = false;
    sequencerClipboard = -1;
}

KineticFluxAudioProcessor::UiState KineticFluxAudioProcessor::getUiState() const
{
    UiState s;
    s.posX = uiPosX.load(std::memory_order_relaxed);
    s.posY = uiPosY.load(std::memory_order_relaxed);
    s.posZ = uiPosZ.load(std::memory_order_relaxed);
    s.speed = uiSpeed.load(std::memory_order_relaxed);
    s.proximity = uiProximity.load(std::memory_order_relaxed);
    s.lastImpact = uiLastImpact.load(std::memory_order_relaxed);

    s.ballCount = uiBallCount.load(std::memory_order_relaxed);
    s.driverBallIndex = uiDriverBallIndex.load(std::memory_order_relaxed);

    for (std::size_t i = 0; i < PhysicsEngine::maxBalls; ++i)
    {
        s.ballPosX[i] = uiBallPosX[i].load(std::memory_order_relaxed);
        s.ballPosY[i] = uiBallPosY[i].load(std::memory_order_relaxed);
        s.ballPosZ[i] = uiBallPosZ[i].load(std::memory_order_relaxed);
        s.ballSpeed[i] = uiBallSpeed[i].load(std::memory_order_relaxed);
        s.ballEnabled[i] = uiBallEnabled[i].load(std::memory_order_relaxed);
    }

    return s;
}

juce::String KineticFluxAudioProcessor::getLoadedSampleName() const
{
    const juce::SpinLock::ScopedLockType lock(sampleSwapLock);
    return loadedSampleName;
}

bool KineticFluxAudioProcessor::loadGranularSampleFromFile(const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr)
        return false;

    const double sr = (reader->sampleRate > 0.0) ? reader->sampleRate : currentSampleRate;

    constexpr double maxSeconds = 30.0;
    const auto maxLen = static_cast<juce::int64>(std::llround(sr * maxSeconds));
    const auto len = std::max<juce::int64>(1, std::min(reader->lengthInSamples, maxLen));

    const int numSamples = static_cast<int>(len);
    const int numCh = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));

    juce::AudioBuffer<float> buf;
    buf.setSize(numCh, numSamples);
    buf.clear();

    reader->read(&buf, 0, numSamples, 0, true, true);

    {
        const juce::SpinLock::ScopedLockType lock(sampleSwapLock);
        pendingGranularSource = std::move(buf);
        pendingGranularSourceSampleRate = sr;
        pendingGranularSourceReady = true;
        loadedSampleName = file.getFileName();
    }

    return true;
}

int KineticFluxAudioProcessor::getSequencerUiStep() const noexcept
{
    return uiSequencerStep.load(std::memory_order_relaxed);
}

int KineticFluxAudioProcessor::getSequencerUiPattern() const noexcept
{
    return uiSequencerPattern.load(std::memory_order_relaxed);
}

KineticFluxSequencer::Step KineticFluxAudioProcessor::getSequencerStep(int pattern, int lane, int step) const
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);
    const int stepIndex = juce::jlimit(0, KineticFluxSequencer::maxSteps - 1, step);
    return KineticFluxSequencer::stepAt(sequencerStorage.patterns[static_cast<std::size_t>(patIndex)], laneIndex, stepIndex);
}

KineticFluxSequencer::Lane KineticFluxAudioProcessor::getSequencerLane(int pattern, int lane) const
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);
    return sequencerStorage.patterns[static_cast<std::size_t>(patIndex)].lanes[static_cast<std::size_t>(laneIndex)];
}

int KineticFluxAudioProcessor::getSequencerPatternLength(int pattern) const
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    return juce::jlimit(1, KineticFluxSequencer::maxSteps, sequencerStorage.patterns[static_cast<std::size_t>(patIndex)].length);
}

bool KineticFluxAudioProcessor::getSequencerChainEnabled() const
{
    return sequencerStorage.chain.enabled;
}

int KineticFluxAudioProcessor::getSequencerChainLength() const
{
    return juce::jlimit(1, KineticFluxSequencer::maxPatterns, sequencerStorage.chain.length);
}

int KineticFluxAudioProcessor::getSequencerChainOrder(int slot) const
{
    const int idx = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, slot);
    return juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, sequencerStorage.chain.order[static_cast<std::size_t>(idx)]);
}

namespace
{
juce::ValueTree getOrCreateSequencerPatternTree(juce::ValueTree sequencerTree, int patternIndex)
{
    for (int i = 0; i < sequencerTree.getNumChildren(); ++i)
    {
        const auto child = sequencerTree.getChild(i);
        if (child.hasType("PATTERN") && static_cast<int>(child.getProperty("index", -1)) == patternIndex)
            return child;
    }

    juce::ValueTree pat("PATTERN");
    pat.setProperty("index", patternIndex, nullptr);
    sequencerTree.addChild(pat, -1, nullptr);
    return pat;
}

} // namespace

void KineticFluxAudioProcessor::setSequencerStep(int pattern,
                                                int lane,
                                                int step,
                                                const KineticFluxSequencer::Step& value)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);
    const int stepIndex = juce::jlimit(0, KineticFluxSequencer::maxSteps - 1, step);

    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);
    s = value;
    s.velocity = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(s.velocity)));
    s.probability = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(s.probability)));
    s.micro = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(s.micro)));
    s.ratchet = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(s.ratchet)));

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::setStep;
    cmd.pattern = static_cast<juce::uint8>(patIndex);
    cmd.lane = static_cast<juce::uint8>(laneIndex);
    cmd.step = static_cast<juce::uint8>(stepIndex);
    cmd.a = static_cast<juce::uint8>(s.enabled ? 1 : 0);
    cmd.b = s.velocity;
    cmd.c = s.probability;
    cmd.d = s.micro;
    cmd.direction = s.ratchet;
    cmd.amount = static_cast<juce::uint8>(s.condition);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::setSequencerLane(int pattern, int lane, const KineticFluxSequencer::Lane& value)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);

    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    auto laneValue = value;
    laneValue.length = juce::jlimit(1, KineticFluxSequencer::maxSteps, laneValue.length);
    laneValue.swing = static_cast<juce::uint8>(juce::jlimit(0, 100, static_cast<int>(laneValue.swing)));
    pat.lanes[static_cast<std::size_t>(laneIndex)] = laneValue;

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::setLane;
    cmd.pattern = static_cast<juce::uint8>(patIndex);
    cmd.lane = static_cast<juce::uint8>(laneIndex);
    cmd.a = static_cast<juce::uint8>(laneValue.length);
    cmd.b = static_cast<juce::uint8>(laneValue.mute ? 1 : 0);
    cmd.c = static_cast<juce::uint8>(laneValue.solo ? 1 : 0);
    cmd.direction = laneValue.swing;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::setSequencerPatternLength(int pattern, int length)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    pat.length = juce::jlimit(1, KineticFluxSequencer::maxSteps, length);

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::setPatternLength;
    cmd.pattern = static_cast<juce::uint8>(patIndex);
    cmd.a = static_cast<juce::uint8>(pat.length);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::clearSequencerPattern(int pattern)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    for (auto& s : pat.steps)
    {
        s.enabled = false;
        s.velocity = 100;
        s.probability = 127;
        s.micro = 0;
        s.ratchet = 1;
        s.condition = KineticFluxSequencer::StepCondition::always;
    }

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::clearPattern;
    cmd.pattern = static_cast<juce::uint8>(patIndex);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::randomizeSequencerPattern(int pattern, int seed)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];

    juce::Random r(seed);
    for (int laneIndex = 0; laneIndex < KineticFluxSequencer::maxLanes; ++laneIndex)
    {
        for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
        {
            auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);
            s.enabled = r.nextFloat() < 0.25f;
            s.velocity = static_cast<juce::uint8>(juce::jlimit(1, 127, 60 + r.nextInt(68)));
            s.probability = 127;
            s.micro = 0;
            s.ratchet = 1;
            s.condition = KineticFluxSequencer::StepCondition::always;
        }
    }

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::randomizePattern;
    cmd.pattern = static_cast<juce::uint8>(patIndex);
    cmd.seed = static_cast<juce::uint32>(seed);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::rotateSequencerPattern(int pattern, int direction, int amount)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];

    const int amt = juce::jlimit(0, KineticFluxSequencer::maxSteps - 1, amount);
    if (amt <= 0)
        return;

    const bool right = direction != 0;

    for (int laneIndex = 0; laneIndex < KineticFluxSequencer::maxLanes; ++laneIndex)
    {
        std::array<KineticFluxSequencer::Step, KineticFluxSequencer::maxSteps> tmp {};
        for (int s = 0; s < KineticFluxSequencer::maxSteps; ++s)
            tmp[static_cast<std::size_t>(s)] = KineticFluxSequencer::stepAt(pat, laneIndex, s);

        for (int s = 0; s < KineticFluxSequencer::maxSteps; ++s)
        {
            const int src = right ? ((s - amt + KineticFluxSequencer::maxSteps) % KineticFluxSequencer::maxSteps)
                                  : ((s + amt) % KineticFluxSequencer::maxSteps);
            KineticFluxSequencer::stepAt(pat, laneIndex, s) = tmp[static_cast<std::size_t>(src)];
        }
    }

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::rotatePattern;
    cmd.pattern = static_cast<juce::uint8>(patIndex);
    cmd.direction = static_cast<juce::uint8>(right ? 1 : 0);
    cmd.amount = static_cast<juce::uint8>(amt);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::copySequencerPattern(int pattern)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    sequencerClipboardPattern = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    sequencerClipboard = patIndex;
    sequencerClipboardValid = true;
}

void KineticFluxAudioProcessor::pasteSequencerPattern(int pattern)
{
    if (!sequencerClipboardValid)
        return;

    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    sequencerStorage.patterns[static_cast<std::size_t>(patIndex)] = sequencerClipboardPattern;

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(sequencerStorage.patterns[static_cast<std::size_t>(patIndex)]), nullptr);

    auto enqueue = [&](const SequencerCommand& cmd)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return;
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    };

    const auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];

    SequencerCommand lenCmd;
    lenCmd.type = SequencerCommandType::setPatternLength;
    lenCmd.pattern = static_cast<juce::uint8>(patIndex);
    lenCmd.a = static_cast<juce::uint8>(juce::jlimit(1, KineticFluxSequencer::maxSteps, pat.length));
    enqueue(lenCmd);

    for (int laneIndex = 0; laneIndex < KineticFluxSequencer::maxLanes; ++laneIndex)
    {
        const auto lane = pat.lanes[static_cast<std::size_t>(laneIndex)];

        SequencerCommand laneCmd;
        laneCmd.type = SequencerCommandType::setLane;
        laneCmd.pattern = static_cast<juce::uint8>(patIndex);
        laneCmd.lane = static_cast<juce::uint8>(laneIndex);
        laneCmd.a = static_cast<juce::uint8>(juce::jlimit(1, KineticFluxSequencer::maxSteps, lane.length));
        laneCmd.b = static_cast<juce::uint8>(lane.mute ? 1 : 0);
        laneCmd.c = static_cast<juce::uint8>(lane.solo ? 1 : 0);
        laneCmd.direction = static_cast<juce::uint8>(juce::jlimit(0, 100, static_cast<int>(lane.swing)));
        enqueue(laneCmd);
    }

    for (int laneIndex = 0; laneIndex < KineticFluxSequencer::maxLanes; ++laneIndex)
    {
        for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
        {
            const auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);

            SequencerCommand stepCmd;
            stepCmd.type = SequencerCommandType::setStep;
            stepCmd.pattern = static_cast<juce::uint8>(patIndex);
            stepCmd.lane = static_cast<juce::uint8>(laneIndex);
            stepCmd.step = static_cast<juce::uint8>(stepIndex);
            stepCmd.a = static_cast<juce::uint8>(s.enabled ? 1 : 0);
            stepCmd.b = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(s.velocity)));
            stepCmd.c = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(s.probability)));
            stepCmd.d = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(s.micro)));
            stepCmd.direction = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(s.ratchet)));
            stepCmd.amount = static_cast<juce::uint8>(juce::jlimit(0, 2, static_cast<int>(s.condition)));
            enqueue(stepCmd);
        }
    }
}

void KineticFluxAudioProcessor::clearSequencerLane(int pattern, int lane)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);

    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
    {
        auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);
        s.enabled = false;
        s.velocity = 100;
        s.probability = 127;
        s.micro = 0;
        s.ratchet = 1;
        s.condition = KineticFluxSequencer::StepCondition::always;
    }

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    auto enqueue = [&](const SequencerCommand& cmd)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return;
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    };

    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
    {
        const auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);

        SequencerCommand stepCmd;
        stepCmd.type = SequencerCommandType::setStep;
        stepCmd.pattern = static_cast<juce::uint8>(patIndex);
        stepCmd.lane = static_cast<juce::uint8>(laneIndex);
        stepCmd.step = static_cast<juce::uint8>(stepIndex);
        stepCmd.a = static_cast<juce::uint8>(s.enabled ? 1 : 0);
        stepCmd.b = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(s.velocity)));
        stepCmd.c = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(s.probability)));
        stepCmd.d = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(s.micro)));
        stepCmd.direction = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(s.ratchet)));
        stepCmd.amount = static_cast<juce::uint8>(juce::jlimit(0, 2, static_cast<int>(s.condition)));
        enqueue(stepCmd);
    }
}

void KineticFluxAudioProcessor::fillSequencerLane(int pattern, int lane)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);

    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
        KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex).enabled = true;

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    auto enqueue = [&](const SequencerCommand& cmd)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return;
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    };

    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
    {
        const auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);

        SequencerCommand stepCmd;
        stepCmd.type = SequencerCommandType::setStep;
        stepCmd.pattern = static_cast<juce::uint8>(patIndex);
        stepCmd.lane = static_cast<juce::uint8>(laneIndex);
        stepCmd.step = static_cast<juce::uint8>(stepIndex);
        stepCmd.a = static_cast<juce::uint8>(s.enabled ? 1 : 0);
        stepCmd.b = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(s.velocity)));
        stepCmd.c = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(s.probability)));
        stepCmd.d = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(s.micro)));
        stepCmd.direction = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(s.ratchet)));
        stepCmd.amount = static_cast<juce::uint8>(juce::jlimit(0, 2, static_cast<int>(s.condition)));
        enqueue(stepCmd);
    }
}

void KineticFluxAudioProcessor::randomizeSequencerLane(int pattern, int lane, int seed, int densityPercent)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);

    const float density = juce::jlimit(0.0f, 1.0f, static_cast<float>(juce::jlimit(0, 100, densityPercent)) / 100.0f);

    const auto laneSeed = static_cast<int>(static_cast<juce::uint32>(seed)
                                          ^ (0x9E3779B9u * static_cast<juce::uint32>(laneIndex + 1))
                                          ^ (0x85EBCA6Bu * static_cast<juce::uint32>(patIndex + 1)));

    juce::Random r(laneSeed);

    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
    {
        auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);
        s.enabled = r.nextFloat() < density;
        s.velocity = static_cast<juce::uint8>(juce::jlimit(1, 127, 60 + r.nextInt(68)));
        s.probability = 127;
        s.micro = 0;
        s.ratchet = 1;
        s.condition = KineticFluxSequencer::StepCondition::always;
    }

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    auto enqueue = [&](const SequencerCommand& cmd)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return;
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    };

    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
    {
        const auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);

        SequencerCommand stepCmd;
        stepCmd.type = SequencerCommandType::setStep;
        stepCmd.pattern = static_cast<juce::uint8>(patIndex);
        stepCmd.lane = static_cast<juce::uint8>(laneIndex);
        stepCmd.step = static_cast<juce::uint8>(stepIndex);
        stepCmd.a = static_cast<juce::uint8>(s.enabled ? 1 : 0);
        stepCmd.b = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(s.velocity)));
        stepCmd.c = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(s.probability)));
        stepCmd.d = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(s.micro)));
        stepCmd.direction = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(s.ratchet)));
        stepCmd.amount = static_cast<juce::uint8>(juce::jlimit(0, 2, static_cast<int>(s.condition)));
        enqueue(stepCmd);
    }
}

void KineticFluxAudioProcessor::rotateSequencerLane(int pattern, int lane, int direction, int amount)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);

    const int amt = juce::jlimit(0, KineticFluxSequencer::maxSteps - 1, amount);
    if (amt <= 0)
        return;

    const bool right = direction != 0;

    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    std::array<KineticFluxSequencer::Step, KineticFluxSequencer::maxSteps> tmp {};
    for (int s = 0; s < KineticFluxSequencer::maxSteps; ++s)
        tmp[static_cast<std::size_t>(s)] = KineticFluxSequencer::stepAt(pat, laneIndex, s);

    for (int s = 0; s < KineticFluxSequencer::maxSteps; ++s)
    {
        const int src = right ? ((s - amt + KineticFluxSequencer::maxSteps) % KineticFluxSequencer::maxSteps)
                              : ((s + amt) % KineticFluxSequencer::maxSteps);
        KineticFluxSequencer::stepAt(pat, laneIndex, s) = tmp[static_cast<std::size_t>(src)];
    }

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    auto enqueue = [&](const SequencerCommand& cmd)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return;
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    };

    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
    {
        const auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);

        SequencerCommand stepCmd;
        stepCmd.type = SequencerCommandType::setStep;
        stepCmd.pattern = static_cast<juce::uint8>(patIndex);
        stepCmd.lane = static_cast<juce::uint8>(laneIndex);
        stepCmd.step = static_cast<juce::uint8>(stepIndex);
        stepCmd.a = static_cast<juce::uint8>(s.enabled ? 1 : 0);
        stepCmd.b = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(s.velocity)));
        stepCmd.c = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(s.probability)));
        stepCmd.d = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(s.micro)));
        stepCmd.direction = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(s.ratchet)));
        stepCmd.amount = static_cast<juce::uint8>(juce::jlimit(0, 2, static_cast<int>(s.condition)));
        enqueue(stepCmd);
    }
}

void KineticFluxAudioProcessor::copySequencerLane(int pattern, int lane)
{
    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);

    const auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    sequencerClipboardLane = pat.lanes[static_cast<std::size_t>(laneIndex)];
    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
        sequencerClipboardLaneSteps[static_cast<std::size_t>(stepIndex)] = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);

    sequencerLaneClipboard = laneIndex;
    sequencerClipboardLaneValid = true;
}

void KineticFluxAudioProcessor::pasteSequencerLane(int pattern, int lane)
{
    if (!sequencerClipboardLaneValid)
        return;

    const int patIndex = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, pattern);
    const int laneIndex = juce::jlimit(0, KineticFluxSequencer::maxLanes - 1, lane);

    auto& pat = sequencerStorage.patterns[static_cast<std::size_t>(patIndex)];
    pat.lanes[static_cast<std::size_t>(laneIndex)] = sequencerClipboardLane;
    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
        KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex) = sequencerClipboardLaneSteps[static_cast<std::size_t>(stepIndex)];

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    auto patTree = getOrCreateSequencerPatternTree(sequencerStateTree, patIndex);
    patTree.setProperty("data", KineticFluxSequencer::encodePattern(pat), nullptr);

    auto enqueue = [&](const SequencerCommand& cmd)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return;
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    };

    const auto laneData = pat.lanes[static_cast<std::size_t>(laneIndex)];

    SequencerCommand laneCmd;
    laneCmd.type = SequencerCommandType::setLane;
    laneCmd.pattern = static_cast<juce::uint8>(patIndex);
    laneCmd.lane = static_cast<juce::uint8>(laneIndex);
    laneCmd.a = static_cast<juce::uint8>(juce::jlimit(1, KineticFluxSequencer::maxSteps, laneData.length));
    laneCmd.b = static_cast<juce::uint8>(laneData.mute ? 1 : 0);
    laneCmd.c = static_cast<juce::uint8>(laneData.solo ? 1 : 0);
    laneCmd.direction = static_cast<juce::uint8>(juce::jlimit(0, 100, static_cast<int>(laneData.swing)));
    enqueue(laneCmd);

    for (int stepIndex = 0; stepIndex < KineticFluxSequencer::maxSteps; ++stepIndex)
    {
        const auto& s = KineticFluxSequencer::stepAt(pat, laneIndex, stepIndex);

        SequencerCommand stepCmd;
        stepCmd.type = SequencerCommandType::setStep;
        stepCmd.pattern = static_cast<juce::uint8>(patIndex);
        stepCmd.lane = static_cast<juce::uint8>(laneIndex);
        stepCmd.step = static_cast<juce::uint8>(stepIndex);
        stepCmd.a = static_cast<juce::uint8>(s.enabled ? 1 : 0);
        stepCmd.b = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(s.velocity)));
        stepCmd.c = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(s.probability)));
        stepCmd.d = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(s.micro)));
        stepCmd.direction = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(s.ratchet)));
        stepCmd.amount = static_cast<juce::uint8>(juce::jlimit(0, 2, static_cast<int>(s.condition)));
        enqueue(stepCmd);
    }
}

void KineticFluxAudioProcessor::setSequencerChainEnabled(bool enabled)
{
    sequencerStorage.chain.enabled = enabled;

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    sequencerStateTree.setProperty("chainEnabled", enabled, nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::setChain;
    cmd.a = 0;
    cmd.b = static_cast<juce::uint8>(enabled ? 1 : 0);
    cmd.c = static_cast<juce::uint8>(getSequencerChainLength());

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::setSequencerChainLength(int length)
{
    sequencerStorage.chain.length = juce::jlimit(1, KineticFluxSequencer::maxPatterns, length);

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    sequencerStateTree.setProperty("chainLength", sequencerStorage.chain.length, nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::setChain;
    cmd.a = 0;
    cmd.b = static_cast<juce::uint8>(getSequencerChainEnabled() ? 1 : 0);
    cmd.c = static_cast<juce::uint8>(sequencerStorage.chain.length);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

void KineticFluxAudioProcessor::setSequencerChainOrder(int slot, int patternIndex)
{
    const int idx = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, slot);
    const int pat = juce::jlimit(0, KineticFluxSequencer::maxPatterns - 1, patternIndex);
    sequencerStorage.chain.order[static_cast<std::size_t>(idx)] = pat;

    if (!sequencerStateTree.isValid())
    {
        sequencerStateTree = KineticFluxSequencer::toValueTree(sequencerStorage);
        apvts.state.addChild(sequencerStateTree, -1, nullptr);
    }

    sequencerStateTree.setProperty("chainOrder", KineticFluxSequencer::toValueTree(sequencerStorage).getProperty("chainOrder"), nullptr);

    SequencerCommand cmd;
    cmd.type = SequencerCommandType::setChain;
    cmd.a = 1;
    cmd.lane = static_cast<juce::uint8>(idx);
    cmd.step = static_cast<juce::uint8>(pat);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    sequencerCommandFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        sequencerCommandQueue[static_cast<std::size_t>(start1)] = cmd;
        sequencerCommandFifo.finishedWrite(1);
    }
}

bool KineticFluxAudioProcessor::popSequencerCaptureEvent(SequencerCaptureEvent& event)
{
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    captureEventFifo.prepareToRead(1, start1, size1, start2, size2);
    if (size1 <= 0)
        return false;

    event = captureEventQueue[static_cast<std::size_t>(start1)];
    captureEventFifo.finishedRead(1);
    return true;
}

void KineticFluxAudioProcessor::advancePhysicsOneStep()
{
    const float tempoScale = apvts.getRawParameterValue("tempoScale")->load();
    const float impactThreshold = apvts.getRawParameterValue("impactThreshold")->load();
    const float impactRef = std::max(0.001f, apvts.getRawParameterValue("impactRef")->load());
    const float impactCooldownMs = apvts.getRawParameterValue("impactCooldownMs")->load();
    const float speedRef = apvts.getRawParameterValue("speedRef")->load();
    const float angularVelRef = apvts.getRawParameterValue("angularVelRef")->load();
    const float proximityMax = apvts.getRawParameterValue("proximityMax")->load();
    const int driverMode = static_cast<int>(apvts.getRawParameterValue("driverMode")->load());
    const int selectedBall = static_cast<int>(apvts.getRawParameterValue("selectedBall")->load());

    const float dt = static_cast<float>((1.0 / physicsHz) * std::max(0.0f, tempoScale));
    physics.step(dt, impactThreshold * impactRef, std::max(0.0f, impactCooldownMs) / 1000.0f);

    int mostActiveIndex = -1;
    const auto balls = physics.getBallStates(speedRef, &mostActiveIndex);

    int driverIndex = mostActiveIndex;
    if (driverMode == 1
        && selectedBall >= 0
        && selectedBall < static_cast<int>(PhysicsEngine::maxBalls)
        && balls[static_cast<std::size_t>(selectedBall)].enabled)
    {
        driverIndex = selectedBall;
    }

    flowNext = physics.getFlowForBallIndex(driverIndex, speedRef, angularVelRef, proximityMax);

    pendingImpactCount = std::min(physics.getImpactEventCount(), pendingImpacts.size());
    for (std::size_t i = 0; i < pendingImpactCount; ++i)
        pendingImpacts[i] = physics.getImpactEvents()[i];
}

float KineticFluxAudioProcessor::triggerPendingImpacts()
{
    if (pendingImpactCount == 0)
        return 0.0f;

    const float impactRef = std::max(0.001f, apvts.getRawParameterValue("impactRef")->load());
    float maxNorm = 0.0f;
    for (std::size_t i = 0; i < pendingImpactCount; ++i)
        maxNorm = std::max(maxNorm, clamp01(pendingImpacts[i].impulse / impactRef));

    if (maxNorm <= 0.0f)
        return 0.0f;

    uiLastImpact.store(maxNorm, std::memory_order_relaxed);

    pendingImpactCount = 0;
    return maxNorm;
}

float KineticFluxAudioProcessor::dbToGain(float db) const
{
    return juce::Decibels::decibelsToGain(db, -100.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout KineticFluxAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "ballCount", "Ball Count", 1, static_cast<int>(PhysicsEngine::maxBalls), 4));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "grainLevelDb",
        "Grain Level (dB)",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.01f),
        -12.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "grainLengthMs",
        "Grain Length (ms)",
        juce::NormalisableRange<float>(5.0f, 500.0f, 1.0f),
        120.0f));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "grainsPerImpact", "Grains Per Impact", 1, 8, 2));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "grainPitchSemis",
        "Grain Pitch (st)",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.01f),
        0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "grainPitchJitterSemis",
        "Grain Pitch Jitter (st)",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.01f),
        7.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "grainPitchFromZSemis",
        "Pitch From Z (st)",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.01f),
        12.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "grainPosJitter",
        "Grain Pos Jitter",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.15f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "fxFilterEnabled", "Filter Enabled", true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "fxFilterType",
        "Filter Type",
        juce::StringArray { "Low-pass", "High-pass" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxFilterCutoffHz",
        "Filter Cutoff (Hz)",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.5f),
        5000.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxFilterResonance",
        "Filter Resonance",
        juce::NormalisableRange<float>(0.1f, 2.0f, 0.001f),
        static_cast<float>(1.0 / std::sqrt(2.0))));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxFilterCutoffMinHz",
        "Filter Cutoff Min (Hz)",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.5f),
        200.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxFilterCutoffMaxHz",
        "Filter Cutoff Max (Hz)",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.5f),
        12000.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxFilterSpeedToCutoff",
        "Speed -> Cutoff",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        1.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "fxDistEnabled", "Distortion Enabled", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxDistDriveDb",
        "Distortion Drive (dB)",
        juce::NormalisableRange<float>(0.0f, 36.0f, 0.01f),
        6.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxDistDriveFromPosDb",
        "Position -> Drive (dB)",
        juce::NormalisableRange<float>(0.0f, 36.0f, 0.01f),
        12.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "fxDistModSource",
        "Distortion Mod Source",
        juce::StringArray { "Radius", "Pos X", "Pos Y", "Pos Z", "Speed", "Proximity" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxDistMix",
        "Distortion Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.25f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "fxDelayEnabled", "Delay Enabled", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxDelayTimeMs",
        "Delay Time (ms)",
        juce::NormalisableRange<float>(1.0f, 1000.0f, 0.1f, 0.5f),
        250.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxDelayTimeFromPosMs",
        "Position -> Delay Time (ms)",
        juce::NormalisableRange<float>(0.0f, 1000.0f, 0.1f, 0.5f),
        250.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "fxDelayModSource",
        "Delay Mod Source",
        juce::StringArray { "Radius", "Pos X", "Pos Y", "Pos Z", "Speed", "Proximity" },
        2));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxDelayFeedback",
        "Delay Feedback",
        juce::NormalisableRange<float>(0.0f, 0.95f, 0.001f),
        0.35f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxDelayMix",
        "Delay Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.25f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "fxReverbEnabled", "Reverb Enabled", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxReverbMix",
        "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.25f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxReverbMixFromPos",
        "Position -> Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.35f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "fxReverbModSource",
        "Reverb Mod Source",
        juce::StringArray { "Radius", "Pos X", "Pos Y", "Pos Z", "Speed", "Proximity" },
        3));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxReverbRoomSize",
        "Reverb Room Size",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxReverbDamping",
        "Reverb Damping",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "fxReverbWidth",
        "Reverb Width",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        1.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "quantizeEnabled", "Quantize Enabled", true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "quantizeMode",
        "Quantize Mode",
        juce::StringArray { "Forward", "Nearest" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "quantizeGrid",
        "Quantize Grid",
        juce::StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" },
        3));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "quantizeBpm", "Quantize BPM", juce::NormalisableRange<float>(20.0f, 300.0f, 0.1f), 120.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "quantizeSwing",
        "Quantize Swing (%)",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        0.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "seqMode",
        "Sequencer Mode",
        juce::StringArray { "Impact", "Sequencer", "Impact+Sequencer", "Capture" },
        0));

#if JucePlugin_Build_Standalone
    constexpr int defaultSeqClock = 0;
#else
    constexpr int defaultSeqClock = 1;
#endif
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "seqClock",
        "Sequencer Clock",
        juce::StringArray { "Internal", "Host", "MIDI Clock" },
        defaultSeqClock));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "seqPlay", "Sequencer Play", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "seqReset", "Sequencer Reset", false));

    juce::StringArray patternChoices;
    for (int i = 0; i < KineticFluxSequencer::maxPatterns; ++i)
        patternChoices.add("Pattern " + juce::String(i + 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "seqPattern",
        "Sequencer Pattern",
        patternChoices,
        0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "seqFill", "Sequencer Fill", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "seqRecord", "Sequencer Record", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "seqClearOnRecord", "Clear On Record", true));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "seqSeed", "Sequencer Seed", 0, 999999, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "driverMode",
        "Driver Mode",
        juce::StringArray { "Most Active", "Selected" },
        0));

    juce::StringArray selectedBallChoices;
    for (int i = 0; i < static_cast<int>(PhysicsEngine::maxBalls); ++i)
        selectedBallChoices.add("Ball " + juce::String(i + 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "selectedBall",
        "Selected Ball",
        selectedBallChoices,
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "motionMode",
        "Motion Mode",
        juce::StringArray { "Damped", "Constant Speed" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "cruiseSpeed", "Cruise Speed (m/s)", juce::NormalisableRange<float>(0.1f, 20.0f, 0.001f), 2.5f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "containerShape",
        "Container Shape",
        juce::StringArray { "Box", "Sphere", "Tetrahedron", "Octahedron" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "gravityX", "Gravity X", juce::NormalisableRange<float>(-20.0f, 20.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "gravityY", "Gravity Y", juce::NormalisableRange<float>(-20.0f, 20.0f, 0.01f), -8.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "gravityZ", "Gravity Z", juce::NormalisableRange<float>(-20.0f, 20.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "restitution", "Restitution", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.9f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "friction", "Friction", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.2f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "linearDamping", "Linear Damping", juce::NormalisableRange<float>(0.0f, 10.0f, 0.001f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "angularDamping", "Angular Damping", juce::NormalisableRange<float>(0.0f, 10.0f, 0.001f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "tempoScale", "Tempo Scale", juce::NormalisableRange<float>(0.25f, 4.0f, 0.001f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "speedRef", "Speed Ref", juce::NormalisableRange<float>(0.1f, 50.0f, 0.001f), 6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "angularVelRef", "Angular Vel Ref", juce::NormalisableRange<float>(0.1f, 50.0f, 0.001f), 10.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "proximityMax", "Proximity Max (m)", juce::NormalisableRange<float>(0.05f, 5.0f, 0.001f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "impactThreshold", "Impact Threshold", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.1f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "impactRef", "Impact Ref", juce::NormalisableRange<float>(0.1f, 100.0f, 0.001f), 10.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "impactCooldownMs", "Impact Cooldown (ms)", juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f), 25.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "baseFreq", "Base Freq", juce::NormalisableRange<float>(20.0f, 2000.0f, 0.01f, 0.5f), 110.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "cutoffMin", "Cutoff Min", juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.5f), 200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "cutoffMax", "Cutoff Max", juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.5f), 5000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "resonance", "Resonance", juce::NormalisableRange<float>(0.1f, 1.0f, 0.001f), 0.7f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "envAttack", "Impact Attack", juce::NormalisableRange<float>(0.001f, 0.1f, 0.0001f, 0.5f), 0.005f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "envDecay", "Impact Decay", juce::NormalisableRange<float>(0.005f, 2.0f, 0.0001f, 0.5f), 0.2f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "droneLevelDb", "Drone Level", juce::NormalisableRange<float>(-60.0f, 0.0f, 0.01f), -24.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "impactLevelDb", "Impact Level", juce::NormalisableRange<float>(-60.0f, 0.0f, 0.01f), -12.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "outputGainDb", "Output Gain", juce::NormalisableRange<float>(-60.0f, 0.0f, 0.01f), -6.0f));

    for (int i = 0; i < KineticFluxMod::numRoutes; ++i)
    {
        int defaultSource = KineticFluxMod::sourceNone;
        int defaultTarget = KineticFluxMod::targetNone;
        float defaultAmount = 0.0f;
        float defaultLagMs = 0.0f;

        if (i == 0)
        {
            defaultSource = KineticFluxMod::sourceSpeed;
            defaultTarget = KineticFluxMod::targetCutoff;
            defaultAmount = 1.0f;
        }
        else if (i == 1)
        {
            defaultSource = KineticFluxMod::sourcePosX;
            defaultTarget = KineticFluxMod::targetPan;
            defaultAmount = 1.0f;
        }
        else if (i == 2)
        {
            defaultSource = KineticFluxMod::sourceImpactEnv;
            defaultTarget = KineticFluxMod::targetCutoff;
            defaultAmount = 0.5f;
            defaultLagMs = 10.0f;
        }
        else if (i == 3)
        {
            defaultSource = KineticFluxMod::sourcePosY;
            defaultTarget = KineticFluxMod::targetResonance;
            defaultAmount = 0.25f;
            defaultLagMs = 30.0f;
        }

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            KineticFluxMod::routeSourceParamId(i),
            "Route " + juce::String(i + 1) + " Source",
            KineticFluxMod::sourceNames(),
            defaultSource));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            KineticFluxMod::routeTargetParamId(i),
            "Route " + juce::String(i + 1) + " Target",
            KineticFluxMod::targetNames(),
            defaultTarget));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            KineticFluxMod::routeAmountParamId(i),
            "Route " + juce::String(i + 1) + " Amount",
            juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f),
            defaultAmount));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            KineticFluxMod::routeLagParamId(i),
            "Route " + juce::String(i + 1) + " Lag (ms)",
            juce::NormalisableRange<float>(0.0f, 500.0f, 0.1f, 0.5f),
            defaultLagMs));
    }

    return { params.begin(), params.end() };
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KineticFluxAudioProcessor();
}
