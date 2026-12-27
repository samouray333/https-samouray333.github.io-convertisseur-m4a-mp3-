#pragma once
#include "Presets.h"
#include "SpectrumDisplay.h"

class DynamicNotchEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DynamicNotchEditor (DynamicNotchProcessor&);
    ~DynamicNotchEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    struct Group { juce::String title; std::vector<int> knobs; juce::Rectangle<int> bounds; };

    void timerCallback() override;
    void chooseMode();
    void showPresets();
    void savePreset();
    void toggleAB();

    theme::Look look;
    DynamicNotchProcessor& proc;
    SpectrumDisplay display;
    std::array<Knob, 12> knobs;
    std::array<Group, 3> groups;
    juce::ToggleButton enable { "Enable" };
    juce::ComboBox mode;
    juce::TextButton presetButton { theme::fr ("Préréglages") }, abButton { "A" },
                     undoButton { theme::fr ("↶") }, redoButton { theme::fr ("↷") }, freezeButton { "Figer" },
                     deltaButton { theme::fr ("Écouter le retiré") }, linkButton { theme::fr ("Stéréo liée") };
    presets::Values otherSlot;          // réglages de l'emplacement A ou B non affiché
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachment, deltaAttachment, linkAttachment;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicNotchEditor)
};
