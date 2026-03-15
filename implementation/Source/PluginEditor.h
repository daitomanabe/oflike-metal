#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"

class SceneView final : public juce::Component, private juce::Timer
    , public juce::FileDragAndDropTarget
{
public:
    explicit SceneView(KineticFluxAudioProcessor& processor);
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    void timerCallback() override;

    KineticFluxAudioProcessor& audioProcessor;
    bool isDragOver = false;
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

    juce::TabbedComponent rightTabs;
    juce::Component tabScene;
    juce::Component tabGranular;
    juce::Component tabQuantize;
    juce::Component tabFilter;
    juce::Component tabDistortion;
    juce::Component tabDelay;
    juce::Component tabReverb;

    juce::GroupComponent sceneGroup;
    juce::GroupComponent dampedGroup;

    juce::Slider gravityX;
    juce::Slider gravityY;
    juce::Slider gravityZ;
    juce::Slider restitution;
    juce::Slider friction;
    juce::Label gravityXLabel;
    juce::Label gravityYLabel;
    juce::Label gravityZLabel;
    juce::Label restitutionLabel;
    juce::Label frictionLabel;
    juce::Label motionModeLabel;
    juce::ComboBox motionMode;
    juce::Label cruiseSpeedLabel;
    juce::Slider cruiseSpeed;
    juce::Label containerShapeLabel;
    juce::ComboBox containerShape;
    juce::Slider tempoScale;
    juce::Slider ballCount;
    juce::Slider proximityMax;
    juce::Slider impactCooldown;
    juce::Label ballCountLabel;
    juce::Label tempoScaleLabel;
    juce::Label impactCooldownLabel;

    juce::GroupComponent granularGroup;
    juce::Label grainLevelLabel;
    juce::Slider grainLevelDb;
    juce::Label grainLengthLabel;
    juce::Slider grainLengthMs;
    juce::Label grainsPerImpactLabel;
    juce::Slider grainsPerImpact;
    juce::Label grainPitchLabel;
    juce::Slider grainPitchSemis;
    juce::Label grainPitchJitterLabel;
    juce::Slider grainPitchJitterSemis;
    juce::Label grainPitchFromZLabel;
    juce::Slider grainPitchFromZSemis;
    juce::Label grainPosJitterLabel;
    juce::Slider grainPosJitter;

    juce::GroupComponent quantizeGroup;
    juce::ToggleButton quantizeEnable;
    juce::Label quantizeGridLabel;
    juce::ComboBox quantizeGrid;
    juce::Label quantizeModeLabel;
    juce::ComboBox quantizeMode;
    juce::Label quantizeBpmLabel;
    juce::Slider quantizeBpm;
    juce::Label quantizeSwingLabel;
    juce::Slider quantizeSwing;

    juce::GroupComponent filterGroup;
    juce::ToggleButton fxFilterEnable;
    juce::Label fxFilterTypeLabel;
    juce::ComboBox fxFilterType;
    juce::Label fxFilterCutoffLabel;
    juce::Slider fxFilterCutoffHz;
    juce::Label fxFilterResonanceLabel;
    juce::Slider fxFilterResonance;
    juce::Label fxFilterMinLabel;
    juce::Slider fxFilterCutoffMinHz;
    juce::Label fxFilterMaxLabel;
    juce::Slider fxFilterCutoffMaxHz;
    juce::Label fxFilterSpeedLabel;
    juce::Slider fxFilterSpeedToCutoff;

    juce::GroupComponent distortionGroup;
    juce::ToggleButton fxDistEnable;
    juce::Label fxDistDriveLabel;
    juce::Slider fxDistDriveDb;
    juce::Label fxDistDepthLabel;
    juce::Slider fxDistDriveFromPosDb;
    juce::Label fxDistSourceLabel;
    juce::ComboBox fxDistModSource;
    juce::Label fxDistMixLabel;
    juce::Slider fxDistMix;

    juce::GroupComponent delayGroup;
    juce::ToggleButton fxDelayEnable;
    juce::Label fxDelayTimeLabel;
    juce::Slider fxDelayTimeMs;
    juce::Label fxDelayDepthLabel;
    juce::Slider fxDelayTimeFromPosMs;
    juce::Label fxDelaySourceLabel;
    juce::ComboBox fxDelayModSource;
    juce::Label fxDelayFeedbackLabel;
    juce::Slider fxDelayFeedback;
    juce::Label fxDelayMixLabel;
    juce::Slider fxDelayMix;

    juce::GroupComponent reverbGroup;
    juce::ToggleButton fxReverbEnable;
    juce::Label fxReverbMixLabel;
    juce::Slider fxReverbMix;
    juce::Label fxReverbDepthLabel;
    juce::Slider fxReverbMixFromPos;
    juce::Label fxReverbSourceLabel;
    juce::ComboBox fxReverbModSource;
    juce::Label fxReverbRoomLabel;
    juce::Slider fxReverbRoomSize;
    juce::Label fxReverbDampingLabel;
    juce::Slider fxReverbDamping;
    juce::Label fxReverbWidthLabel;
    juce::Slider fxReverbWidth;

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
    std::unique_ptr<SliderAttachment> proximityMaxAttach;
    std::unique_ptr<SliderAttachment> impactCooldownAttach;

    std::unique_ptr<SliderAttachment> grainLevelDbAttach;
    std::unique_ptr<SliderAttachment> grainLengthMsAttach;
    std::unique_ptr<SliderAttachment> grainsPerImpactAttach;
    std::unique_ptr<SliderAttachment> grainPitchSemisAttach;
    std::unique_ptr<SliderAttachment> grainPitchJitterSemisAttach;
    std::unique_ptr<SliderAttachment> grainPitchFromZSemisAttach;
    std::unique_ptr<SliderAttachment> grainPosJitterAttach;

    std::unique_ptr<ButtonAttachment> quantizeEnableAttach;
    std::unique_ptr<ComboBoxAttachment> quantizeGridAttach;
    std::unique_ptr<ComboBoxAttachment> quantizeModeAttach;
    std::unique_ptr<SliderAttachment> quantizeBpmAttach;
    std::unique_ptr<SliderAttachment> quantizeSwingAttach;

    std::unique_ptr<ButtonAttachment> fxFilterEnableAttach;
    std::unique_ptr<ComboBoxAttachment> fxFilterTypeAttach;
    std::unique_ptr<SliderAttachment> fxFilterCutoffHzAttach;
    std::unique_ptr<SliderAttachment> fxFilterResonanceAttach;
    std::unique_ptr<SliderAttachment> fxFilterCutoffMinHzAttach;
    std::unique_ptr<SliderAttachment> fxFilterCutoffMaxHzAttach;
    std::unique_ptr<SliderAttachment> fxFilterSpeedToCutoffAttach;

    std::unique_ptr<ButtonAttachment> fxDistEnableAttach;
    std::unique_ptr<SliderAttachment> fxDistDriveDbAttach;
    std::unique_ptr<SliderAttachment> fxDistDriveFromPosDbAttach;
    std::unique_ptr<ComboBoxAttachment> fxDistModSourceAttach;
    std::unique_ptr<SliderAttachment> fxDistMixAttach;

    std::unique_ptr<ButtonAttachment> fxDelayEnableAttach;
    std::unique_ptr<SliderAttachment> fxDelayTimeMsAttach;
    std::unique_ptr<SliderAttachment> fxDelayTimeFromPosMsAttach;
    std::unique_ptr<ComboBoxAttachment> fxDelayModSourceAttach;
    std::unique_ptr<SliderAttachment> fxDelayFeedbackAttach;
    std::unique_ptr<SliderAttachment> fxDelayMixAttach;

    std::unique_ptr<ButtonAttachment> fxReverbEnableAttach;
    std::unique_ptr<SliderAttachment> fxReverbMixAttach;
    std::unique_ptr<SliderAttachment> fxReverbMixFromPosAttach;
    std::unique_ptr<ComboBoxAttachment> fxReverbModSourceAttach;
    std::unique_ptr<SliderAttachment> fxReverbRoomSizeAttach;
    std::unique_ptr<SliderAttachment> fxReverbDampingAttach;
    std::unique_ptr<SliderAttachment> fxReverbWidthAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KineticFluxAudioProcessorEditor)
};
