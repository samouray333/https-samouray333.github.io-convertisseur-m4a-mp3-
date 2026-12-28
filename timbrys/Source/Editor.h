#pragma once
#include "Processor.h"

namespace ui
{
const juce::Colour bg { 0xff0f1618 }, panel { 0xff182226 }, well { 0xff0b1113 }, line { 0xff2a383d }, text { 0xffeaf1ef }, soft { 0xff93a5a8 },
                   coral { 0xffff7d5c }, mint { 0xff55d6b4 }, gold { 0xfff3c251 }, sky { 0xff7fb4ff };
juce::Font font (float size, int weight = 0); // 0 texte, 1 gras, 2 condensé

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (14, 1); }
    juce::Font getPopupMenuFont() override { return font (15); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
};

using APVTS = juce::AudioProcessorValueTreeState;

struct Knob : juce::Component
{
    Knob (TimbrysProcessor&, P::Id, const char* label, juce::Colour, const char* tip);
    void resized() override; void paint (juce::Graphics&) override;
    juce::Slider s; juce::String label; std::unique_ptr<APVTS::SliderAttachment> att;
};
struct Choice : juce::ComboBox { Choice (TimbrysProcessor&, P::Id, const char* tip); std::unique_ptr<APVTS::ComboBoxAttachment> att; };
struct Toggle : juce::TextButton { Toggle (TimbrysProcessor&, const char* id, const char* text, juce::Colour, const char* tip); std::unique_ptr<APVTS::ButtonAttachment> att; };
struct Power : juce::Button { Power (TimbrysProcessor&, P::Id, juce::Colour, const char* name); void paintButton (juce::Graphics&, bool, bool) override; std::unique_ptr<APVTS::ButtonAttachment> att; juce::Colour col; };

struct Panel : juce::Component
{
    Panel (const char* t, juce::Colour c) : title (U (t)), col (c) { setInterceptsMouseClicks (false, true); }
    void paint (juce::Graphics&) override; juce::String title; juce::Colour col; std::unique_ptr<Power> power; void setPower (TimbrysProcessor&, P::Id); void resized() override; void dim();
};

struct EqView : juce::Component, juce::SettableTooltipClient
{
    explicit EqView (TimbrysProcessor&); void tick(); void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hot = -1; }
    float xOf (float hz) const, hzOf (float) const, yOf (float db) const, dbOf (float) const; juce::Point<float> node (int) const; int hit (juce::Point<float>) const;
    TimbrysProcessor& p; int hot = -1, drag = -1;
    static constexpr int order = 12, N = 1 << order; juce::dsp::FFT fft { order }; juce::dsp::WindowingFunction<float> win { N, juce::dsp::WindowingFunction<float>::hann };
    struct Trace { std::vector<float> ring = std::vector<float> (N), mag = std::vector<float> (N / 2, -100.0f); int w = 0; } tr[2]; std::vector<float> tmp = std::vector<float> (N * 2);
};
struct CompView : juce::Component { explicit CompView (TimbrysProcessor& q) : p (q) { setInterceptsMouseClicks (false, false); } void tick (float level); void paint (juce::Graphics&) override; TimbrysProcessor& p; std::array<float, 150> lv {}, gr {}; int w = 0; float shown = 0; };
struct NoteView : juce::Component { explicit NoteView (TimbrysProcessor& q) : p (q) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; TimbrysProcessor& p; };
struct Meter : juce::Component { Meter() { setInterceptsMouseClicks (false, false); } void push (float peak); void paint (juce::Graphics&) override; float v = -80, hold = -80; int age = 0; };

// Vue simple : tous les presets sous les yeux et sept gros boutons
struct SimpleView : juce::Component
{
    explicit SimpleView (TimbrysProcessor&); void paint (juce::Graphics&) override; void refresh();
    struct Item : juce::Button { Item (const juce::String& n) : Button (n) {} void paintButton (juce::Graphics&, bool, bool) override; };
    TimbrysProcessor& p; std::vector<std::unique_ptr<juce::Component>> own; std::vector<Item*> items; NoteView nv; CompView cv;
    std::vector<std::pair<Knob*, P::Id>> knobs; juce::StringArray groups;
};

struct Main : juce::Component, juce::Timer
{
    explicit Main (TimbrysProcessor&); ~Main() override; void paint (juce::Graphics&) override; void resized() override; void timerCallback() override; void presetMenu(); void save(); void refresh();
    template <class T, class... A> T& add (juce::Component& parent, A&&... a) { auto o = std::make_unique<T> (p, std::forward<A> (a)...); auto& r = *o; parent.addAndMakeVisible (r); own.push_back (std::move (o)); return r; }
    TimbrysProcessor& p; std::vector<std::unique_ptr<juce::Component>> own;
    Panel tune, eq, comp, clean, colour, rev, dly, fx, harm, opt; EqView eqv; CompView cv; NoteView nv; Meter mi, mo; SimpleView simple;
    juce::TextButton prev, next, preset, saveB, undoB, redoB, ab, autoB, viewB; bool isSimple = true; void showView(); juce::Component* dlyMs = nullptr; juce::Component* dlyDiv = nullptr;
    std::unique_ptr<juce::AlertWindow> dialog; std::unique_ptr<juce::FileChooser> chooser; int msgAge = 1000; juce::String lastMsg;
};
}

class TimbrysEditor : public juce::AudioProcessorEditor
{
public:
    explicit TimbrysEditor (TimbrysProcessor&); ~TimbrysEditor() override; void resized() override; void paint (juce::Graphics& g) override { g.fillAll (ui::bg); }
private:
    ui::Look look; ui::Main main; juce::TooltipWindow tips { this, 600 };
};
