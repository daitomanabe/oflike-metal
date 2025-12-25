#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"

class SceneView final : public juce::Component, private juce::Timer
{
public:
    explicit SceneView(KineticFluxAudioProcessor& processor);
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    KineticFluxAudioProcessor& audioProcessor;
};

class KineticFluxAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit KineticFluxAudioProcessorEditor(KineticFluxAudioProcessor&);
    ~KineticFluxAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    KineticFluxAudioProcessor& audioProcessor;

    SceneView sceneView;

    juce::Slider gravityX;
    juce::Slider gravityY;
    juce::Slider gravityZ;
    juce::Slider restitution;
    juce::Slider friction;
    juce::Label motionModeLabel;
    juce::ComboBox motionMode;
    juce::Label cruiseSpeedLabel;
    juce::Slider cruiseSpeed;
    juce::Label containerShapeLabel;
    juce::ComboBox containerShape;
    juce::Slider tempoScale;
    juce::Slider ballCount;

    juce::Label driverModeLabel;
    juce::ComboBox driverMode;
    juce::Label selectedBallLabel;
    juce::ComboBox selectedBall;

    juce::Slider baseFreq;
    juce::Slider resonance;
    juce::Slider cutoffMin;
    juce::Slider cutoffMax;
    juce::Slider droneLevel;
    juce::Slider impactLevel;
    juce::Slider proximityMax;
    juce::Slider impactCooldown;

    juce::GroupComponent midiGroup;
    std::array<juce::Label, PhysicsEngine::maxBalls> midiNoteLabels;
    std::array<juce::Slider, PhysicsEngine::maxBalls> midiNote;

    juce::GroupComponent quantizeGroup;
    juce::ToggleButton quantizeEnable;
    juce::Label quantizeGridLabel;
    juce::ComboBox quantizeGrid;
    juce::Label quantizeModeLabel;
    juce::ComboBox quantizeMode;
    juce::Label quantizeBpmLabel;
    juce::Slider quantizeBpm;

    juce::GroupComponent midiCcGroup;
    juce::ToggleButton midiCcEnable;
    juce::Label midiCcChannelLabel;
    juce::Slider midiCcChannel;
    juce::Label midiCcBaseLabel;
    juce::Slider midiCcBase;
    juce::Label midiCcMappingLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> gravityXAttach;
    std::unique_ptr<SliderAttachment> gravityYAttach;
    std::unique_ptr<SliderAttachment> gravityZAttach;
    std::unique_ptr<SliderAttachment> restitutionAttach;
    std::unique_ptr<SliderAttachment> frictionAttach;
    std::unique_ptr<ComboBoxAttachment> motionModeAttach;
    std::unique_ptr<SliderAttachment> cruiseSpeedAttach;
    std::unique_ptr<ComboBoxAttachment> containerShapeAttach;
    std::unique_ptr<SliderAttachment> tempoScaleAttach;
    std::unique_ptr<SliderAttachment> ballCountAttach;
    std::unique_ptr<ComboBoxAttachment> driverModeAttach;
    std::unique_ptr<ComboBoxAttachment> selectedBallAttach;
    std::unique_ptr<SliderAttachment> baseFreqAttach;
    std::unique_ptr<SliderAttachment> resonanceAttach;
    std::unique_ptr<SliderAttachment> cutoffMinAttach;
    std::unique_ptr<SliderAttachment> cutoffMaxAttach;
    std::unique_ptr<SliderAttachment> droneLevelAttach;
    std::unique_ptr<SliderAttachment> impactLevelAttach;
    std::unique_ptr<SliderAttachment> proximityMaxAttach;
    std::unique_ptr<SliderAttachment> impactCooldownAttach;

    std::array<std::unique_ptr<SliderAttachment>, PhysicsEngine::maxBalls> midiNoteAttach;
    std::unique_ptr<ButtonAttachment> quantizeEnableAttach;
    std::unique_ptr<ComboBoxAttachment> quantizeGridAttach;
    std::unique_ptr<ComboBoxAttachment> quantizeModeAttach;
    std::unique_ptr<SliderAttachment> quantizeBpmAttach;
    std::unique_ptr<ButtonAttachment> midiCcEnableAttach;
    std::unique_ptr<SliderAttachment> midiCcChannelAttach;
    std::unique_ptr<SliderAttachment> midiCcBaseAttach;

    juce::GroupComponent modGroup;
    juce::Label modHeaderRoute;
    juce::Label modHeaderSource;
    juce::Label modHeaderTarget;
    juce::Label modHeaderAmount;
    juce::Label modHeaderLag;

    std::array<juce::Label, KineticFluxMod::numRoutes> routeLabels;
    std::array<juce::ComboBox, KineticFluxMod::numRoutes> routeSource;
    std::array<juce::ComboBox, KineticFluxMod::numRoutes> routeTarget;
    std::array<juce::Slider, KineticFluxMod::numRoutes> routeAmount;
    std::array<juce::Slider, KineticFluxMod::numRoutes> routeLag;

    std::array<std::unique_ptr<ComboBoxAttachment>, KineticFluxMod::numRoutes> routeSourceAttach;
    std::array<std::unique_ptr<ComboBoxAttachment>, KineticFluxMod::numRoutes> routeTargetAttach;
    std::array<std::unique_ptr<SliderAttachment>, KineticFluxMod::numRoutes> routeAmountAttach;
    std::array<std::unique_ptr<SliderAttachment>, KineticFluxMod::numRoutes> routeLagAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KineticFluxAudioProcessorEditor)
};
