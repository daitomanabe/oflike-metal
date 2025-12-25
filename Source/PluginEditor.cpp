#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
void styleKnob(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
}

void styleBar(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 18);
}

void styleHeaderLabel(juce::Label& l)
{
    l.setJustificationType(juce::Justification::centredLeft);
    l.setColour(juce::Label::textColourId, juce::Colour(0xFFBFD4FF).withAlpha(0.8f));
    l.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
}

void styleSmallLabel(juce::Label& l)
{
    l.setJustificationType(juce::Justification::centredLeft);
    l.setColour(juce::Label::textColourId, juce::Colour(0xFFBFD4FF).withAlpha(0.75f));
    l.setFont(juce::Font(juce::FontOptions(11.0f)));
}
} // namespace

SceneView::SceneView(KineticFluxAudioProcessor& p)
    : audioProcessor(p)
{
    startTimerHz(30);
}

void SceneView::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.fillAll(juce::Colour(0xFF0F1115));
    g.setColour(juce::Colour(0xFF202531));
    g.fillRoundedRectangle(bounds.reduced(6.0f), 10.0f);

    auto innerFrame = bounds.reduced(14.0f);
    g.setColour(juce::Colour(0xFF2C3444));
    g.drawRoundedRectangle(innerFrame, 8.0f, 1.5f);

    const auto s = audioProcessor.getUiState();

    auto inner = innerFrame;
    auto headerArea = inner.removeFromTop(18.0f);

    g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.7f));
    g.setFont(12.0f);
    g.drawText("KINETIC FLUX (prototype)", headerArea.toNearestInt(), juce::Justification::left);

    auto meterArea = inner.removeFromTop(14.0f);
    meterArea = meterArea.withTrimmedTop(2.0f).withTrimmedBottom(2.0f);

    g.setColour(juce::Colour(0xFF2C3444));
    g.fillRoundedRectangle(meterArea, 3.0f);

    const float prox = juce::jlimit(0.0f, 1.0f, s.proximity);
    auto fillArea = meterArea.withWidth(meterArea.getWidth() * prox);
    g.setColour(juce::Colour(0xFFE15B8A).withAlpha(0.85f));
    g.fillRoundedRectangle(fillArea, 3.0f);

    auto zArea = inner.removeFromTop(14.0f);
    zArea = zArea.withTrimmedTop(2.0f).withTrimmedBottom(2.0f);

    g.setColour(juce::Colour(0xFF2C3444));
    g.fillRoundedRectangle(zArea, 3.0f);

    const float z01 = (juce::jlimit(-1.0f, 1.0f, s.posZ) + 1.0f) * 0.5f;
    auto zFill = zArea.withWidth(zArea.getWidth() * z01);
    g.setColour(juce::Colour(0xFF5BB0E1).withAlpha(0.85f));
    g.fillRoundedRectangle(zFill, 3.0f);

    auto sceneArea = inner;
    g.setColour(juce::Colour(0xFF202531));
    g.fillRoundedRectangle(sceneArea.reduced(2.0f), 6.0f);

    auto viewport = sceneArea.reduced(18.0f);

    struct Proj
    {
        float x = 0.0f;
        float y = 0.0f;
        float invZ = 0.0f;
    };

    constexpr float yaw = -0.70f;
    constexpr float pitch = 0.36f;
    constexpr float camDist = 3.25f;

    const float cy = std::cos(yaw);
    const float sy = std::sin(yaw);
    const float cx = std::cos(pitch);
    const float sx = std::sin(pitch);

    auto project = [&](float x, float y, float z) -> Proj
    {
        const float x1 = cy * x + sy * z;
        const float z1 = -sy * x + cy * z;
        const float y1 = y;

        const float y2 = cx * y1 - sx * z1;
        const float z2 = sx * y1 + cx * z1;
        const float x2 = x1;

        const float zCam = z2 + camDist;
        const float invZ = 1.0f / std::max(0.12f, zCam);
        return Proj { x2 * invZ, y2 * invZ, invZ };
    };

    float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
    float minInvZ = 0.0f, maxInvZ = 0.0f;
    bool boundsInit = false;

    auto expandBounds = [&](const Proj& p)
    {
        if (!boundsInit)
        {
            minX = maxX = p.x;
            minY = maxY = p.y;
            minInvZ = maxInvZ = p.invZ;
            boundsInit = true;
            return;
        }

        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
        minInvZ = std::min(minInvZ, p.invZ);
        maxInvZ = std::max(maxInvZ, p.invZ);
    };

    const int containerShapeIndex = static_cast<int>(audioProcessor.apvts.getRawParameterValue("containerShape")->load());

    struct Edge
    {
        int a = 0;
        int b = 0;
    };

    // Pre-project wireframe points to compute a good scale.
    std::array<Proj, 8> boxProj {};
    std::array<Proj, 4> tetraProj {};
    std::array<Proj, 6> octaProj {};

    constexpr std::array<PhysicsEngine::Vec3, 8> boxVerts {
        PhysicsEngine::Vec3(-1.0f, -1.0f, -1.0f),
        PhysicsEngine::Vec3(+1.0f, -1.0f, -1.0f),
        PhysicsEngine::Vec3(+1.0f, +1.0f, -1.0f),
        PhysicsEngine::Vec3(-1.0f, +1.0f, -1.0f),
        PhysicsEngine::Vec3(-1.0f, -1.0f, +1.0f),
        PhysicsEngine::Vec3(+1.0f, -1.0f, +1.0f),
        PhysicsEngine::Vec3(+1.0f, +1.0f, +1.0f),
        PhysicsEngine::Vec3(-1.0f, +1.0f, +1.0f),
    };

    constexpr std::array<Edge, 12> boxEdges {
        Edge { 0, 1 }, Edge { 1, 2 }, Edge { 2, 3 }, Edge { 3, 0 },
        Edge { 4, 5 }, Edge { 5, 6 }, Edge { 6, 7 }, Edge { 7, 4 },
        Edge { 0, 4 }, Edge { 1, 5 }, Edge { 2, 6 }, Edge { 3, 7 },
    };

    constexpr std::array<PhysicsEngine::Vec3, 4> tetraVerts {
        PhysicsEngine::Vec3(-1.0f, -1.0f, -1.0f),
        PhysicsEngine::Vec3(-1.0f, +1.0f, +1.0f),
        PhysicsEngine::Vec3(+1.0f, -1.0f, +1.0f),
        PhysicsEngine::Vec3(+1.0f, +1.0f, -1.0f),
    };

    constexpr std::array<Edge, 6> tetraEdges {
        Edge { 0, 1 }, Edge { 0, 2 }, Edge { 0, 3 },
        Edge { 1, 2 }, Edge { 1, 3 }, Edge { 2, 3 },
    };

    constexpr std::array<PhysicsEngine::Vec3, 6> octaVerts {
        PhysicsEngine::Vec3(+1.0f, 0.0f, 0.0f),
        PhysicsEngine::Vec3(-1.0f, 0.0f, 0.0f),
        PhysicsEngine::Vec3(0.0f, +1.0f, 0.0f),
        PhysicsEngine::Vec3(0.0f, -1.0f, 0.0f),
        PhysicsEngine::Vec3(0.0f, 0.0f, +1.0f),
        PhysicsEngine::Vec3(0.0f, 0.0f, -1.0f),
    };

    constexpr std::array<Edge, 12> octaEdges {
        Edge { 0, 2 }, Edge { 0, 3 }, Edge { 0, 4 }, Edge { 0, 5 },
        Edge { 1, 2 }, Edge { 1, 3 }, Edge { 1, 4 }, Edge { 1, 5 },
        Edge { 2, 4 }, Edge { 2, 5 }, Edge { 3, 4 }, Edge { 3, 5 },
    };

    constexpr int sphereSegments = 48;
    std::array<Proj, sphereSegments> sphereRingXY {};
    std::array<Proj, sphereSegments> sphereRingXZ {};
    std::array<Proj, sphereSegments> sphereRingYZ {};

    if (containerShapeIndex == 0)
    {
        for (std::size_t i = 0; i < boxVerts.size(); ++i)
        {
            boxProj[i] = project(boxVerts[i].x, boxVerts[i].y, boxVerts[i].z);
            expandBounds(boxProj[i]);
        }
    }
    else if (containerShapeIndex == 1)
    {
        for (int i = 0; i < sphereSegments; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(sphereSegments);
            const float a = juce::MathConstants<float>::twoPi * t;
            const float c = std::cos(a);
            const float sn = std::sin(a);

            sphereRingXY[static_cast<std::size_t>(i)] = project(c, sn, 0.0f);
            sphereRingXZ[static_cast<std::size_t>(i)] = project(c, 0.0f, sn);
            sphereRingYZ[static_cast<std::size_t>(i)] = project(0.0f, c, sn);

            expandBounds(sphereRingXY[static_cast<std::size_t>(i)]);
            expandBounds(sphereRingXZ[static_cast<std::size_t>(i)]);
            expandBounds(sphereRingYZ[static_cast<std::size_t>(i)]);
        }
    }
    else if (containerShapeIndex == 2)
    {
        for (std::size_t i = 0; i < tetraVerts.size(); ++i)
        {
            tetraProj[i] = project(tetraVerts[i].x, tetraVerts[i].y, tetraVerts[i].z);
            expandBounds(tetraProj[i]);
        }
    }
    else
    {
        for (std::size_t i = 0; i < octaVerts.size(); ++i)
        {
            octaProj[i] = project(octaVerts[i].x, octaVerts[i].y, octaVerts[i].z);
            expandBounds(octaProj[i]);
        }
    }

    if (!boundsInit)
        return;

    const float spanX = std::max(1.0e-6f, maxX - minX);
    const float spanY = std::max(1.0e-6f, maxY - minY);
    const float scale = 0.92f * std::min(viewport.getWidth() / spanX, viewport.getHeight() / spanY);
    const float midX = 0.5f * (minX + maxX);
    const float midY = 0.5f * (minY + maxY);
    const auto centre = viewport.getCentre();

    auto toScreen = [&](const Proj& p) -> juce::Point<float>
    {
        return { centre.x + (p.x - midX) * scale,
                 centre.y - (p.y - midY) * scale };
    };

    const float invZSpan = std::max(1.0e-6f, maxInvZ - minInvZ);

    auto edgeAlpha = [&](const Proj& a, const Proj& b)
    {
        const float avgInvZ = 0.5f * (a.invZ + b.invZ);
        return juce::jlimit(0.0f, 1.0f, (avgInvZ - minInvZ) / invZSpan);
    };

    if (containerShapeIndex == 0)
    {
        for (const auto& e : boxEdges)
        {
            const auto& p0 = boxProj[static_cast<std::size_t>(e.a)];
            const auto& p1 = boxProj[static_cast<std::size_t>(e.b)];
            const float depth01 = edgeAlpha(p0, p1);

            g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.10f + 0.35f * depth01));
            g.drawLine(juce::Line<float>(toScreen(p0), toScreen(p1)), 1.25f);
        }
    }
    else if (containerShapeIndex == 1)
    {
        for (int i = 0; i < sphereSegments; ++i)
        {
            const int j = (i + 1) % sphereSegments;
            const auto& a0 = sphereRingXY[static_cast<std::size_t>(i)];
            const auto& b0 = sphereRingXY[static_cast<std::size_t>(j)];
            const auto& a1 = sphereRingXZ[static_cast<std::size_t>(i)];
            const auto& b1 = sphereRingXZ[static_cast<std::size_t>(j)];
            const auto& a2 = sphereRingYZ[static_cast<std::size_t>(i)];
            const auto& b2 = sphereRingYZ[static_cast<std::size_t>(j)];

            g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.10f + 0.28f * edgeAlpha(a0, b0)));
            g.drawLine(juce::Line<float>(toScreen(a0), toScreen(b0)), 1.1f);

            g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.10f + 0.28f * edgeAlpha(a1, b1)));
            g.drawLine(juce::Line<float>(toScreen(a1), toScreen(b1)), 1.1f);

            g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.10f + 0.28f * edgeAlpha(a2, b2)));
            g.drawLine(juce::Line<float>(toScreen(a2), toScreen(b2)), 1.1f);
        }
    }
    else if (containerShapeIndex == 2)
    {
        for (const auto& e : tetraEdges)
        {
            const auto& p0 = tetraProj[static_cast<std::size_t>(e.a)];
            const auto& p1 = tetraProj[static_cast<std::size_t>(e.b)];
            const float depth01 = edgeAlpha(p0, p1);

            g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.10f + 0.35f * depth01));
            g.drawLine(juce::Line<float>(toScreen(p0), toScreen(p1)), 1.25f);
        }
    }
    else
    {
        for (const auto& e : octaEdges)
        {
            const auto& p0 = octaProj[static_cast<std::size_t>(e.a)];
            const auto& p1 = octaProj[static_cast<std::size_t>(e.b)];
            const float depth01 = edgeAlpha(p0, p1);

            g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.10f + 0.35f * depth01));
            g.drawLine(juce::Line<float>(toScreen(p0), toScreen(p1)), 1.25f);
        }
    }

    for (std::size_t i = 0; i < PhysicsEngine::maxBalls; ++i)
    {
        if (s.ballEnabled[i] == 0)
            continue;

        const auto p = project(s.ballPosX[i], s.ballPosY[i], s.ballPosZ[i]);
        const auto pt = toScreen(p);

        const bool isDriver = static_cast<int>(i) == s.driverBallIndex;
        const float speed = juce::jlimit(0.0f, 1.0f, s.ballSpeed[i]);
        const float depth01 = juce::jlimit(0.0f, 1.0f, (p.invZ - minInvZ) / invZSpan);

        const float rBase = isDriver ? (6.0f + 14.0f * speed) : (3.5f + 9.0f * speed);
        const float r = rBase * (0.70f + 0.70f * depth01);

        if (isDriver)
        {
            g.setColour(juce::Colour(0xFF5BE1A6).withAlpha(0.08f + 0.16f * depth01));
            g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);
        }

        const auto c = isDriver ? juce::Colour(0xFF5BE1A6).withAlpha(0.95f)
                                : juce::Colour(0xFFBFD4FF).withAlpha((0.30f + 0.45f * depth01) + 0.20f * speed);
        g.setColour(c);
        g.fillEllipse(pt.x - 4.5f, pt.y - 4.5f, 9.0f, 9.0f);
    }
}

void SceneView::resized()
{
}

void SceneView::timerCallback()
{
    repaint();
}

KineticFluxAudioProcessorEditor::KineticFluxAudioProcessorEditor(KineticFluxAudioProcessor& p)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , sceneView(p)
{
    setSize(980, 1120);

    for (auto* s : { &gravityX, &gravityY, &gravityZ, &restitution, &friction, &ballCount, &tempoScale, &baseFreq, &resonance, &cutoffMin, &cutoffMax, &droneLevel, &impactLevel, &proximityMax, &impactCooldown })
        styleKnob(*s);

    styleBar(cruiseSpeed);

    addAndMakeVisible(sceneView);

    for (auto* s : { &gravityX, &gravityY, &gravityZ, &restitution, &friction, &ballCount, &tempoScale, &baseFreq, &resonance, &cutoffMin, &cutoffMax, &droneLevel, &impactLevel, &proximityMax, &impactCooldown })
        addAndMakeVisible(*s);

    gravityXAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gravityX", gravityX);
    gravityYAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gravityY", gravityY);
    gravityZAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gravityZ", gravityZ);
    restitutionAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "restitution", restitution);
    frictionAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "friction", friction);
    tempoScaleAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "tempoScale", tempoScale);
    ballCountAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "ballCount", ballCount);
    baseFreqAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "baseFreq", baseFreq);
    resonanceAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "resonance", resonance);
    cutoffMinAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "cutoffMin", cutoffMin);
    cutoffMaxAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "cutoffMax", cutoffMax);
    droneLevelAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "droneLevelDb", droneLevel);
    impactLevelAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "impactLevelDb", impactLevel);
    proximityMaxAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "proximityMax", proximityMax);
    impactCooldownAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "impactCooldownMs", impactCooldown);

    motionModeLabel.setText("Motion", juce::dontSendNotification);
    cruiseSpeedLabel.setText("Cruise Speed", juce::dontSendNotification);
    for (auto* l : { &motionModeLabel, &cruiseSpeedLabel })
    {
        styleHeaderLabel(*l);
        addAndMakeVisible(*l);
    }

    motionMode.addItemList(juce::StringArray { "Damped", "Constant Speed" }, 1);
    addAndMakeVisible(motionMode);
    addAndMakeVisible(cruiseSpeed);
    motionModeAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "motionMode", motionMode);
    cruiseSpeedAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "cruiseSpeed", cruiseSpeed);

    motionMode.onChange = [this]
    {
        const bool isConstant = motionMode.getSelectedItemIndex() == 1;
        cruiseSpeed.setEnabled(isConstant);
        cruiseSpeedLabel.setEnabled(isConstant);
    };
    motionMode.onChange();

    containerShapeLabel.setText("Shape", juce::dontSendNotification);
    styleHeaderLabel(containerShapeLabel);
    addAndMakeVisible(containerShapeLabel);

    containerShape.addItemList(juce::StringArray { "Box", "Sphere", "Tetrahedron", "Octahedron" }, 1);
    addAndMakeVisible(containerShape);
    containerShapeAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "containerShape", containerShape);

    driverModeLabel.setText("Driver", juce::dontSendNotification);
    selectedBallLabel.setText("Ball", juce::dontSendNotification);
    for (auto* l : { &driverModeLabel, &selectedBallLabel })
    {
        styleHeaderLabel(*l);
        addAndMakeVisible(*l);
    }

    driverMode.addItemList(juce::StringArray { "Most Active", "Selected" }, 1);

    juce::StringArray ballChoices;
    for (int i = 0; i < static_cast<int>(PhysicsEngine::maxBalls); ++i)
        ballChoices.add("Ball " + juce::String(i + 1));
    selectedBall.addItemList(ballChoices, 1);

    driverMode.onChange = [this]
    {
        const bool isSelectedMode = driverMode.getSelectedItemIndex() == 1;
        selectedBall.setEnabled(isSelectedMode);
        selectedBallLabel.setEnabled(isSelectedMode);
    };

    addAndMakeVisible(driverMode);
    addAndMakeVisible(selectedBall);
    driverModeAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "driverMode", driverMode);
    selectedBallAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "selectedBall", selectedBall);
    driverMode.onChange();

    midiGroup.setText("MIDI Notes");
    addAndMakeVisible(midiGroup);

    for (int i = 0; i < static_cast<int>(PhysicsEngine::maxBalls); ++i)
    {
        const auto idx = static_cast<std::size_t>(i);

        midiNoteLabels[idx].setText("Ball " + juce::String(i + 1), juce::dontSendNotification);
        styleSmallLabel(midiNoteLabels[idx]);
        addAndMakeVisible(midiNoteLabels[idx]);

        styleBar(midiNote[idx]);
        midiNote[idx].setNumDecimalPlacesToDisplay(0);
        addAndMakeVisible(midiNote[idx]);

        midiNoteAttach[idx] = std::make_unique<SliderAttachment>(audioProcessor.apvts, "midiNoteBall" + juce::String(i + 1), midiNote[idx]);
    }

    quantizeGroup.setText("Quantize");
    addAndMakeVisible(quantizeGroup);

    quantizeEnable.setButtonText("Enable");
    addAndMakeVisible(quantizeEnable);
    quantizeEnableAttach = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "quantizeEnabled", quantizeEnable);

    quantizeGridLabel.setText("Grid", juce::dontSendNotification);
    styleSmallLabel(quantizeGridLabel);
    addAndMakeVisible(quantizeGridLabel);

    quantizeGrid.addItemList(juce::StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 1);
    addAndMakeVisible(quantizeGrid);
    quantizeGridAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "quantizeGrid", quantizeGrid);

    quantizeModeLabel.setText("Mode", juce::dontSendNotification);
    styleSmallLabel(quantizeModeLabel);
    addAndMakeVisible(quantizeModeLabel);

    quantizeMode.addItemList(juce::StringArray { "Forward", "Nearest" }, 1);
    addAndMakeVisible(quantizeMode);
    quantizeModeAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "quantizeMode", quantizeMode);

    quantizeBpmLabel.setText("BPM", juce::dontSendNotification);
    styleSmallLabel(quantizeBpmLabel);
    addAndMakeVisible(quantizeBpmLabel);

    styleBar(quantizeBpm);
    quantizeBpm.setNumDecimalPlacesToDisplay(1);
    addAndMakeVisible(quantizeBpm);
    quantizeBpmAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "quantizeBpm", quantizeBpm);

    auto updateQuantizeEnabled = [this]
    {
        const bool enabled = quantizeEnable.getToggleState();
        quantizeGrid.setEnabled(enabled);
        quantizeGridLabel.setEnabled(enabled);
        quantizeMode.setEnabled(enabled);
        quantizeModeLabel.setEnabled(enabled);
        quantizeBpm.setEnabled(enabled);
        quantizeBpmLabel.setEnabled(enabled);
    };

    quantizeEnable.onClick = updateQuantizeEnabled;
    updateQuantizeEnabled();

    midiCcGroup.setText("MIDI CC (Per Ball)");
    addAndMakeVisible(midiCcGroup);

    midiCcEnable.setButtonText("Enable");
    addAndMakeVisible(midiCcEnable);
    midiCcEnableAttach = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "midiCcEnabled", midiCcEnable);

    midiCcChannelLabel.setText("Ch", juce::dontSendNotification);
    styleSmallLabel(midiCcChannelLabel);
    addAndMakeVisible(midiCcChannelLabel);

    styleBar(midiCcChannel);
    midiCcChannel.setNumDecimalPlacesToDisplay(0);
    addAndMakeVisible(midiCcChannel);
    midiCcChannelAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "midiChannel", midiCcChannel);

    midiCcBaseLabel.setText("CC Base", juce::dontSendNotification);
    styleSmallLabel(midiCcBaseLabel);
    addAndMakeVisible(midiCcBaseLabel);

    styleBar(midiCcBase);
    midiCcBase.setNumDecimalPlacesToDisplay(0);
    addAndMakeVisible(midiCcBase);
    midiCcBaseAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "midiCcBase", midiCcBase);

    midiCcMappingLabel.setText("CC base + (Ball-1)*6 + 0..5: X, Y, Z, Speed, Prox, Impact", juce::dontSendNotification);
    styleSmallLabel(midiCcMappingLabel);
    addAndMakeVisible(midiCcMappingLabel);

    modGroup.setText("Mod Matrix");
    addAndMakeVisible(modGroup);

    modHeaderRoute.setText("Route", juce::dontSendNotification);
    modHeaderSource.setText("Source", juce::dontSendNotification);
    modHeaderTarget.setText("Target", juce::dontSendNotification);
    modHeaderAmount.setText("Amount", juce::dontSendNotification);
    modHeaderLag.setText("Lag (ms)", juce::dontSendNotification);
    for (auto* l : { &modHeaderRoute, &modHeaderSource, &modHeaderTarget, &modHeaderAmount, &modHeaderLag })
    {
        styleHeaderLabel(*l);
        addAndMakeVisible(*l);
    }

    const auto& sources = KineticFluxMod::sourceNames();
    const auto& targets = KineticFluxMod::targetNames();

    for (int i = 0; i < KineticFluxMod::numRoutes; ++i)
    {
        routeLabels[static_cast<std::size_t>(i)].setText("R" + juce::String(i + 1), juce::dontSendNotification);
        routeLabels[static_cast<std::size_t>(i)].setJustificationType(juce::Justification::centredLeft);
        routeLabels[static_cast<std::size_t>(i)].setColour(juce::Label::textColourId, juce::Colour(0xFFBFD4FF).withAlpha(0.75f));
        addAndMakeVisible(routeLabels[static_cast<std::size_t>(i)]);

        routeSource[static_cast<std::size_t>(i)].addItemList(sources, 1);
        routeTarget[static_cast<std::size_t>(i)].addItemList(targets, 1);
        addAndMakeVisible(routeSource[static_cast<std::size_t>(i)]);
        addAndMakeVisible(routeTarget[static_cast<std::size_t>(i)]);

        styleBar(routeAmount[static_cast<std::size_t>(i)]);
        styleBar(routeLag[static_cast<std::size_t>(i)]);
        addAndMakeVisible(routeAmount[static_cast<std::size_t>(i)]);
        addAndMakeVisible(routeLag[static_cast<std::size_t>(i)]);

        routeSourceAttach[static_cast<std::size_t>(i)] = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts,
                                                                                              KineticFluxMod::routeSourceParamId(i),
                                                                                              routeSource[static_cast<std::size_t>(i)]);
        routeTargetAttach[static_cast<std::size_t>(i)] = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts,
                                                                                              KineticFluxMod::routeTargetParamId(i),
                                                                                              routeTarget[static_cast<std::size_t>(i)]);
        routeAmountAttach[static_cast<std::size_t>(i)] = std::make_unique<SliderAttachment>(audioProcessor.apvts,
                                                                                            KineticFluxMod::routeAmountParamId(i),
                                                                                            routeAmount[static_cast<std::size_t>(i)]);
        routeLagAttach[static_cast<std::size_t>(i)] = std::make_unique<SliderAttachment>(audioProcessor.apvts,
                                                                                         KineticFluxMod::routeLagParamId(i),
                                                                                         routeLag[static_cast<std::size_t>(i)]);
    }
}

void KineticFluxAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF0B0D11));
}

void KineticFluxAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);

    auto left = area.removeFromLeft(420);
    sceneView.setBounds(left);

    auto right = area;

    auto row1 = right.removeFromTop(96);
    gravityX.setBounds(row1.removeFromLeft(96));
    gravityY.setBounds(row1.removeFromLeft(96));
    gravityZ.setBounds(row1.removeFromLeft(96));
    restitution.setBounds(row1.removeFromLeft(96));
    friction.setBounds(row1.removeFromLeft(96));

    auto row2 = right.removeFromTop(96);
    ballCount.setBounds(row2.removeFromLeft(96));
    tempoScale.setBounds(row2.removeFromLeft(96));
    baseFreq.setBounds(row2.removeFromLeft(96));
    resonance.setBounds(row2.removeFromLeft(96));
    cutoffMin.setBounds(row2.removeFromLeft(96));

    auto row3 = right.removeFromTop(96);
    cutoffMax.setBounds(row3.removeFromLeft(96));
    droneLevel.setBounds(row3.removeFromLeft(96));
    impactLevel.setBounds(row3.removeFromLeft(96));
    proximityMax.setBounds(row3.removeFromLeft(96));
    impactCooldown.setBounds(row3.removeFromLeft(96));

    auto driverRow = right.removeFromTop(54);
    auto driverArea = driverRow.reduced(6, 8);
    auto driverLeft = driverArea.removeFromLeft(driverArea.getWidth() / 2);
    driverModeLabel.setBounds(driverLeft.removeFromTop(18));
    driverMode.setBounds(driverLeft.removeFromTop(28));

    auto driverRight = driverArea;
    selectedBallLabel.setBounds(driverRight.removeFromTop(18));
    selectedBall.setBounds(driverRight.removeFromTop(28));

    auto motionRow = right.removeFromTop(54);
    auto motionArea = motionRow.reduced(6, 8);
    auto motionLeft = motionArea.removeFromLeft(motionArea.getWidth() / 2);
    motionModeLabel.setBounds(motionLeft.removeFromTop(18));
    motionMode.setBounds(motionLeft.removeFromTop(28));

    auto motionRight = motionArea;
    cruiseSpeedLabel.setBounds(motionRight.removeFromTop(18));
    cruiseSpeed.setBounds(motionRight.removeFromTop(28));

    auto shapeRow = right.removeFromTop(54);
    auto shapeArea = shapeRow.reduced(6, 8);
    containerShapeLabel.setBounds(shapeArea.removeFromTop(18));
    containerShape.setBounds(shapeArea.removeFromTop(28));

    right.removeFromTop(8);

    auto midiArea = right.removeFromTop(120);
    midiGroup.setBounds(midiArea);

    auto midi = midiArea.reduced(14, 18);

    auto layoutMidiRow = [&](juce::Rectangle<int> rowArea, int firstIndex)
    {
        const int colWidth = rowArea.getWidth() / 4;

        for (int c = 0; c < 4; ++c)
        {
            const int idx = firstIndex + c;
            auto cell = rowArea.removeFromLeft(c < 3 ? colWidth : rowArea.getWidth()).reduced(4, 0);

            midiNoteLabels[static_cast<std::size_t>(idx)].setBounds(cell.removeFromTop(14));
            midiNote[static_cast<std::size_t>(idx)].setBounds(cell);
        }
    };

    layoutMidiRow(midi.removeFromTop(38), 0);
    midi.removeFromTop(8);
    layoutMidiRow(midi.removeFromTop(38), 4);

    right.removeFromTop(8);

    auto quantArea = right.removeFromTop(100);
    quantizeGroup.setBounds(quantArea);

    auto quant = quantArea.reduced(14, 18);

    auto quantRow1 = quant.removeFromTop(22);
    quantizeEnable.setBounds(quantRow1.removeFromLeft(110));

    auto quantGridArea = quantRow1.removeFromLeft(quantRow1.getWidth() / 2);
    quantizeGridLabel.setBounds(quantGridArea.removeFromLeft(80));
    quantizeGrid.setBounds(quantGridArea);

    auto quantModeArea = quantRow1;
    quantizeModeLabel.setBounds(quantModeArea.removeFromLeft(80));
    quantizeMode.setBounds(quantModeArea);

    quant.removeFromTop(6);

    auto quantRow2 = quant.removeFromTop(22);
    quantizeBpmLabel.setBounds(quantRow2.removeFromLeft(80));
    quantizeBpm.setBounds(quantRow2);

    right.removeFromTop(8);

    auto ccArea = right.removeFromTop(110);
    midiCcGroup.setBounds(ccArea);

    auto cc = ccArea.reduced(14, 18);

    auto ccRow1 = cc.removeFromTop(22);
    midiCcEnable.setBounds(ccRow1.removeFromLeft(110));
    midiCcMappingLabel.setBounds(ccRow1);

    cc.removeFromTop(6);

    auto ccRow2 = cc.removeFromTop(22);
    midiCcChannelLabel.setBounds(ccRow2.removeFromLeft(80));
    midiCcChannel.setBounds(ccRow2);

    cc.removeFromTop(6);

    auto ccRow3 = cc.removeFromTop(22);
    midiCcBaseLabel.setBounds(ccRow3.removeFromLeft(80));
    midiCcBase.setBounds(ccRow3);

    right.removeFromTop(8);

    modGroup.setBounds(right);
    auto mod = right.reduced(14, 26);

    auto header = mod.removeFromTop(20);
    modHeaderRoute.setBounds(header.removeFromLeft(40));
    modHeaderSource.setBounds(header.removeFromLeft(130));
    modHeaderTarget.setBounds(header.removeFromLeft(100));
    modHeaderAmount.setBounds(header.removeFromLeft(110));
    modHeaderLag.setBounds(header);

    for (int i = 0; i < KineticFluxMod::numRoutes; ++i)
    {
        auto row = mod.removeFromTop(30);

        routeLabels[static_cast<std::size_t>(i)].setBounds(row.removeFromLeft(40));
        routeSource[static_cast<std::size_t>(i)].setBounds(row.removeFromLeft(130).reduced(0, 4));
        routeTarget[static_cast<std::size_t>(i)].setBounds(row.removeFromLeft(100).reduced(0, 4));
        routeAmount[static_cast<std::size_t>(i)].setBounds(row.removeFromLeft(110).reduced(0, 6));
        routeLag[static_cast<std::size_t>(i)].setBounds(row.reduced(0, 6));
        mod.removeFromTop(2);
    }
}
