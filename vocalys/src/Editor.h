#pragma once
#include "Plugin.h"

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (15.0f)); }
};

struct Knob : juce::Component
{
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& title, const juce::String& unit);
    void resized() override; void paint (juce::Graphics&) override;
    juce::Slider slider; juce::String title;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Rangée des 12 effets : clic = ouvrir, voyant = allumer, glisser = déplacer
struct Chain : juce::Component, juce::SettableTooltipClient
{
    explicit Chain (VocalysProcessor& v) : p (v) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    juce::Rectangle<int> card (int slot) const;
    int slotAt (juce::Point<int>) const;
    VocalysProcessor& p; int selected = vq::Tune, dragged = -1; bool moving = false; juce::Point<int> mouse; std::function<void()> onSelect;
};

struct Meter : juce::Component { void paint (juce::Graphics&) override; float level = 0; void feed (float peak); };

struct Report : juce::Component
{
    explicit Report (VocalysProcessor&);
    void show (std::vector<vq::Suggestion>); void paint (juce::Graphics&) override; void resized() override;
    void apply (int);
    VocalysProcessor& p; std::vector<vq::Suggestion> items; std::vector<bool> applied; juce::OwnedArray<juce::TextButton> buttons; juce::TextButton all, close;
};

class VocalysEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalysEditor (VocalysProcessor&);
    ~VocalysEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void setAdvanced (bool);
    void select (int module);
    Report report;
private:
    struct Body : juce::Component { VocalysEditor& e; explicit Body (VocalysEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.draw (g); } };
    void timerCallback() override; void draw (juce::Graphics&); void layoutBody(); void presetMenu(); void savePreset(); void step (int); void buildKnobs();
    VocalysProcessor& p; Look look; Body body; Chain chain; Meter in, out;
    juce::TextButton preset, prev, next, save, simple, advanced, analyse, keyAuto, relisten, live, listen, bypass, moduleOn;
    juce::ComboBox key, scale; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAtts; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> moduleAtt;
    juce::OwnedArray<Knob> knobs, easy; Knob inKnob, outKnob; bool isAdvanced = false; int factory = 0; std::unique_ptr<juce::AlertWindow> dialog; juce::TooltipWindow tips { this, 500 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalysEditor)
};
