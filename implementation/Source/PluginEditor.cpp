#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
void styleBar(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 18);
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

    const auto sampleName = audioProcessor.getLoadedSampleName();
    const auto sampleText = sampleName.isNotEmpty() ? ("Sample: " + sampleName) : juce::String("Drop audio file to load");
    g.drawText(sampleText, headerArea.toNearestInt(), juce::Justification::right);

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

    if (isDragOver)
    {
        g.setColour(juce::Colour(0xFF5BB0E1).withAlpha(0.35f));
        g.drawRoundedRectangle(innerFrame, 8.0f, 3.0f);

        g.setColour(juce::Colour(0xFFBFD4FF).withAlpha(0.8f));
        g.setFont(16.0f);
        g.drawText("Drop audio file to load", viewport.toNearestInt(), juce::Justification::centred);
    }
}

void SceneView::resized()
{
}

bool SceneView::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& p : files)
    {
        const juce::File f(p);
        if (f.existsAsFile() && f.hasFileExtension("wav;aif;aiff;flac;ogg;mp3;m4a;caf"))
            return true;
    }
    return false;
}

void SceneView::fileDragEnter(const juce::StringArray&, int, int)
{
    isDragOver = true;
    repaint();
}

void SceneView::fileDragExit(const juce::StringArray&)
{
    isDragOver = false;
    repaint();
}

void SceneView::filesDropped(const juce::StringArray& files, int, int)
{
    isDragOver = false;

    for (const auto& p : files)
    {
        const juce::File f(p);
        if (!f.existsAsFile())
            continue;
        if (!f.hasFileExtension("wav;aif;aiff;flac;ogg;mp3;m4a;caf"))
            continue;

        (void) audioProcessor.loadGranularSampleFromFile(f);
        break;
    }

    repaint();
}

void SceneView::timerCallback()
{
    repaint();
}

KineticFluxAudioProcessorEditor::KineticFluxAudioProcessorEditor(KineticFluxAudioProcessor& p)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , sceneView(p)
    , rightTabs(juce::TabbedButtonBar::TabsAtTop)
{
    setSize(1280, 720);

    addAndMakeVisible(rightTabs);
    rightTabs.setTabBarDepth(28);
    rightTabs.setColour(juce::TabbedComponent::backgroundColourId, juce::Colour(0xFF0F1115));
    rightTabs.setColour(juce::TabbedComponent::outlineColourId, juce::Colour(0xFF2C3444));
    rightTabs.setColour(juce::TabbedButtonBar::tabTextColourId, juce::Colour(0xFFBFD4FF).withAlpha(0.7f));
    rightTabs.setColour(juce::TabbedButtonBar::frontTextColourId, juce::Colour(0xFFBFD4FF));

    const auto tabColour = juce::Colour(0xFF151A23);
    rightTabs.addTab("Scene", tabColour, &tabScene, false);
    rightTabs.addTab("Granular", tabColour, &tabGranular, false);
    rightTabs.addTab("Quantize", tabColour, &tabQuantize, false);
    rightTabs.addTab("Filter", tabColour, &tabFilter, false);
    rightTabs.addTab("Dist", tabColour, &tabDistortion, false);
    rightTabs.addTab("Delay", tabColour, &tabDelay, false);
    rightTabs.addTab("Reverb", tabColour, &tabReverb, false);

    sceneGroup.setText("Scene");
    addAndMakeVisible(sceneGroup);
    dampedGroup.setText("Damped Physics");
    addAndMakeVisible(dampedGroup);

    for (auto* s : { &gravityX, &gravityY, &gravityZ, &restitution, &friction, &ballCount, &tempoScale, &impactCooldown, &cruiseSpeed })
        styleBar(*s);

    for (auto* s : { &ballCount, &impactCooldown })
        s->setNumDecimalPlacesToDisplay(0);

    tempoScale.setNumDecimalPlacesToDisplay(3);
    restitution.setNumDecimalPlacesToDisplay(3);
    friction.setNumDecimalPlacesToDisplay(3);
    gravityX.setNumDecimalPlacesToDisplay(2);
    gravityY.setNumDecimalPlacesToDisplay(2);
    gravityZ.setNumDecimalPlacesToDisplay(2);

    addAndMakeVisible(sceneView);

    for (auto* s : { &gravityX, &gravityY, &gravityZ, &restitution, &friction, &ballCount, &tempoScale, &impactCooldown })
        addAndMakeVisible(*s);

    gravityXAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gravityX", gravityX);
    gravityYAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gravityY", gravityY);
    gravityZAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gravityZ", gravityZ);
    restitutionAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "restitution", restitution);
    frictionAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "friction", friction);
    tempoScaleAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "tempoScale", tempoScale);
    ballCountAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "ballCount", ballCount);
    proximityMaxAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "proximityMax", proximityMax);
    impactCooldownAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "impactCooldownMs", impactCooldown);

    gravityXLabel.setText("Gx", juce::dontSendNotification);
    gravityYLabel.setText("Gy", juce::dontSendNotification);
    gravityZLabel.setText("Gz", juce::dontSendNotification);
    restitutionLabel.setText("Restit.", juce::dontSendNotification);
    frictionLabel.setText("Friction", juce::dontSendNotification);
    for (auto* l : { &gravityXLabel, &gravityYLabel, &gravityZLabel, &restitutionLabel, &frictionLabel })
    {
        styleSmallLabel(*l);
        addAndMakeVisible(*l);
    }

    motionModeLabel.setText("Motion", juce::dontSendNotification);
    cruiseSpeedLabel.setText("Speed", juce::dontSendNotification);
    containerShapeLabel.setText("Shape", juce::dontSendNotification);
    ballCountLabel.setText("Balls", juce::dontSendNotification);
    tempoScaleLabel.setText("Tempo", juce::dontSendNotification);
    impactCooldownLabel.setText("Cooldown", juce::dontSendNotification);
    for (auto* l : { &motionModeLabel, &cruiseSpeedLabel, &containerShapeLabel, &ballCountLabel, &tempoScaleLabel, &impactCooldownLabel })
    {
        styleSmallLabel(*l);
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
        dampedGroup.setVisible(!isConstant);

        for (auto* c : { static_cast<juce::Component*>(&gravityX),
                         static_cast<juce::Component*>(&gravityY),
                         static_cast<juce::Component*>(&gravityZ),
                         static_cast<juce::Component*>(&restitution),
                         static_cast<juce::Component*>(&friction),
                         static_cast<juce::Component*>(&gravityXLabel),
                         static_cast<juce::Component*>(&gravityYLabel),
                         static_cast<juce::Component*>(&gravityZLabel),
                         static_cast<juce::Component*>(&restitutionLabel),
                         static_cast<juce::Component*>(&frictionLabel) })
        {
            c->setVisible(!isConstant);
        }

        resized();
    };
    motionMode.onChange();

    containerShape.addItemList(juce::StringArray { "Box", "Sphere", "Tetrahedron", "Octahedron" }, 1);
    addAndMakeVisible(containerShape);
    containerShapeAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "containerShape", containerShape);

    granularGroup.setText("Granular");
    addAndMakeVisible(granularGroup);

    grainLevelLabel.setText("Level", juce::dontSendNotification);
    grainLengthLabel.setText("Length", juce::dontSendNotification);
    grainsPerImpactLabel.setText("Burst", juce::dontSendNotification);
    grainPitchLabel.setText("Pitch", juce::dontSendNotification);
    grainPitchJitterLabel.setText("Pitch Jit", juce::dontSendNotification);
    grainPitchFromZLabel.setText("Z->Pitch", juce::dontSendNotification);
    grainPosJitterLabel.setText("Pos Jit", juce::dontSendNotification);

    for (auto* l : { &grainLevelLabel, &grainLengthLabel, &grainsPerImpactLabel, &grainPitchLabel, &grainPitchJitterLabel, &grainPitchFromZLabel, &grainPosJitterLabel })
    {
        styleSmallLabel(*l);
        addAndMakeVisible(*l);
    }

    for (auto* s : { &grainLevelDb, &grainLengthMs, &grainsPerImpact, &grainPitchSemis, &grainPitchJitterSemis, &grainPitchFromZSemis, &grainPosJitter })
    {
        styleBar(*s);
        addAndMakeVisible(*s);
    }

    grainLevelDb.setNumDecimalPlacesToDisplay(1);
    grainLengthMs.setNumDecimalPlacesToDisplay(0);
    grainsPerImpact.setNumDecimalPlacesToDisplay(0);
    grainPitchSemis.setNumDecimalPlacesToDisplay(2);
    grainPitchJitterSemis.setNumDecimalPlacesToDisplay(2);
    grainPitchFromZSemis.setNumDecimalPlacesToDisplay(2);
    grainPosJitter.setNumDecimalPlacesToDisplay(3);

    grainLevelDbAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "grainLevelDb", grainLevelDb);
    grainLengthMsAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "grainLengthMs", grainLengthMs);
    grainsPerImpactAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "grainsPerImpact", grainsPerImpact);
    grainPitchSemisAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "grainPitchSemis", grainPitchSemis);
    grainPitchJitterSemisAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "grainPitchJitterSemis", grainPitchJitterSemis);
    grainPitchFromZSemisAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "grainPitchFromZSemis", grainPitchFromZSemis);
    grainPosJitterAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "grainPosJitter", grainPosJitter);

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

    quantizeSwingLabel.setText("Swing (%)", juce::dontSendNotification);
    styleSmallLabel(quantizeSwingLabel);
    addAndMakeVisible(quantizeSwingLabel);

    styleBar(quantizeSwing);
    quantizeSwing.setNumDecimalPlacesToDisplay(1);
    addAndMakeVisible(quantizeSwing);
    quantizeSwingAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "quantizeSwing", quantizeSwing);

    auto updateQuantizeEnabled = [this]
    {
        const bool enabled = quantizeEnable.getToggleState();
        const int gridIndex = quantizeGrid.getSelectedItemIndex();
        const bool swingAllowed = enabled && gridIndex != 0 && gridIndex != 2 && gridIndex != 4;

        quantizeGrid.setEnabled(enabled);
        quantizeGridLabel.setEnabled(enabled);
        quantizeMode.setEnabled(enabled);
        quantizeModeLabel.setEnabled(enabled);
        quantizeBpm.setEnabled(enabled);
        quantizeBpmLabel.setEnabled(enabled);
        quantizeSwing.setEnabled(swingAllowed);
        quantizeSwingLabel.setEnabled(swingAllowed);
    };

    quantizeEnable.onClick = updateQuantizeEnabled;
    quantizeGrid.onChange = updateQuantizeEnabled;
    updateQuantizeEnabled();

    // Re-parent UI into tab pages (keeps right panel compact).
    for (auto* c : { static_cast<juce::Component*>(&sceneGroup),
                     static_cast<juce::Component*>(&dampedGroup),
                     static_cast<juce::Component*>(&gravityX),
                     static_cast<juce::Component*>(&gravityY),
                     static_cast<juce::Component*>(&gravityZ),
                     static_cast<juce::Component*>(&restitution),
                     static_cast<juce::Component*>(&friction),
                     static_cast<juce::Component*>(&motionModeLabel),
                     static_cast<juce::Component*>(&motionMode),
                     static_cast<juce::Component*>(&cruiseSpeedLabel),
                     static_cast<juce::Component*>(&cruiseSpeed),
                     static_cast<juce::Component*>(&containerShapeLabel),
                     static_cast<juce::Component*>(&containerShape),
                     static_cast<juce::Component*>(&ballCountLabel),
                     static_cast<juce::Component*>(&ballCount),
                     static_cast<juce::Component*>(&tempoScaleLabel),
                     static_cast<juce::Component*>(&tempoScale),
                     static_cast<juce::Component*>(&impactCooldownLabel),
                     static_cast<juce::Component*>(&impactCooldown),
                     static_cast<juce::Component*>(&gravityXLabel),
                     static_cast<juce::Component*>(&gravityYLabel),
                     static_cast<juce::Component*>(&gravityZLabel),
                     static_cast<juce::Component*>(&restitutionLabel),
                     static_cast<juce::Component*>(&frictionLabel) })
    {
        tabScene.addAndMakeVisible(*c);
    }

    for (auto* c : { static_cast<juce::Component*>(&granularGroup),
                     static_cast<juce::Component*>(&grainLevelLabel),
                     static_cast<juce::Component*>(&grainLevelDb),
                     static_cast<juce::Component*>(&grainLengthLabel),
                     static_cast<juce::Component*>(&grainLengthMs),
                     static_cast<juce::Component*>(&grainsPerImpactLabel),
                     static_cast<juce::Component*>(&grainsPerImpact),
                     static_cast<juce::Component*>(&grainPitchLabel),
                     static_cast<juce::Component*>(&grainPitchSemis),
                     static_cast<juce::Component*>(&grainPitchJitterLabel),
                     static_cast<juce::Component*>(&grainPitchJitterSemis),
                     static_cast<juce::Component*>(&grainPitchFromZLabel),
                     static_cast<juce::Component*>(&grainPitchFromZSemis),
                     static_cast<juce::Component*>(&grainPosJitterLabel),
                     static_cast<juce::Component*>(&grainPosJitter) })
    {
        tabGranular.addAndMakeVisible(*c);
    }

    for (auto* c : { static_cast<juce::Component*>(&quantizeGroup),
                     static_cast<juce::Component*>(&quantizeEnable),
                     static_cast<juce::Component*>(&quantizeGridLabel),
                     static_cast<juce::Component*>(&quantizeGrid),
                     static_cast<juce::Component*>(&quantizeModeLabel),
                     static_cast<juce::Component*>(&quantizeMode),
                     static_cast<juce::Component*>(&quantizeBpmLabel),
                     static_cast<juce::Component*>(&quantizeBpm),
                     static_cast<juce::Component*>(&quantizeSwingLabel),
                     static_cast<juce::Component*>(&quantizeSwing) })
    {
        tabQuantize.addAndMakeVisible(*c);
    }

    // --- FX: Filter ---
    filterGroup.setText("Filter");
    tabFilter.addAndMakeVisible(filterGroup);

    fxFilterEnable.setButtonText("Enabled");
    tabFilter.addAndMakeVisible(fxFilterEnable);
    fxFilterEnableAttach = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "fxFilterEnabled", fxFilterEnable);

    fxFilterTypeLabel.setText("Type", juce::dontSendNotification);
    styleSmallLabel(fxFilterTypeLabel);
    tabFilter.addAndMakeVisible(fxFilterTypeLabel);

    fxFilterType.addItemList(juce::StringArray { "Low-pass", "High-pass" }, 1);
    tabFilter.addAndMakeVisible(fxFilterType);
    fxFilterTypeAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "fxFilterType", fxFilterType);

    fxFilterCutoffLabel.setText("Cutoff", juce::dontSendNotification);
    fxFilterResonanceLabel.setText("Reso", juce::dontSendNotification);
    fxFilterMinLabel.setText("Min Hz", juce::dontSendNotification);
    fxFilterMaxLabel.setText("Max Hz", juce::dontSendNotification);
    fxFilterSpeedLabel.setText("Speed->", juce::dontSendNotification);

    for (auto* l : { &fxFilterCutoffLabel, &fxFilterResonanceLabel, &fxFilterMinLabel, &fxFilterMaxLabel, &fxFilterSpeedLabel })
    {
        styleSmallLabel(*l);
        tabFilter.addAndMakeVisible(*l);
    }

    for (auto* s : { &fxFilterCutoffHz, &fxFilterResonance, &fxFilterCutoffMinHz, &fxFilterCutoffMaxHz, &fxFilterSpeedToCutoff })
    {
        styleBar(*s);
        tabFilter.addAndMakeVisible(*s);
    }

    fxFilterCutoffHz.setNumDecimalPlacesToDisplay(0);
    fxFilterResonance.setNumDecimalPlacesToDisplay(3);
    fxFilterCutoffMinHz.setNumDecimalPlacesToDisplay(0);
    fxFilterCutoffMaxHz.setNumDecimalPlacesToDisplay(0);
    fxFilterSpeedToCutoff.setNumDecimalPlacesToDisplay(3);

    fxFilterCutoffHzAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxFilterCutoffHz", fxFilterCutoffHz);
    fxFilterResonanceAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxFilterResonance", fxFilterResonance);
    fxFilterCutoffMinHzAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxFilterCutoffMinHz", fxFilterCutoffMinHz);
    fxFilterCutoffMaxHzAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxFilterCutoffMaxHz", fxFilterCutoffMaxHz);
    fxFilterSpeedToCutoffAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxFilterSpeedToCutoff", fxFilterSpeedToCutoff);

    auto updateFilterEnabled = [this]
    {
        const bool enabled = fxFilterEnable.getToggleState();
        fxFilterType.setEnabled(enabled);
        fxFilterTypeLabel.setEnabled(enabled);
        for (auto* c : { static_cast<juce::Component*>(&fxFilterCutoffHz),
                         static_cast<juce::Component*>(&fxFilterResonance),
                         static_cast<juce::Component*>(&fxFilterCutoffMinHz),
                         static_cast<juce::Component*>(&fxFilterCutoffMaxHz),
                         static_cast<juce::Component*>(&fxFilterSpeedToCutoff),
                         static_cast<juce::Component*>(&fxFilterCutoffLabel),
                         static_cast<juce::Component*>(&fxFilterResonanceLabel),
                         static_cast<juce::Component*>(&fxFilterMinLabel),
                         static_cast<juce::Component*>(&fxFilterMaxLabel),
                         static_cast<juce::Component*>(&fxFilterSpeedLabel) })
        {
            c->setEnabled(enabled);
        }
    };
    fxFilterEnable.onClick = updateFilterEnabled;
    updateFilterEnabled();

    // --- FX: Distortion ---
    distortionGroup.setText("Distortion");
    tabDistortion.addAndMakeVisible(distortionGroup);

    fxDistEnable.setButtonText("Enabled");
    tabDistortion.addAndMakeVisible(fxDistEnable);
    fxDistEnableAttach = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "fxDistEnabled", fxDistEnable);

    fxDistSourceLabel.setText("Source", juce::dontSendNotification);
    styleSmallLabel(fxDistSourceLabel);
    tabDistortion.addAndMakeVisible(fxDistSourceLabel);
    fxDistModSource.addItemList(juce::StringArray { "Radius", "Pos X", "Pos Y", "Pos Z", "Speed", "Proximity" }, 1);
    tabDistortion.addAndMakeVisible(fxDistModSource);
    fxDistModSourceAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "fxDistModSource", fxDistModSource);

    fxDistDriveLabel.setText("Drive", juce::dontSendNotification);
    fxDistDepthLabel.setText("Pos->Db", juce::dontSendNotification);
    fxDistMixLabel.setText("Mix", juce::dontSendNotification);
    for (auto* l : { &fxDistDriveLabel, &fxDistDepthLabel, &fxDistMixLabel })
    {
        styleSmallLabel(*l);
        tabDistortion.addAndMakeVisible(*l);
    }

    for (auto* s : { &fxDistDriveDb, &fxDistDriveFromPosDb, &fxDistMix })
    {
        styleBar(*s);
        tabDistortion.addAndMakeVisible(*s);
    }

    fxDistDriveDb.setNumDecimalPlacesToDisplay(2);
    fxDistDriveFromPosDb.setNumDecimalPlacesToDisplay(2);
    fxDistMix.setNumDecimalPlacesToDisplay(3);

    fxDistDriveDbAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxDistDriveDb", fxDistDriveDb);
    fxDistDriveFromPosDbAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxDistDriveFromPosDb", fxDistDriveFromPosDb);
    fxDistMixAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxDistMix", fxDistMix);

    auto updateDistEnabled = [this]
    {
        const bool enabled = fxDistEnable.getToggleState();
        for (auto* c : { static_cast<juce::Component*>(&fxDistDriveDb),
                         static_cast<juce::Component*>(&fxDistDriveFromPosDb),
                         static_cast<juce::Component*>(&fxDistModSource),
                         static_cast<juce::Component*>(&fxDistMix),
                         static_cast<juce::Component*>(&fxDistDriveLabel),
                         static_cast<juce::Component*>(&fxDistDepthLabel),
                         static_cast<juce::Component*>(&fxDistSourceLabel),
                         static_cast<juce::Component*>(&fxDistMixLabel) })
        {
            c->setEnabled(enabled);
        }
    };
    fxDistEnable.onClick = updateDistEnabled;
    updateDistEnabled();

    // --- FX: Delay ---
    delayGroup.setText("Delay");
    tabDelay.addAndMakeVisible(delayGroup);

    fxDelayEnable.setButtonText("Enabled");
    tabDelay.addAndMakeVisible(fxDelayEnable);
    fxDelayEnableAttach = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "fxDelayEnabled", fxDelayEnable);

    fxDelaySourceLabel.setText("Source", juce::dontSendNotification);
    styleSmallLabel(fxDelaySourceLabel);
    tabDelay.addAndMakeVisible(fxDelaySourceLabel);
    fxDelayModSource.addItemList(juce::StringArray { "Radius", "Pos X", "Pos Y", "Pos Z", "Speed", "Proximity" }, 1);
    tabDelay.addAndMakeVisible(fxDelayModSource);
    fxDelayModSourceAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "fxDelayModSource", fxDelayModSource);

    fxDelayTimeLabel.setText("Time", juce::dontSendNotification);
    fxDelayDepthLabel.setText("Pos->Ms", juce::dontSendNotification);
    fxDelayFeedbackLabel.setText("Fbk", juce::dontSendNotification);
    fxDelayMixLabel.setText("Mix", juce::dontSendNotification);

    for (auto* l : { &fxDelayTimeLabel, &fxDelayDepthLabel, &fxDelayFeedbackLabel, &fxDelayMixLabel })
    {
        styleSmallLabel(*l);
        tabDelay.addAndMakeVisible(*l);
    }

    for (auto* s : { &fxDelayTimeMs, &fxDelayTimeFromPosMs, &fxDelayFeedback, &fxDelayMix })
    {
        styleBar(*s);
        tabDelay.addAndMakeVisible(*s);
    }

    fxDelayTimeMs.setNumDecimalPlacesToDisplay(1);
    fxDelayTimeFromPosMs.setNumDecimalPlacesToDisplay(1);
    fxDelayFeedback.setNumDecimalPlacesToDisplay(3);
    fxDelayMix.setNumDecimalPlacesToDisplay(3);

    fxDelayTimeMsAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxDelayTimeMs", fxDelayTimeMs);
    fxDelayTimeFromPosMsAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxDelayTimeFromPosMs", fxDelayTimeFromPosMs);
    fxDelayFeedbackAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxDelayFeedback", fxDelayFeedback);
    fxDelayMixAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxDelayMix", fxDelayMix);

    auto updateDelayEnabled = [this]
    {
        const bool enabled = fxDelayEnable.getToggleState();
        for (auto* c : { static_cast<juce::Component*>(&fxDelayTimeMs),
                         static_cast<juce::Component*>(&fxDelayTimeFromPosMs),
                         static_cast<juce::Component*>(&fxDelayModSource),
                         static_cast<juce::Component*>(&fxDelayFeedback),
                         static_cast<juce::Component*>(&fxDelayMix),
                         static_cast<juce::Component*>(&fxDelayTimeLabel),
                         static_cast<juce::Component*>(&fxDelayDepthLabel),
                         static_cast<juce::Component*>(&fxDelaySourceLabel),
                         static_cast<juce::Component*>(&fxDelayFeedbackLabel),
                         static_cast<juce::Component*>(&fxDelayMixLabel) })
        {
            c->setEnabled(enabled);
        }
    };
    fxDelayEnable.onClick = updateDelayEnabled;
    updateDelayEnabled();

    // --- FX: Reverb ---
    reverbGroup.setText("Reverb");
    tabReverb.addAndMakeVisible(reverbGroup);

    fxReverbEnable.setButtonText("Enabled");
    tabReverb.addAndMakeVisible(fxReverbEnable);
    fxReverbEnableAttach = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "fxReverbEnabled", fxReverbEnable);

    fxReverbSourceLabel.setText("Source", juce::dontSendNotification);
    styleSmallLabel(fxReverbSourceLabel);
    tabReverb.addAndMakeVisible(fxReverbSourceLabel);
    fxReverbModSource.addItemList(juce::StringArray { "Radius", "Pos X", "Pos Y", "Pos Z", "Speed", "Proximity" }, 1);
    tabReverb.addAndMakeVisible(fxReverbModSource);
    fxReverbModSourceAttach = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "fxReverbModSource", fxReverbModSource);

    fxReverbMixLabel.setText("Mix", juce::dontSendNotification);
    fxReverbDepthLabel.setText("Pos->", juce::dontSendNotification);
    fxReverbRoomLabel.setText("Room", juce::dontSendNotification);
    fxReverbDampingLabel.setText("Damp", juce::dontSendNotification);
    fxReverbWidthLabel.setText("Width", juce::dontSendNotification);

    for (auto* l : { &fxReverbMixLabel, &fxReverbDepthLabel, &fxReverbRoomLabel, &fxReverbDampingLabel, &fxReverbWidthLabel })
    {
        styleSmallLabel(*l);
        tabReverb.addAndMakeVisible(*l);
    }

    for (auto* s : { &fxReverbMix, &fxReverbMixFromPos, &fxReverbRoomSize, &fxReverbDamping, &fxReverbWidth })
    {
        styleBar(*s);
        tabReverb.addAndMakeVisible(*s);
    }

    fxReverbMix.setNumDecimalPlacesToDisplay(3);
    fxReverbMixFromPos.setNumDecimalPlacesToDisplay(3);
    fxReverbRoomSize.setNumDecimalPlacesToDisplay(3);
    fxReverbDamping.setNumDecimalPlacesToDisplay(3);
    fxReverbWidth.setNumDecimalPlacesToDisplay(3);

    fxReverbMixAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxReverbMix", fxReverbMix);
    fxReverbMixFromPosAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxReverbMixFromPos", fxReverbMixFromPos);
    fxReverbRoomSizeAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxReverbRoomSize", fxReverbRoomSize);
    fxReverbDampingAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxReverbDamping", fxReverbDamping);
    fxReverbWidthAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, "fxReverbWidth", fxReverbWidth);

    auto updateReverbEnabled = [this]
    {
        const bool enabled = fxReverbEnable.getToggleState();
        for (auto* c : { static_cast<juce::Component*>(&fxReverbMix),
                         static_cast<juce::Component*>(&fxReverbMixFromPos),
                         static_cast<juce::Component*>(&fxReverbModSource),
                         static_cast<juce::Component*>(&fxReverbRoomSize),
                         static_cast<juce::Component*>(&fxReverbDamping),
                         static_cast<juce::Component*>(&fxReverbWidth),
                         static_cast<juce::Component*>(&fxReverbMixLabel),
                         static_cast<juce::Component*>(&fxReverbDepthLabel),
                         static_cast<juce::Component*>(&fxReverbSourceLabel),
                         static_cast<juce::Component*>(&fxReverbRoomLabel),
                         static_cast<juce::Component*>(&fxReverbDampingLabel),
                         static_cast<juce::Component*>(&fxReverbWidthLabel) })
        {
            c->setEnabled(enabled);
        }
    };
    fxReverbEnable.onClick = updateReverbEnabled;
    updateReverbEnabled();

    rightTabs.setCurrentTabIndex(0);
    resized();
}

void KineticFluxAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF0B0D11));
}

void KineticFluxAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(12);

    auto right = area.removeFromRight(420);
    area.removeFromRight(12);
    sceneView.setBounds(area);

    rightTabs.setBounds(right);

    const bool isConstant = motionMode.getSelectedItemIndex() == 1;
    const int gap = 8;
    const int rowH = 24;
    const int rowGap = 6;

    auto layoutCell = [](juce::Rectangle<int> cell, juce::Label& label, juce::Component& comp)
    {
        auto l = cell.removeFromLeft(72);
        label.setBounds(l);
        comp.setBounds(cell);
    };

    auto layoutTwoUpRow = [&](juce::Rectangle<int> row, juce::Label& l1, juce::Component& c1, juce::Label& l2, juce::Component& c2)
    {
        auto left = row.removeFromLeft(row.getWidth() / 2).reduced(2, 0);
        auto rightCell = row.reduced(2, 0);
        layoutCell(left, l1, c1);
        layoutCell(rightCell, l2, c2);
    };

    // Scene tab
    {
        auto panel = tabScene.getLocalBounds().reduced(12);
        auto takeGroup = [&](int height)
        {
            auto r = panel.removeFromTop(height);
            panel.removeFromTop(gap);
            return r;
        };

        auto sceneArea = takeGroup(140);
        sceneGroup.setBounds(sceneArea);
        auto sceneContent = sceneArea.reduced(14, 18);

        layoutTwoUpRow(sceneContent.removeFromTop(rowH), motionModeLabel, motionMode, containerShapeLabel, containerShape);
        sceneContent.removeFromTop(rowGap);
        layoutTwoUpRow(sceneContent.removeFromTop(rowH), cruiseSpeedLabel, cruiseSpeed, ballCountLabel, ballCount);
        sceneContent.removeFromTop(rowGap);
        layoutTwoUpRow(sceneContent.removeFromTop(rowH), tempoScaleLabel, tempoScale, impactCooldownLabel, impactCooldown);

        if (!isConstant)
        {
            auto dampedArea = takeGroup(120);
            dampedGroup.setBounds(dampedArea);

            auto dampedContent = dampedArea.reduced(14, 18);
            layoutTwoUpRow(dampedContent.removeFromTop(rowH), gravityXLabel, gravityX, gravityYLabel, gravityY);
            dampedContent.removeFromTop(rowGap);
            layoutTwoUpRow(dampedContent.removeFromTop(rowH), gravityZLabel, gravityZ, restitutionLabel, restitution);
            dampedContent.removeFromTop(rowGap);

            auto lastRow = dampedContent.removeFromTop(rowH);
            auto leftCell = lastRow.removeFromLeft(lastRow.getWidth() / 2).reduced(2, 0);
            layoutCell(leftCell, frictionLabel, friction);
        }
        else
        {
            dampedGroup.setBounds(0, 0, 0, 0);
        }
    }

    // Granular tab
    {
        auto panel = tabGranular.getLocalBounds().reduced(12);
        granularGroup.setBounds(panel);

        auto gr = panel.reduced(14, 18);
        layoutTwoUpRow(gr.removeFromTop(rowH), grainLevelLabel, grainLevelDb, grainLengthLabel, grainLengthMs);
        gr.removeFromTop(rowGap);
        layoutTwoUpRow(gr.removeFromTop(rowH), grainsPerImpactLabel, grainsPerImpact, grainPitchLabel, grainPitchSemis);
        gr.removeFromTop(rowGap);
        layoutTwoUpRow(gr.removeFromTop(rowH), grainPitchJitterLabel, grainPitchJitterSemis, grainPosJitterLabel, grainPosJitter);
        gr.removeFromTop(rowGap);

        auto lastRow = gr.removeFromTop(rowH);
        auto leftCell = lastRow.removeFromLeft(lastRow.getWidth() / 2).reduced(2, 0);
        layoutCell(leftCell, grainPitchFromZLabel, grainPitchFromZSemis);
    }

    // Quantize tab
    {
        auto panel = tabQuantize.getLocalBounds().reduced(12);
        quantizeGroup.setBounds(panel);

        auto quant = panel.reduced(14, 18);
        auto row1 = quant.removeFromTop(22);
        quantizeEnable.setBounds(row1.removeFromLeft(110));

        auto gridArea = row1.removeFromLeft(row1.getWidth() / 2);
        quantizeGridLabel.setBounds(gridArea.removeFromLeft(80));
        quantizeGrid.setBounds(gridArea);

        auto modeArea = row1;
        quantizeModeLabel.setBounds(modeArea.removeFromLeft(80));
        quantizeMode.setBounds(modeArea);

        quant.removeFromTop(6);
        auto row2 = quant.removeFromTop(22);
        quantizeBpmLabel.setBounds(row2.removeFromLeft(80));
        quantizeBpm.setBounds(row2);

        quant.removeFromTop(6);
        auto row3 = quant.removeFromTop(22);
        quantizeSwingLabel.setBounds(row3.removeFromLeft(80));
        quantizeSwing.setBounds(row3);
    }

    // Filter tab
    {
        auto panel = tabFilter.getLocalBounds().reduced(12);
        filterGroup.setBounds(panel);

        auto c = panel.reduced(14, 18);
        auto row1 = c.removeFromTop(22);
        fxFilterEnable.setBounds(row1.removeFromLeft(110));
        fxFilterTypeLabel.setBounds(row1.removeFromLeft(60));
        fxFilterType.setBounds(row1);

        c.removeFromTop(8);
        layoutTwoUpRow(c.removeFromTop(rowH), fxFilterCutoffLabel, fxFilterCutoffHz, fxFilterResonanceLabel, fxFilterResonance);
        c.removeFromTop(rowGap);
        layoutTwoUpRow(c.removeFromTop(rowH), fxFilterMinLabel, fxFilterCutoffMinHz, fxFilterMaxLabel, fxFilterCutoffMaxHz);
        c.removeFromTop(rowGap);
        layoutCell(c.removeFromTop(rowH), fxFilterSpeedLabel, fxFilterSpeedToCutoff);
    }

    // Distortion tab
    {
        auto panel = tabDistortion.getLocalBounds().reduced(12);
        distortionGroup.setBounds(panel);

        auto c = panel.reduced(14, 18);
        auto row1 = c.removeFromTop(22);
        fxDistEnable.setBounds(row1.removeFromLeft(110));
        fxDistSourceLabel.setBounds(row1.removeFromLeft(60));
        fxDistModSource.setBounds(row1);

        c.removeFromTop(8);
        layoutTwoUpRow(c.removeFromTop(rowH), fxDistDriveLabel, fxDistDriveDb, fxDistDepthLabel, fxDistDriveFromPosDb);
        c.removeFromTop(rowGap);
        layoutCell(c.removeFromTop(rowH), fxDistMixLabel, fxDistMix);
    }

    // Delay tab
    {
        auto panel = tabDelay.getLocalBounds().reduced(12);
        delayGroup.setBounds(panel);

        auto c = panel.reduced(14, 18);
        auto row1 = c.removeFromTop(22);
        fxDelayEnable.setBounds(row1.removeFromLeft(110));
        fxDelaySourceLabel.setBounds(row1.removeFromLeft(60));
        fxDelayModSource.setBounds(row1);

        c.removeFromTop(8);
        layoutTwoUpRow(c.removeFromTop(rowH), fxDelayTimeLabel, fxDelayTimeMs, fxDelayDepthLabel, fxDelayTimeFromPosMs);
        c.removeFromTop(rowGap);
        layoutTwoUpRow(c.removeFromTop(rowH), fxDelayFeedbackLabel, fxDelayFeedback, fxDelayMixLabel, fxDelayMix);
    }

    // Reverb tab
    {
        auto panel = tabReverb.getLocalBounds().reduced(12);
        reverbGroup.setBounds(panel);

        auto c = panel.reduced(14, 18);
        auto row1 = c.removeFromTop(22);
        fxReverbEnable.setBounds(row1.removeFromLeft(110));
        fxReverbSourceLabel.setBounds(row1.removeFromLeft(60));
        fxReverbModSource.setBounds(row1);

        c.removeFromTop(8);
        layoutTwoUpRow(c.removeFromTop(rowH), fxReverbMixLabel, fxReverbMix, fxReverbDepthLabel, fxReverbMixFromPos);
        c.removeFromTop(rowGap);
        layoutTwoUpRow(c.removeFromTop(rowH), fxReverbRoomLabel, fxReverbRoomSize, fxReverbDampingLabel, fxReverbDamping);
        c.removeFromTop(rowGap);
        layoutCell(c.removeFromTop(rowH), fxReverbWidthLabel, fxReverbWidth);
    }
}
