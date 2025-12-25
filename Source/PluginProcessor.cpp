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
constexpr float resonanceMin = 0.1f;
constexpr float resonanceMax = 1.0f;

float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

float clamp01(float v)
{
    return std::max(0.0f, std::min(1.0f, v));
}

float hzFromNorm(float minHz, float maxHz, float norm)
{
    return lerp(minHz, maxHz, clamp01(norm));
}

float equalPowerLeft(float pan)
{
    // pan: -1..+1
    const float x = (pan + 1.0f) * 0.5f;
    return std::sqrt(1.0f - x);
}

float equalPowerRight(float pan)
{
    const float x = (pan + 1.0f) * 0.5f;
    return std::sqrt(x);
}

float clampf(float v, float lo, float hi)
{
    return std::max(lo, std::min(hi, v));
}

float resonanceToNorm(float resonance)
{
    return clampf((resonance - resonanceMin) / (resonanceMax - resonanceMin), 0.0f, 1.0f);
}

float resonanceFromNorm(float norm)
{
    return resonanceMin + clamp01(norm) * (resonanceMax - resonanceMin);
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

class KineticFluxAudioProcessor::VirtualMidiOutputThread final : public juce::Thread
{
public:
    explicit VirtualMidiOutputThread(juce::MidiOutput& out)
        : juce::Thread("KineticFlux Virtual MIDI")
        , midiOut(out)
    {
    }

    bool enqueueShortMessage(const juce::MidiMessage& msg, double timeMs)
    {
        const int sz = msg.getRawDataSize();
        if (sz <= 0 || sz > 3)
            return false;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return false;

        auto& item = queue[static_cast<std::size_t>(start1)];
        item.timeMs = timeMs;
        item.size = static_cast<juce::uint8>(sz);

        const auto* data = msg.getRawData();
        for (int i = 0; i < sz; ++i)
            item.data[static_cast<std::size_t>(i)] = static_cast<juce::uint8>(data[i]);

        fifo.finishedWrite(1);
        event.signal();
        return true;
    }

    void run() override
    {
        auto cmp = [](const Item& a, const Item& b)
        {
            return a.timeMs > b.timeMs; // min-heap by timeMs
        };

        std::vector<Item> heap;
        heap.reserve(queueSize);

        auto drainFifo = [&]
        {
            for (;;)
            {
                int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
                fifo.prepareToRead(queueSize, start1, size1, start2, size2);

                const int total = size1 + size2;
                if (total <= 0)
                    break;

                for (int i = 0; i < size1; ++i)
                {
                    heap.push_back(queue[static_cast<std::size_t>(start1 + i)]);
                    std::push_heap(heap.begin(), heap.end(), cmp);
                }

                for (int i = 0; i < size2; ++i)
                {
                    heap.push_back(queue[static_cast<std::size_t>(start2 + i)]);
                    std::push_heap(heap.begin(), heap.end(), cmp);
                }

                fifo.finishedRead(total);
            }
        };

        while (!threadShouldExit())
        {
            drainFifo();

            if (heap.empty())
            {
                event.wait(10);
                continue;
            }

            const double nextTime = heap.front().timeMs;
            const double now = juce::Time::getMillisecondCounterHiRes();
            const double waitMs = nextTime - now;

            if (waitMs > 2.0)
            {
                event.wait(static_cast<int>(waitMs - 1.0));
                continue;
            }

            while (!threadShouldExit() && juce::Time::getMillisecondCounterHiRes() < nextTime)
            {
                if (event.wait(0))
                    break;
                juce::Thread::yield();
            }

            if (threadShouldExit())
                break;

            if (juce::Time::getMillisecondCounterHiRes() < nextTime)
                continue;

            std::pop_heap(heap.begin(), heap.end(), cmp);
            const auto item = heap.back();
            heap.pop_back();

            const juce::MidiMessage m(item.data.data(), static_cast<int>(item.size));
            midiOut.sendMessageNow(m);
        }
    }

private:
    struct Item
    {
        double timeMs = 0.0;
        std::array<juce::uint8, 3> data {};
        juce::uint8 size = 0;
    };

    static constexpr int queueSize = 2048;

    juce::MidiOutput& midiOut;
    juce::AbstractFifo fifo { queueSize };
    std::array<Item, queueSize> queue {};
    juce::WaitableEvent event;
};
#endif

KineticFluxAudioProcessor::KineticFluxAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
#if JucePlugin_Build_Standalone
    oscOutputThread = std::make_unique<OscOutputThread>(*this);
    oscOutputThread->startThread();

    virtualMidiOut = juce::MidiOutput::createNewDevice("KINETIC FLUX");
    if (virtualMidiOut != nullptr)
    {
        virtualMidiOutputThread = std::make_unique<VirtualMidiOutputThread>(*virtualMidiOut);
        virtualMidiOutputThread->startThread();
    }
#endif
}

KineticFluxAudioProcessor::~KineticFluxAudioProcessor()
{
#if JucePlugin_Build_Standalone
    if (oscOutputThread != nullptr)
    {
        oscOutputThread->stopThread(1000);
        oscOutputThread.reset();
    }

    if (virtualMidiOutputThread != nullptr)
    {
        virtualMidiOutputThread->stopThread(1000);
        virtualMidiOutputThread.reset();
    }

    virtualMidiOut.reset();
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

void KineticFluxAudioProcessor::prepareToPlay(double sampleRate, int)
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

    filter.reset();
    filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setResonance(apvts.getRawParameterValue("resonance")->load());
    filter.prepare(juce::dsp::ProcessSpec { currentSampleRate, 512, 2 });

    impactEnv.setSampleRate(currentSampleRate);
    impactEnv.reset();
    impactEnv.setParameters(juce::ADSR::Parameters { 0.005f, 0.2f, 0.0f, 0.05f });
    impactVelocity = 0.0f;

    oscPhase = 0.0f;

#if JucePlugin_Build_Standalone
    lastMidiCcValues.fill(-1);
    lastMidiCcBase = -1;
    lastMidiChannel = -1;
    lastMidiCcEnabled = false;

    scheduledMidiHeapSize = 0;
    processedSamplesFallback = 0;
#endif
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
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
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

    std::int64_t blockStartSample = processedSamplesFallback;
    double hostBpm = 0.0;

    if (auto* playHead = getPlayHead())
    {
        juce::AudioPlayHead::CurrentPositionInfo pos;
        if (playHead->getCurrentPosition(pos))
        {
            if (pos.timeInSamples >= 0)
                blockStartSample = pos.timeInSamples;
            if (pos.bpm > 0.0)
                hostBpm = pos.bpm;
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
#endif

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

#if JucePlugin_Build_Standalone
    constexpr float midiNoteLengthMs = 60.0f;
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

    const bool midiCcEnabled = apvts.getRawParameterValue("midiCcEnabled")->load() >= 0.5f;
    const int midiCcBase = juce::jlimit(0, 80, static_cast<int>(apvts.getRawParameterValue("midiCcBase")->load()));

    const float speedRefParam = apvts.getRawParameterValue("speedRef")->load();
    const float angularVelRefParam = apvts.getRawParameterValue("angularVelRef")->load();
    const float proximityMaxMetersParam = apvts.getRawParameterValue("proximityMax")->load();

    const bool quantizeEnabled = apvts.getRawParameterValue("quantizeEnabled")->load() >= 0.5f;
    const int quantizeGridIndex = static_cast<int>(apvts.getRawParameterValue("quantizeGrid")->load());
    const int quantizeModeIndex = static_cast<int>(apvts.getRawParameterValue("quantizeMode")->load());

    double quantizeBpm = static_cast<double>(apvts.getRawParameterValue("quantizeBpm")->load());
    if (hostBpm > 0.0)
        quantizeBpm = hostBpm;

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

    const double safeBpm = std::max(1.0, quantizeBpm);
    const double samplesPerBeat = (60.0 / safeBpm) * currentSampleRate;
    const double gridSamples = std::max(1.0, samplesPerBeat / static_cast<double>(stepsPerBeat));

    auto quantizeSampleTime = [&](std::int64_t sampleTime) -> std::int64_t
    {
        if (!quantizeEnabled)
            return sampleTime;

        const double x = static_cast<double>(sampleTime) / gridSamples;
        const double k = (quantizeModeIndex == 0) ? std::ceil(x - 1.0e-12) : std::floor(x + 0.5);

        const auto q = static_cast<std::int64_t>(std::llround(k * gridSamples));
        return std::max(sampleTime, q);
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
#endif

    int sampleIndex = 0;
    int safetySteps = 0;

    while (sampleIndex < numSamples)
    {
        if (samplesUntilNextPhysicsStep <= 0.0)
        {
#if JucePlugin_Build_Standalone
            const auto impactCountThisStep = pendingImpactCount;
            std::array<ImpactEvent, PhysicsEngine::maxImpactEvents> impactsThisStep {};
            for (std::size_t i = 0; i < impactCountThisStep; ++i)
                impactsThisStep[i] = pendingImpacts[i];
#endif

            const float impactNormThisStep = triggerPendingImpacts();
            juce::ignoreUnused(impactNormThisStep);

#if JucePlugin_Build_Standalone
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

                    const auto onTime = quantizeSampleTime(boundarySampleTime);
                    const auto offTime = onTime + static_cast<std::int64_t>(noteLengthSamples);

                    const auto on = juce::MidiMessage::noteOn(midiChannel, note, static_cast<juce::uint8>(vel));
                    const auto off = juce::MidiMessage::noteOff(midiChannel, note);

                    scheduleMidiAtSample(on, onTime);
                    scheduleMidiAtSample(off, offTime);
                }
            }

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

#if JucePlugin_Build_Standalone
    processedSamplesFallback = blockEndSample;
#endif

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

    impactVelocity = maxNorm;
    impactEnv.noteOn();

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

    for (int i = 0; i < static_cast<int>(PhysicsEngine::maxBalls); ++i)
    {
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            "midiNoteBall" + juce::String(i + 1),
            "MIDI Note Ball " + juce::String(i + 1),
            0,
            127,
            36 + i));
    }

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "midiCcEnabled", "MIDI CC Enabled", true));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "midiChannel", "MIDI Channel", 1, 16, 1));

    // CC mapping (per ball): base+(ballIndex*6 + 0..5) => PosX, PosY, PosZ, Speed, Proximity, Impact
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "midiCcBase", "MIDI CC Base", 0, 80, 20));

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
