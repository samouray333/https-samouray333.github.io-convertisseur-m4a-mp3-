#include "Editor.h"
#include <BinaryData.h>
using namespace juce;

namespace ui
{
constexpr int W = 1180, H = 808;
Font font (float size, int weight)
{
    static Typeface::Ptr t[] = { Typeface::createSystemTypefaceFor (BinaryData::BarlowMedium_ttf, BinaryData::BarlowMedium_ttfSize), Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiBold_ttf, BinaryData::BarlowSemiBold_ttfSize), Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize) };
    return Font (FontOptions (t[weight]).withHeight (size));
}

Look::Look()
{
    setColour (PopupMenu::backgroundColourId, Colour (0xff1e2a2f)); setColour (PopupMenu::textColourId, text); setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff33454b)); setColour (PopupMenu::highlightedTextColourId, text); setColour (PopupMenu::headerTextColourId, soft);
    setColour (ComboBox::textColourId, text); setColour (Slider::textBoxTextColourId, text); setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, well); setColour (TextEditor::textColourId, text); setColour (TextEditor::highlightColourId, coral.withAlpha (0.4f)); setColour (CaretComponent::caretColourId, coral);
    setColour (AlertWindow::backgroundColourId, panel); setColour (AlertWindow::textColourId, text); setColour (AlertWindow::outlineColourId, line);
    setDefaultSansSerifTypeface (font (14).getTypefacePtr());
}
void Look::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const auto r = Rectangle<int> (x, y, w, h).toFloat(); const auto c = r.getCentre(); const float R = jmin (r.getWidth(), r.getHeight()) * 0.5f - 2, th = jmax (3.0f, R * 0.12f);
    const float al = s.isEnabled() ? 1.0f : 0.35f; const auto col = s.findColour (Slider::rotarySliderFillColourId); const float ang = a0 + pos * (a1 - a0);
    Path track; track.addCentredArc (c.x, c.y, R - th / 2, R - th / 2, 0, a0, a1, true); g.setColour (line.withAlpha (al)); g.strokePath (track, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded));
    const double lo = s.getMinimum(), hi = s.getMaximum(); const float zero = lo < 0 && hi > 0 && lo == -hi ? a0 + 0.5f * (a1 - a0) : a0;
    if (std::abs (ang - zero) > 0.02f) { Path v; v.addCentredArc (c.x, c.y, R - th / 2, R - th / 2, 0, jmin (zero, ang), jmax (zero, ang), true); g.setColour (col.withMultipliedAlpha (al)); g.strokePath (v, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded)); }
    const float k = R - th - R * 0.12f; const bool hot = s.isMouseOverOrDragging();
    g.setGradientFill (ColourGradient (Colour (hot ? 0xff46595f : 0xff3b4c52).withAlpha (al), c.x, c.y - k, Colour (0xff202c31).withAlpha (al), c.x, c.y + k, false)); g.fillEllipse (c.x - k, c.y - k, 2 * k, 2 * k);
    g.setColour (Colours::white.withAlpha (0.10f * al)); g.drawEllipse (c.x - k + 0.5f, c.y - k + 0.5f, 2 * k - 1, 2 * k - 1, 1);
    Path n; n.addRoundedRectangle (-1.5f, -k + 2, 3, k * 0.45f, 1.5f); g.setColour (text.withAlpha (al)); g.fillPath (n, AffineTransform::rotation (ang).translated (c));
}
void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f); const bool on = b.getToggleState(); const auto accent = b.findColour (TextButton::buttonOnColourId);
    g.setColour (on ? accent : Colour (down ? 0xff3a4d54 : over ? 0xff2f4046 : 0xff243137)); g.fillRoundedRectangle (r, 6);
}
void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setFont (font (14, 1)); g.setColour ((b.getToggleState() ? bg : text).withAlpha (b.isEnabled() ? 1.0f : 0.35f)); g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), Justification::centred, 1, 0.8f);
}
void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& c)
{
    g.setColour (Colour (c.isMouseOver (true) ? 0xff2f4046 : 0xff243137)); g.fillRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 6);
    Path a; const float x = (float) w - 15, y = (float) h * 0.5f; a.startNewSubPath (x - 4, y - 2); a.lineTo (x, y + 2.5f); a.lineTo (x + 4, y - 2); g.setColour (soft); g.strokePath (a, PathStrokeType (1.6f));
}
void Look::positionComboBoxText (ComboBox& c, Label& l) { l.setBounds (6, 0, c.getWidth() - 28, c.getHeight()); l.setFont (font (14, 1)); }
Label* Look::createSliderTextBox (Slider& s) { auto* l = LookAndFeel_V4::createSliderTextBox (s); l->setFont (font (14, 1)); l->setJustificationType (Justification::centred); return l; }
Rectangle<int> Look::getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area)
{
    const int w = jmin (300, GlyphArrangement::getStringWidthInt (font (14), t) + 24), h = 14 + 18 * jmax (1, (int) std::ceil ((GlyphArrangement::getStringWidthInt (font (14), t) + 24) / 285.0));
    return Rectangle<int> (p.x + 14, p.y + 16, w, h).constrainedWithin (area);
}
void Look::drawTooltip (Graphics& g, const String& t, int w, int h) { g.fillAll (Colour (0xffeaf1ef)); g.setColour (bg); g.setFont (font (14)); g.drawFittedText (t, 10, 4, w - 20, h - 8, Justification::centredLeft, 6); }

//==============================================================================
Knob::Knob (TimbrysProcessor& p, P::Id id, const char* l, Colour c, const char* tip) : label (U (l))
{
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); s.setRotaryParameters (degreesToRadians (225.0f), degreesToRadians (495.0f), true); s.setColour (Slider::rotarySliderFillColourId, c); s.setTooltip (U (tip)); s.setTitle (U (P::info[id].name)); addAndMakeVisible (s);
    att = std::make_unique<APVTS::SliderAttachment> (p.tree, P::info[id].id, s); s.setDoubleClickReturnValue (true, P::info[id].def);
}
void Knob::resized() { s.setTextBoxStyle (Slider::TextBoxBelow, false, getWidth(), 18); s.setBounds (getLocalBounds().withTrimmedTop (17)); }
void Knob::paint (Graphics& g) { g.setColour (soft.withAlpha (isEnabled() ? 1.0f : 0.5f)); g.setFont (font (14)); g.drawFittedText (label, 0, 0, getWidth(), 16, Justification::centred, 1, 0.8f); }
Choice::Choice (TimbrysProcessor& p, P::Id id, const char* tip) { addItemList (choicesFor (id), 1); setTooltip (U (tip)); setTitle (U (P::info[id].name)); att = std::make_unique<APVTS::ComboBoxAttachment> (p.tree, P::info[id].id, *this); }
Toggle::Toggle (TimbrysProcessor& p, const char* id, const char* t, Colour c, const char* tip) { setButtonText (U (t)); setClickingTogglesState (true); setColour (TextButton::buttonOnColourId, c); setTooltip (U (tip)); att = std::make_unique<APVTS::ButtonAttachment> (p.tree, id, *this); }
Power::Power (TimbrysProcessor& p, P::Id id, Colour c, const char* n) : Button (U (n)), col (c) { setClickingTogglesState (true); setTooltip (U ("Activer ou couper : ") + U (n)); att = std::make_unique<APVTS::ButtonAttachment> (p.tree, P::info[id].id, *this); }
void Power::paintButton (Graphics& g, bool over, bool)
{
    const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (28, 16); const bool on = getToggleState();
    g.setColour (on ? col : line.brighter (over ? 0.25f : 0.0f)); g.fillRoundedRectangle (r, 8); g.setColour (on ? bg : soft); g.fillEllipse (on ? r.getRight() - 14 : r.getX() + 2, r.getY() + 2, 12, 12);
}
void Panel::paint (Graphics& g)
{
    g.setColour (panel); g.fillRoundedRectangle (getLocalBounds().toFloat(), 10); const bool on = power == nullptr || power->getToggleState();
    g.setColour (on ? text : soft); g.setFont (font (18, 2)); g.drawText (title, power ? 48 : 14, 8, 220, 22, Justification::centredLeft);
}
void Panel::setPower (TimbrysProcessor& p, P::Id id) { power = std::make_unique<Power> (p, id, col, title.toRawUTF8()); addAndMakeVisible (*power); }
void Panel::resized() { if (power) power->setBounds (12, 8, 30, 22); }
void Panel::dim() { if (! power) return; const float a = power->getToggleState() ? 1.0f : 0.42f; for (auto* c : getChildren()) if (c != power.get() && ! approximatelyEqual (c->getAlpha(), a)) { c->setAlpha (a); repaint(); } }

//============================================================================== EQ
static const P::Id nodeF[] = { P::hpf, P::body_f, P::mud_f, P::pres_f, P::air_f }, nodeG[] = { P::count, P::body, P::mud, P::pres, P::air };
static const char* nodeN[] = { "Coupe-bas", "Corps", "Boue", "Présence", "Air" };
EqView::EqView (TimbrysProcessor& q) : p (q) { setTooltip (U ("Glisse les points : horizontal pour la fréquence, vertical pour le gain. Double-clic pour remettre à zéro.")); }
float EqView::xOf (float hz) const { return (float) getWidth() * std::log (hz / 20) / std::log (1000.0f); }
float EqView::hzOf (float x) const { return 20 * std::pow (1000.0f, x / (float) getWidth()); }
float EqView::yOf (float db) const { return (float) getHeight() * (0.5f - db / 34); }
float EqView::dbOf (float y) const { return (0.5f - y / (float) getHeight()) * 34; }
Point<float> EqView::node (int i) const { return { xOf (p.getParam (nodeF[i])), i ? yOf (p.getParam (nodeG[i])) : yOf (-3) }; }
int EqView::hit (Point<float> m) const { int b = -1; float d = 18; for (int i = 0; i < 5; ++i) if (const float e = node (i).getDistanceFrom (m); e < d) { d = e; b = i; } return b; }
void EqView::mouseMove (const MouseEvent& e) { hot = hit (e.position); setMouseCursor (hot >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor); }
void EqView::mouseDown (const MouseEvent& e)
{
    drag = hit (e.position); if (drag < 0) return; p.undo.beginNewTransaction ("EQ");
    p.tree.getParameter (P::info[nodeF[drag]].id)->beginChangeGesture(); if (drag) p.tree.getParameter (P::info[nodeG[drag]].id)->beginChangeGesture();
}
void EqView::mouseDrag (const MouseEvent& e)
{
    if (drag < 0) return; auto set = [this] (P::Id i, float v) { auto* q = p.tree.getParameter (P::info[i].id); q->setValueNotifyingHost (q->convertTo0to1 (jlimit (P::info[i].min, P::info[i].max, v))); };
    set (nodeF[drag], hzOf (e.position.x)); if (drag) set (nodeG[drag], dbOf (e.position.y));
}
void EqView::mouseUp (const MouseEvent&) { if (drag < 0) return; p.tree.getParameter (P::info[nodeF[drag]].id)->endChangeGesture(); if (drag) p.tree.getParameter (P::info[nodeG[drag]].id)->endChangeGesture(); drag = -1; }
void EqView::mouseDoubleClick (const MouseEvent& e) { if (const int i = hit (e.position); i >= 0) { p.setParam (nodeF[i], P::info[nodeF[i]].def); if (i) p.setParam (nodeG[i], 0); } }
void EqView::tick()
{
    Tap* taps[] = { &p.tapIn, &p.tapOut };
    for (int t = 0; t < 2; ++t)
    {
        auto& q = tr[t]; bool any = false; taps[t]->pull ([&] (float x) { q.ring[(size_t) q.w] = x; q.w = (q.w + 1) % N; any = true; });
        if (any) { for (int i = 0; i < N; ++i) tmp[(size_t) i] = q.ring[(size_t) ((q.w + i) % N)]; std::fill (tmp.begin() + N, tmp.end(), 0.0f); win.multiplyWithWindowingTable (tmp.data(), N); fft.performFrequencyOnlyForwardTransform (tmp.data()); }
        for (int i = 0; i < N / 2; ++i) { const float d = any ? tdsp::g2db (tmp[(size_t) i] * 2 / N) : -100.0f; auto& m = q.mag[(size_t) i]; m = d > m ? m + 0.6f * (d - m) : m + 0.12f * (d - m); }
    }
    repaint();
}
void EqView::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); Path clip; clip.addRoundedRectangle (r, 8); g.reduceClipRegion (clip); g.fillAll (well);
    g.setFont (font (12)); for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f }) { const float x = xOf (f); g.setColour (line.withAlpha (0.6f)); g.drawVerticalLine ((int) x, 0, r.getBottom()); g.setColour (soft); g.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f), (int) x + 4, getHeight() - 17, 40, 14, Justification::left); }
    for (int d : { -12, -6, 0, 6, 12 }) { g.setColour (line.withAlpha (d ? 0.45f : 1.0f)); g.drawHorizontalLine ((int) yOf ((float) d), 0, r.getRight()); if (d) { g.setColour (soft.withAlpha (0.8f)); g.drawText ((d > 0 ? "+" : "") + String (d), getWidth() - 34, (int) yOf ((float) d) - 14, 28, 13, Justification::right); } }
    const float sr = (float) jmax (8000.0, p.getSampleRate());
    for (int t = 0; t < 2; ++t)
    {
        Path q; bool st = false;
        for (int x = 0; x <= getWidth(); x += 2)
        {
            const float a = hzOf ((float) x) * N / sr, b = hzOf ((float) x + 2) * N / sr; float v = -100;
            if (b - a < 1) { const int i = jlimit (0, N / 2 - 2, (int) a); v = tr[t].mag[(size_t) i] + (a - (float) i) * (tr[t].mag[(size_t) i + 1] - tr[t].mag[(size_t) i]); } else for (int i = (int) a; i <= (int) b && i < N / 2; ++i) v = jmax (v, tr[t].mag[(size_t) i]);
            v += 3.5f * std::log2 (jmax (20.0f, hzOf ((float) x)) / 1000); const float y = jmap (jlimit (-96.0f, -10.0f, v), -96.0f, -10.0f, r.getBottom() + 2, 8.0f);
            if (! st) { q.startNewSubPath (0, y); st = true; } else q.lineTo ((float) x, y);
        }
        if (t == 0) { q.lineTo (r.getRight(), r.getBottom() + 4); q.lineTo (0, r.getBottom() + 4); q.closeSubPath(); g.setColour (soft.withAlpha (0.16f)); g.fillPath (q); } else { g.setColour (soft.withAlpha (0.75f)); g.strokePath (q, PathStrokeType (1.2f)); }
    }
    const bool on = p.getParam (P::eq_on) > 0.5f; tdsp::Svf f[5]; f[0].set (tdsp::Svf::hp, p.getParam (P::hpf), 0.707f, 0, sr); f[1].set (tdsp::Svf::bell, p.getParam (P::body_f), 0.8f, p.getParam (P::body), sr); f[2].set (tdsp::Svf::bell, p.getParam (P::mud_f), 1.1f, p.getParam (P::mud), sr); f[3].set (tdsp::Svf::bell, p.getParam (P::pres_f), 0.8f, p.getParam (P::pres), sr); f[4].set (tdsp::Svf::highShelf, p.getParam (P::air_f), 0.6f, p.getParam (P::air), sr);
    Path c; for (int x = 0; x <= getWidth(); x += 2) { float d = 0; for (auto& q : f) d += q.responseDb (hzOf ((float) x), sr); const float y = yOf (jlimit (-30.0f, 20.0f, d)); if (x) c.lineTo ((float) x, y); else c.startNewSubPath (0, y); }
    const auto col = on ? coral : soft; auto fill = c; fill.lineTo (r.getRight(), yOf (0)); fill.lineTo (0, yOf (0)); fill.closeSubPath(); g.setColour (col.withAlpha (0.13f)); g.fillPath (fill); g.setColour (col); g.strokePath (c, PathStrokeType (2.4f));
    for (int i = 0; i < 5; ++i)
    {
        const auto n = node (i); const bool h = i == hot || i == drag; const float s = h ? 8.0f : 6.0f; g.setColour (well); g.fillEllipse (n.x - s - 2, n.y - s - 2, 2 * s + 4, 2 * s + 4); g.setColour (h ? text : col); g.fillEllipse (n.x - s, n.y - s, 2 * s, 2 * s);
        if (h)
        {
            String t = U (nodeN[i]) + "  " + p.tree.getParameter (P::info[nodeF[i]].id)->getCurrentValueAsText(); if (i) t << "  " << p.tree.getParameter (P::info[nodeG[i]].id)->getCurrentValueAsText();
            g.setFont (font (14, 1)); const int w = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), t) + 18; const auto b = Rectangle<float> (jlimit (4.0f, r.getRight() - (float) w - 4, n.x - (float) w / 2), n.y > 44 ? n.y - 38 : n.y + 14, (float) w, 24); g.setColour (text); g.fillRoundedRectangle (b, 5); g.setColour (bg); g.drawText (t, b, Justification::centred);
        }
    }
}

//============================================================================== Vues
void CompView::tick (float level) { const float g = p.engine.meterGr; shown = g > shown ? g : shown + 0.25f * (g - shown); lv[(size_t) w] = level; gr[(size_t) w] = g; w = (w + 1) % (int) lv.size(); repaint(); }
void CompView::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); Path clip; clip.addRoundedRectangle (r, 8); g.reduceClipRegion (clip); g.fillAll (well); const int n = (int) lv.size(); Path a, b; a.startNewSubPath (0, r.getBottom());
    g.setFont (font (12)); for (int d : { 6, 12, 18 }) { const float y = 8 + (float) d * (r.getHeight() - 20) / 24; g.setColour (line.withAlpha (0.6f)); g.drawHorizontalLine ((int) y, 0, r.getRight()); g.setColour (soft); g.drawText ("-" + String (d), 6, (int) y + 1, 30, 13, Justification::left); }
    for (int i = 0; i < n; ++i) { const float x = r.getWidth() * (float) i / (float) (n - 1); const size_t k = (size_t) ((w + i) % n); a.lineTo (x, jmap (jlimit (-60.0f, 0.0f, lv[k]), -60.0f, 0.0f, r.getBottom(), 30.0f)); const float y = 8 + jmin (24.0f, gr[k]) * (r.getHeight() - 20) / 24; if (i) b.lineTo (x, y); else b.startNewSubPath (x, y); }
    a.lineTo (r.getRight(), r.getBottom()); a.closeSubPath(); g.setColour (soft.withAlpha (0.22f)); g.fillPath (a); g.setColour (coral); g.strokePath (b, PathStrokeType (2.2f));
    g.setColour (text); g.setFont (font (22, 2)); g.drawText ((shown > 0.05f ? "-" : "") + String (shown, 1) + " dB", getLocalBounds().reduced (10, 6), Justification::bottomRight);
}
void NoteView::paint (Graphics& g)
{
    const auto r = getLocalBounds(); g.setColour (well); g.fillRoundedRectangle (r.toFloat(), 8); const bool on = p.getParam (P::tune_on) > 0.5f; const float n = p.engine.tuner.shownNote, t = p.engine.tuner.shownTarget; const bool v = on && n > 0;
    static const char* names[] = { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" }; const int k = roundToInt (t);
    g.setColour (v ? gold : soft); g.setFont (font (v ? 44.0f : 17.0f, v ? 2 : 0)); g.drawFittedText (v ? U (names[((k % 12) + 12) % 12]) + " " + String (k / 12 - 2) : U (on ? "En attente de la voix" : "Justesse coupée"), r.withTrimmedBottom (30), Justification::centred, 1);
    const auto b = r.withTrimmedTop (r.getHeight() - 28).reduced (18, 0).toFloat(); const float cy = b.getY() + 8; g.setColour (line); g.fillRoundedRectangle (b.getX(), cy - 2, b.getWidth(), 4, 2); g.fillRect (b.getCentreX() - 1, cy - 7, 2.0f, 14.0f);
    if (v) { const float x = b.getCentreX() + jlimit (-1.0f, 1.0f, n - t) * b.getWidth() * 0.5f; g.setColour (gold); g.fillEllipse (x - 6, cy - 6, 12, 12); }
}
void Meter::push (float pk) { const float d = tdsp::g2db (pk); v = d > v ? d : v + 0.16f * (d - v); if (d >= hold) { hold = d; age = 0; } else if (++age > 45) hold -= 0.8f; repaint(); }
void Meter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat(); auto num = r.removeFromRight (54); r = r.withSizeKeepingCentre (r.getWidth(), 10); g.setColour (well); g.fillRoundedRectangle (r, 5); auto f = [] (float d) { return jlimit (0.0f, 1.0f, (d + 54) / 54); };
    const float w = r.getWidth() * f (v); if (w > 5) { g.setColour (v > -0.4f ? coral : v > -9 ? gold : mint); g.fillRoundedRectangle (r.withWidth (w), 5); } if (hold > -53) { g.setColour (text); g.fillRect (r.getX() + r.getWidth() * f (hold) - 2, r.getY(), 2.0f, r.getHeight()); }
    g.setColour (soft); g.setFont (font (14, 1)); g.drawText (hold < -70 ? String ("-inf") : String (hold, 1), num, Justification::centredRight);
}

//============================================================================== Vue simple
static Colour groupColour (int i) { const Colour c[] = { text, coral, gold, mint, sky, coral, gold, mint }; return c[i % 8]; }
void SimpleView::Item::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f); const bool on = getToggleState(); const auto col = findColour (TextButton::buttonOnColourId);
    if (on || over) { g.setColour (on ? col : Colour (down ? 0xff3a4d54 : 0xff2a383d)); g.fillRoundedRectangle (r, 6); }
    g.setColour (on ? bg : ui::text); g.setFont (font (15, on ? 1 : 0)); g.drawFittedText (getName(), getLocalBounds().reduced (10, 0), Justification::centredLeft, 1, 0.8f);
}
SimpleView::SimpleView (TimbrysProcessor& q) : p (q), nv (q), cv (q)
{
    const auto& l = factoryPresets(); for (auto& f : l) groups.addIfNotAlreadyThere (U (f.group)); std::vector<int> row ((size_t) groups.size(), 0); const int cw = 1156 / groups.size();
    for (int i = 0; i < (int) l.size(); ++i)
    {
        const int g = groups.indexOf (U (l[(size_t) i].group)); auto b = std::make_unique<Item> (U (l[(size_t) i].name)); b->setColour (TextButton::buttonOnColourId, groupColour (g)); b->setBounds (8 + g * cw, 46 + 48 * row[(size_t) g]++, cw - 12, 42);
        b->onClick = [this, i] { p.loadFactory (i); }; addAndMakeVisible (*b); items.push_back (b.get()); own.push_back (std::move (b));
    }
    addAndMakeVisible (nv); nv.setBounds (16, 412, 222, 104); addAndMakeVisible (cv); cv.setBounds (16, 566, 222, 90);
    auto pick = [this] (P::Id i, int x, int w, const char* tip) { auto c = std::make_unique<Choice> (p, i, tip); c->setBounds (x, 526, w, 28); addAndMakeVisible (*c); own.push_back (std::move (c)); };
    pick (P::tune_key, 16, 84, "Tonalité du morceau. Sert à la justesse et aux harmonies."); pick (P::tune_scl, 106, 132, "Notes autorisées. Chromatique si tu ne connais pas la gamme.");
    struct K { P::Id id, on; const char* name; Colour c; const char* tip; };
    const K k[] = { { P::tune_spd, P::tune_on, "Justesse", gold, "Vitesse de correction. 0 ms : effet robot. 60 ms et plus : discret." }, { P::comp, P::comp_on, "Compression", coral, "Tient la voix devant, du murmure au cri." }, { P::drive, P::col_on, "Chaleur", coral, "Saturation douce, façon lampe." }, { P::tone, P::col_on, "Brillance", coral, "Fait briller la voix sans la rendre agressive." },
                    { P::rev, P::rev_on, "Reverb", mint, "Quantité de reverb." }, { P::dly, P::dly_on, "Delay", mint, "Quantité d'écho." }, { P::harm, P::harm_on, "Harmonies", sky, "Volume des voix ajoutées. Choisis la tonalité du morceau pour des notes justes." } };
    for (int i = 0; i < 7; ++i)
    {
        const int x = 262 + i * 126; auto w = std::make_unique<Power> (p, k[i].on, k[i].c, k[i].name); w->setBounds (x + 46, 424, 34, 22); addAndMakeVisible (*w); own.push_back (std::move (w));
        auto n = std::make_unique<Knob> (p, k[i].id, k[i].name, k[i].c, k[i].tip); n->setBounds (x + 9, 466, 108, 156); addAndMakeVisible (*n); knobs.push_back ({ n.get(), k[i].on }); own.push_back (std::move (n));
    }
}
void SimpleView::paint (Graphics& g)
{
    g.setColour (panel); g.fillRoundedRectangle (0, 0, 1156, 390, 10); g.fillRoundedRectangle (0, 398, 1156, 270, 10); const int cw = 1156 / groups.size();
    g.setFont (font (18, 2)); for (int i = 0; i < groups.size(); ++i) { g.setColour (groupColour (i)); g.drawText (groups[i], 18 + i * cw, 14, cw - 20, 24, Justification::centredLeft); }
}
void SimpleView::refresh()
{
    for (auto* b : items) b->setToggleState (b->getName() == p.presetName, dontSendNotification);
    for (auto& [k, on] : knobs) { const float a = p.getParam (on) > 0.5f ? 1.0f : 0.42f; if (! approximatelyEqual (k->getAlpha(), a)) k->setAlpha (a); }
}

//============================================================================== Assemblage
Main::Main (TimbrysProcessor& q) : p (q), tune ("Justesse", gold), eq ("Égaliseur", coral), comp ("Compression", coral), clean ("Nettoyage", sky), colour ("Couleur", coral), rev ("Reverb", mint), dly ("Delay", mint), fx ("Effets", sky), harm ("Harmonies", sky), opt ("Options", mint), eqv (q), cv (q), nv (q), simple (q)
{
    for (auto* c : { &tune, &eq, &comp, &clean, &colour, &rev, &dly, &fx, &harm, &opt }) addAndMakeVisible (*c);
    addAndMakeVisible (simple); harm.setPower (p, P::harm_on);
    tune.setPower (p, P::tune_on); eq.setPower (p, P::eq_on); comp.setPower (p, P::comp_on); colour.setPower (p, P::col_on); rev.setPower (p, P::rev_on); dly.setPower (p, P::dly_on);
    auto knob = [this] (Panel& o, P::Id i, const char* l, Colour c, int x, int y, int w, int h, const char* tip) -> Knob& { auto& k = add<Knob> (o, i, l, c, tip); k.setBounds (x, y, w, h); return k; };
    auto tog = [this] (Panel& o, P::Id i, const char* l, Colour c, int x, int y, int w, const char* tip) -> Toggle& { auto& k = add<Toggle> (o, P::info[i].id, l, c, tip); k.setBounds (x, y, w, 26); return k; };
    auto pick = [this] (Panel& o, P::Id i, int x, int y, int w, const char* tip) -> Choice& { auto& k = add<Choice> (o, i, tip); k.setBounds (x, y, w, 26); return k; };
    auto pow = [this] (Panel& o, P::Id i, Colour c, int x, int y, const char* n) { add<Power> (o, i, c, n).setBounds (x, y, 30, 20); };

    tune.addAndMakeVisible (nv); nv.setBounds (12, 38, 212, 104);
    pick (tune, P::tune_key, 12, 152, 78, "Tonalité du morceau."); pick (tune, P::tune_scl, 96, 152, 128, "Notes autorisées. Chromatique si tu ne connais pas la gamme.");
    knob (tune, P::tune_spd, "Vitesse", gold, 20, 188, 92, 104, "0 ms : effet robot. 60 ms et plus : correction discrète."); knob (tune, P::tune_amt, "Force", gold, 124, 188, 92, 104, "Part de la correction appliquée.");

    eq.addAndMakeVisible (eqv); eqv.setBounds (12, 38, 536, 160);
    const char* eqt[] = { "Retire les grondements sous la voix.", "Épaisseur de la voix.", "Baisse pour enlever l'effet carton.", "Intelligibilité, fait passer la voix devant.", "Brillance tout en haut du spectre." }; const P::Id eqi[] = { P::hpf, P::body, P::mud, P::pres, P::air };
    for (int i = 0; i < 5; ++i) knob (eq, eqi[i], nodeN[i], coral, 104 + i * 89, 204, 86, 92, eqt[i]);
    knob (eq, P::bal, "Équilibre", gold, 10, 204, 86, 92, "EQ automatique : écoute la voix et corrige en continu ce qui manque ou dépasse.");

    knob (comp, P::comp, "Quantité", coral, 10, 34, 132, 148, "Un seul bouton : seuil, taux et gain compensé suivent ensemble."); comp.addAndMakeVisible (cv); cv.setBounds (150, 38, 182, 144);
    pick (comp, P::comp_sty, 20, 230, 112, "Lisse : transparent. Punch : garde les attaques. Agressif : voix collée devant."); knob (comp, P::comp_mix, "Mix", coral, 246, 194, 86, 100, "Mélange avec le son non compressé."); 
    knob (comp, P::lvl, "Nivelage", gold, 150, 194, 86, 100, "Garde la voix au même volume, même si tu bouges ou si le micro est faible.");

    pow (clean, P::gate_on, sky, 32, 36, "Gate"); pow (clean, P::dees_on, sky, 116, 36, "Dé-esseur");
    knob (clean, P::gate_thr, "Gate", sky, 6, 62, 82, 112, "Coupe le bruit de fond entre les phrases."); knob (clean, P::dees, "Dé-esseur", sky, 90, 62, 82, 112, "Adoucit les S et les CH, quel que soit le volume.");
    const P::Id ci[] = { P::drive, P::tone, P::chorus, P::dbl, P::amb }; const char* cn[] = { "Chaleur", "Brillance", "Chorus", "Doubleur", "Pièce" }; const char* ct[] = { "Saturation façon lampe, suréchantillonnée 4 fois.", "Ajoute des harmoniques aiguës.", "Épaissit et ondule la voix.", "Deux voix désaccordées à gauche et à droite.", "Petite pièce très courte : donne du corps sans noyer." };
    for (int i = 0; i < 5; ++i) knob (colour, ci[i], cn[i], i == 4 ? mint : coral, 6 + i * 60, 50, 60, 102, ct[i]);

    knob (rev, P::rev, "Niveau", mint, 8, 42, 76, 122, "Quantité de reverb."); knob (rev, P::rev_dec, "Durée", mint, 84, 42, 76, 122, "Temps d'extinction."); knob (rev, P::rev_pre, "Pré-délai", mint, 160, 42, 76, 122, "Décolle la voix de la reverb.");
    pick (rev, P::rev_typ, 246, 10, 112, "Plaque : brillante. Chambre : courte. Hall : ample. Caverne : immense et sombre."); knob (rev, P::rev_wid, "Largeur", mint, 240, 50, 62, 100, "Ouverture stéréo."); knob (rev, P::rev_duck, "Esquive", mint, 302, 50, 62, 100, "La reverb s'efface quand tu chantes et revient entre les phrases.");
    knob (dly, P::dly, "Niveau", mint, 6, 42, 68, 104, "Quantité d'écho."); auto& t1 = knob (dly, P::dly_ms, "Temps", mint, 74, 42, 68, 104, "Temps libre en millisecondes."); auto& t2 = pick (dly, P::dly_div, 74, 74, 70, "Durée calée sur le tempo du morceau."); dlyMs = &t1; dlyDiv = &t2;
    knob (dly, P::dly_fb, "Répét.", mint, 146, 42, 60, 104, "Nombre de répétitions."); knob (dly, P::dly_duck, "Esquive", mint, 206, 42, 60, 104, "L'écho s'efface quand tu chantes.");
    tog (dly, P::dly_sync, "Synchro", mint, 12, 150, 78, "Suit le tempo du logiciel."); tog (dly, P::dly_pp, "Ping-pong", mint, 96, 150, 88, "Alterne gauche et droite."); tog (dly, P::dly_lofi, "Lo-fi", mint, 190, 150, 70, "Échos salis façon bande.");

    const P::Id fo[] = { P::flt_on, P::phn_on, P::dst_on, P::pan_on, P::flg_on, P::lof_on }, fi[] = { P::flt, P::phn, P::dst, P::pan, P::flg, P::lof }; const char* fn[] = { "Filtre", "Téléphone", "Distorsion", "Auto-pan", "Flanger", "Lo-fi" }; const char* ft[] = { "À gauche : étouffe. À droite : amincit.", "Voix dans un combiné.", "Grain agressif.", "Balade la voix en rythme.", "Balayage métallique.", "Cassette, souffle et vieux sampler." };
    for (int i = 0; i < 6; ++i) { const int x = 84 + i * 178; tog (fx, fo[i], fn[i], sky, x, 29, 96, ft[i]); auto& k = knob (fx, fi[i], "", sky, x + 98, -9, 72, 92, ft[i]); k.toBack(); }

    pick (harm, P::harm_typ, 170, 29, 176, "Notes ajoutées, prises dans la gamme choisie dans Justesse. En chromatique, l'intervalle est fixe."); knob (harm, P::harm, "", sky, 412, -9, 72, 92, "Volume des voix ajoutées.").toBack(); knob (harm, P::harm_wid, "", sky, 584, -9, 72, 92, "À 0 : au centre. À 100 : une voix de chaque côté.").toBack();
    for (auto [t, x] : { std::pair<const char*, int> { "Niveau", 372 }, { "Largeur", 536 } }) { auto lb = std::make_unique<Label> (String(), U (t)); lb->setFont (font (14)); lb->setColour (Label::textColourId, soft); lb->setInterceptsMouseClicks (false, false); lb->setBounds (x - 14, 29, 62, 26); harm.addAndMakeVisible (*lb); own.push_back (std::move (lb)); }
    tog (opt, P::live, "Mode direct", mint, 90, 29, 124, "Justesse avec 10 ms de latence au lieu de 22 : pour chanter en s'entendant dans le casque. À couper au mixage."); tog (opt, P::match, "Volume égal", mint, 224, 29, 124, "Compense le volume ajouté par la compression et la couleur : tu juges le son, pas le niveau.");

    auto& ki = add<Knob> (*this, P::in, "", mint, "Niveau d'entrée."); ki.setBounds (70, 739, 60, 66); auto& ko = add<Knob> (*this, P::out, "", mint, "Niveau de sortie."); ko.setBounds (662, 739, 60, 66);
    addAndMakeVisible (mi); addAndMakeVisible (mo); mi.setBounds (138, 764, 440, 26); mo.setBounds (730, 764, 330, 26); add<Toggle> (*this, "lim_on", "Limiteur", coral, "Empêche la sortie de dépasser -1 dB, même entre les échantillons (true peak).").setBounds (1072, 764, 80, 26);

    auto btn = [this] (TextButton& b, const char* t, int x, int w, const char* tip, std::function<void()> f) { b.setButtonText (U (t)); b.setTooltip (U (tip)); b.setBounds (x, 14, w, 32); b.onClick = std::move (f); addAndMakeVisible (b); };
    btn (viewB, "", 298, 78, "Passe de la vue simple à la vue complète.", [this] { p.tree.state.setProperty ("simple", ! isSimple, nullptr); showView(); }); btn (autoB, "Réglage auto", 166, 126, "Lance la lecture, clique, laisse chanter 10 secondes : Timbrys règle gain, EQ, dé-esseur et compression.", [this] { if (p.learn == TimbrysProcessor::listening) p.cancelLearn(); else p.startLearn(); });
    btn (prev, "<", 384, 34, "Preset précédent.", [this] { p.step (-1); }); btn (preset, "", 422, 280, "Choisir un preset.", [this] { presetMenu(); }); btn (next, ">", 706, 34, "Preset suivant.", [this] { p.step (1); });
    btn (saveB, "Enregistrer", 746, 98, "Garde tes réglages comme preset.", [this] { save(); });
    btn (undoB, "Annuler", 862, 72, "Annule le dernier changement.", [this] { p.undo.undo(); }); btn (redoB, "Rétablir", 938, 72, "Rétablit le changement annulé.", [this] { p.undo.redo(); });
    btn (ab, "A", 1024, 34, "Bascule entre deux réglages pour comparer.", [this] { p.switchAB(); });
    autoB.setColour (TextButton::buttonOnColourId, gold); add<Toggle> (*this, "bypass", "Bypass", coral, "Compare avec le son brut, sans décalage.").setBounds (1072, 14, 94, 32);
    setSize (W, H); showView(); timerCallback(); startTimerHz (30);
}
Main::~Main() { stopTimer(); }
void Main::resized()
{
    tune.setBounds (12, 60, 236, 304); eq.setBounds (256, 60, 560, 304); comp.setBounds (824, 60, 344, 304);
    clean.setBounds (12, 372, 180, 184); colour.setBounds (200, 372, 312, 184); rev.setBounds (520, 372, 368, 184); dly.setBounds (896, 372, 272, 184); fx.setBounds (12, 564, 1156, 84); harm.setBounds (12, 656, 780, 84); opt.setBounds (800, 656, 368, 84); simple.setBounds (12, 60, 1156, 680);
}
void Main::paint (Graphics& g)
{
    g.fillAll (bg); Path m; const float h[] = { 10, 20, 28, 16, 8 }; for (int i = 0; i < 5; ++i) m.addRoundedRectangle (14 + (float) i * 6, 30 - h[i] / 2, 3.5f, h[i], 1.75f); g.setColour (coral); g.fillPath (m);
    g.setColour (text); g.setFont (font (30, 2)); g.drawText ("Timbrys", 52, 12, 110, 36, Justification::centredLeft); g.setFont (font (15)); g.setColour (soft); g.drawText (U ("Entrée"), 14, 764, 54, 26, Justification::centredLeft); g.drawText ("Sortie", 612, 764, 50, 26, Justification::centredLeft);
}
void Main::showView()
{
    isSimple = (bool) p.tree.state.getProperty ("simple", true); simple.setVisible (isSimple); for (auto* c : { &tune, &eq, &comp, &clean, &colour, &rev, &dly, &fx, &harm, &opt }) c->setVisible (! isSimple); viewB.setButtonText (isSimple ? "Expert" : "Simple");
}
void Main::refresh()
{
    if ((bool) p.tree.state.getProperty ("simple", true) != isSimple) showView();
    if (isSimple) simple.refresh();
    const bool sync = p.getParam (P::dly_sync) > 0.5f; dlyDiv->setVisible (sync); dlyMs->setVisible (! sync);
    for (auto* c : { &tune, &eq, &comp, &colour, &rev, &dly, &harm }) c->dim();
    if (lastMsg != p.learnMessage) { lastMsg = p.learnMessage; msgAge = lastMsg.isEmpty() ? 1000 : 0; } else ++msgAge;
    preset.setButtonText (msgAge < 120 ? lastMsg : p.presetName); ab.setButtonText (p.isB ? "B" : "A"); undoB.setEnabled (p.undo.canUndo()); redoB.setEnabled (p.undo.canRedo());
    const int st = p.learn; autoB.setToggleState (st != TimbrysProcessor::idle, dontSendNotification); autoB.setButtonText (st == TimbrysProcessor::idle ? U ("Réglage auto") : p.learnProgress < 0.01f ? U ("Lance la lecture…") : U ("J'écoute… ") + String (roundToInt (100 * p.learnProgress)) + " %");
}
void Main::timerCallback() { const float in = p.engine.meterIn.exchange (0), out = p.engine.meterOut.exchange (0); mi.push (in); mo.push (out); cv.tick (tdsp::g2db (in)); simple.cv.tick (tdsp::g2db (in)); if (isSimple) simple.nv.repaint(); else { eqv.tick(); nv.repaint(); } refresh(); }
void Main::presetMenu()
{
    PopupMenu m, sub; String grp; const auto& l = factoryPresets(); const auto user = p.userPresets();
    for (int i = 0; i < (int) l.size(); ++i) { const auto g = U (l[(size_t) i].group); if (g != grp) { if (grp.isNotEmpty()) m.addSubMenu (grp, sub); sub.clear(); grp = g; } sub.addItem (i + 1, U (l[(size_t) i].name), true, U (l[(size_t) i].name) == p.presetName); }
    m.addSubMenu (grp, sub); m.addSeparator(); m.addSectionHeader ("Mes presets"); if (user.isEmpty()) m.addItem (9999, "Aucun pour l'instant", false); for (int i = 0; i < user.size(); ++i) m.addItem (1000 + i, user[i].getFileNameWithoutExtension(), true, user[i].getFileNameWithoutExtension() == p.presetName);
    m.addSeparator(); m.addItem (5000, U ("Importer un preset…")); m.addItem (5001, "Ouvrir le dossier des presets"); m.addItem (5002, "Copier ce réglage dans " + String (p.isB ? "A" : "B"));
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (preset).withMinimumWidth (280).withParentComponent (getParentComponent()), [safe = SafePointer<Main> (this), user] (int r)
    {
        if (safe == nullptr || r == 0) return; auto& q = safe->p;
        if (r < 1000) q.loadFactory (r - 1); else if (r < 5000) q.loadFile (user[r - 1000]); else if (r == 5002) q.copyAB();
        else if (r == 5001) { TimbrysProcessor::presetFolder().createDirectory(); TimbrysProcessor::presetFolder().revealToUser(); }
        else { safe->chooser = std::make_unique<FileChooser> ("Importer un preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.timbrys"); safe->chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& c) { if (safe != nullptr && c.getResult().existsAsFile()) safe->p.loadFile (c.getResult()); }); }
    });
}
void Main::save()
{
    dialog = std::make_unique<AlertWindow> ("Enregistrer le preset", U ("Un preset du même nom sera remplacé."), MessageBoxIconType::NoIcon, this); dialog->setLookAndFeel (&getLookAndFeel()); dialog->addTextEditor ("n", p.presetName, "Nom"); dialog->addButton ("Enregistrer", 1, KeyPress (KeyPress::returnKey)); dialog->addButton ("Fermer", 0, KeyPress (KeyPress::escapeKey));
    dialog->enterModalState (true, ModalCallbackFunction::create ([safe = SafePointer<Main> (this)] (int r)
    {
        if (safe == nullptr) return; const auto n = File::createLegalFileName (safe->dialog->getTextEditorContents ("n").trim()); safe->dialog->setVisible (false);
        if (r == 1 && n.isNotEmpty() && ! safe->p.saveFile (TimbrysProcessor::presetFolder().getChildFile (n + ".timbrys"))) safe->p.learnMessage = "Enregistrement impossible dans Documents";
    }), false);
}
}

TimbrysEditor::TimbrysEditor (TimbrysProcessor& q) : AudioProcessorEditor (q), main (q)
{
    addAndMakeVisible (main); setLookAndFeel (&look); tips.setLookAndFeel (&look); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) ui::W / ui::H); setResizeLimits (ui::W * 6 / 10, ui::H * 6 / 10, ui::W * 2, ui::H * 2); 
    double fit = 1.0; if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) fit = jmin (1.0, 0.88 * d->userArea.getHeight() / ui::H); // tient sur un petit portable
    const double s = jlimit (0.6, 2.0, (double) q.tree.state.getProperty ("uiScale", fit)); setSize (roundToInt (ui::W * s), roundToInt (ui::H * s));
}
TimbrysEditor::~TimbrysEditor() { tips.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }
void TimbrysEditor::resized() { const float s = (float) getWidth() / ui::W; main.setTransform (AffineTransform::scale (s)); static_cast<TimbrysProcessor&> (processor).tree.state.setProperty ("uiScale", s, nullptr); }
