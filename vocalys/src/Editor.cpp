#include "Editor.h"
using namespace vq; using juce::Colour; using juce::Rectangle; using juce::Justification;
static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
static juce::Font font (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

namespace col
{
    const Colour bg { 0xff17141f }, panel { 0xff221d2e }, raised { 0xff2f2840 }, line { 0xff453b5c }, text { 0xfff3eefb }, dim { 0xffaea3c4 }, accent { 0xffff8a5c }, cool { 0xff7fd6c2 }, warn { 0xffffcf5c };
}
constexpr int W = 960, H = 600;

Look::Look()
{
    setColour (juce::ComboBox::backgroundColourId, col::raised); setColour (juce::ComboBox::outlineColourId, col::line); setColour (juce::ComboBox::textColourId, col::text); setColour (juce::ComboBox::arrowColourId, col::dim);
    setColour (juce::PopupMenu::backgroundColourId, col::panel); setColour (juce::PopupMenu::textColourId, col::text); setColour (juce::PopupMenu::headerTextColourId, col::accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent); setColour (juce::PopupMenu::highlightedTextColourId, col::bg);
    setColour (juce::TextButton::textColourOffId, col::text); setColour (juce::TextButton::textColourOnId, col::bg);
    setColour (juce::Slider::textBoxTextColourId, col::text); setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, col::raised); setColour (juce::TooltipWindow::textColourId, col::text); setColour (juce::TooltipWindow::outlineColourId, col::line);
    setColour (juce::AlertWindow::backgroundColourId, col::panel); setColour (juce::AlertWindow::textColourId, col::text); setColour (juce::AlertWindow::outlineColourId, col::line);
    setColour (juce::TextEditor::backgroundColourId, col::bg); setColour (juce::TextEditor::textColourId, col::text); setColour (juce::TextEditor::outlineColourId, col::line); setColour (juce::TextEditor::focusedOutlineColourId, col::accent);
}
void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto r = Rectangle<int> (x, y, w, h).toFloat().reduced (5); const float d = std::min (r.getWidth(), r.getHeight()), rad = d * 0.5f - 3; const auto c = r.getCentre(); const float a = a0 + pos * (a1 - a0);
    juce::Path back, val; back.addCentredArc (c.x, c.y, rad, rad, 0, a0, a1, true);
    const auto range = s.getRange(); const bool bi = range.getStart() < 0 && range.getEnd() > 0 && std::abs (range.getStart() + range.getEnd()) < 0.01;
    const float from = bi ? 0.5f * (a0 + a1) : a0; val.addCentredArc (c.x, c.y, rad, rad, 0, std::min (from, a), std::max (from, a), true);
    const juce::PathStrokeType st (std::max (3.0f, d * 0.055f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (col::line); g.strokePath (back, st); g.setColour (s.isEnabled() ? col::accent : col::dim); g.strokePath (val, st);
    const float k = rad * 0.74f; g.setColour (s.isMouseOverOrDragging() ? col::raised.brighter (0.12f) : col::raised); g.fillEllipse (c.x - k, c.y - k, 2 * k, 2 * k);
    juce::Path tick; tick.addRoundedRectangle (-1.5f, -k * 0.92f, 3.0f, k * 0.4f, 1.5f); g.setColour (col::text); g.fillPath (tick, juce::AffineTransform::rotation (a).translated (c));
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f); auto c = b.getToggleState() ? col::accent : col::raised; if (over) c = c.brighter (0.1f); if (down) c = c.darker (0.15f);
    g.setColour (c.withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f)); g.fillRoundedRectangle (r, 6);
    if (b.hasKeyboardFocus (true)) { g.setColour (col::text); g.drawRoundedRectangle (r, 6, 1.5f); }
}

Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& t, const juce::String& unit) : title (t)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 20); slider.setTitle (t); slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    slider.setTextValueSuffix (unit); slider.updateText();
    if (auto* p = s.getParameter (id)) slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}
void Knob::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (20)); }
void Knob::paint (juce::Graphics& g) { g.setColour (col::dim); g.setFont (font (14)); g.drawFittedText (title, getLocalBounds().removeFromTop (20), Justification::centred, 1); }

void Meter::feed (float pk) { level = std::max (pk, level * 0.86f); repaint(); }
void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); g.setColour (col::bg); g.fillRoundedRectangle (r, 4); const float db = gainToDb (level), f = juce::jlimit (0.0f, 1.0f, (db + 54) / 54);
    if (f > 0) { g.setColour (db > -0.3f ? col::accent : db > -8 ? col::warn : col::cool); g.fillRoundedRectangle (r.removeFromBottom (r.getHeight() * f), 4); }
}

// ---------------------------------------------------------------- Chaîne d'effets
Rectangle<int> Chain::card (int i) const { const int w = (getWidth() + 6) / NumModules; return { i * w, 0, w - 6, getHeight() }; }
int Chain::slotAt (juce::Point<int> m) const { return juce::jlimit (0, NumModules - 1, m.x * NumModules / juce::jmax (1, getWidth())); }
void Chain::paint (juce::Graphics& g)
{
    const auto o = p.getOrder();
    for (int i = 0; i < NumModules; ++i)
    {
        const int m = o[(size_t) i]; const bool on = p.getValue (moduleDefs[m].id) > 0.5f, sel = m == selected; auto r = card (i).toFloat();
        if (moving && m == dragged) r = r.withX (juce::jlimit (0.0f, (float) getWidth() - r.getWidth(), (float) mouse.x - r.getWidth() * 0.5f));
        g.setColour (sel ? col::raised : col::panel); g.fillRoundedRectangle (r, 7); g.setColour (sel ? col::accent : col::line); g.drawRoundedRectangle (r.reduced (0.75f), 7, sel ? 1.5f : 1.0f);
        const auto dot = Rectangle<float> (12, 12).withCentre ({ r.getCentreX(), r.getY() + 17 }); g.setColour (on ? col::cool : col::line); if (on) g.fillEllipse (dot); else g.drawEllipse (dot.reduced (1), 1.5f);
        g.setColour (on ? col::text : col::dim); g.setFont (font (12.5f)); g.drawFittedText (m == Comp ? juce::String ("Comp") : u8 (moduleDefs[m].name), r.withTrimmedTop (28).reduced (2, 2).toNearestInt(), Justification::centred, 1, 0.75f);
    }
}
void Chain::mouseMove (const juce::MouseEvent& e) { const auto t = u8 (moduleDefs[p.getOrder()[(size_t) slotAt (e.getPosition())]].help); if (t != getTooltip()) setTooltip (t); }
void Chain::mouseDown (const juce::MouseEvent& e)
{
    const int m = p.getOrder()[(size_t) slotAt (e.getPosition())]; mouse = e.getPosition();
    if (e.y < 30) { p.setValue (moduleDefs[m].id, p.getValue (moduleDefs[m].id) > 0.5f ? 0.0f : 1.0f); dragged = -1; } else dragged = m;
    selected = m; if (onSelect) onSelect(); repaint();
}
void Chain::mouseDrag (const juce::MouseEvent& e)
{
    mouse = e.getPosition(); if (dragged < 0) return; if (std::abs (e.getDistanceFromDragStartX()) > 8) moving = true; if (! moving) return;
    auto o = p.getOrder(); const int from = (int) (std::find (o.begin(), o.end(), dragged) - o.begin()), to = slotAt (mouse);
    if (from != to) { if (from < to) std::rotate (o.begin() + from, o.begin() + from + 1, o.begin() + to + 1); else std::rotate (o.begin() + to, o.begin() + from, o.begin() + from + 1); p.setOrder (o); }
    repaint();
}
void Chain::mouseUp (const juce::MouseEvent&) { dragged = -1; moving = false; repaint(); }

// ---------------------------------------------------------------- Résultat de l'analyse
Report::Report (VocalysProcessor& v) : p (v)
{
    all.setButtonText ("Tout appliquer"); close.setButtonText ("Fermer"); addAndMakeVisible (all); addAndMakeVisible (close); all.setToggleState (true, juce::dontSendNotification);
    all.onClick = [this] { for (int i = 0; i < (int) items.size(); ++i) apply (i); }; close.onClick = [this] { setVisible (false); }; setVisible (false);
}
void Report::show (std::vector<Suggestion> s)
{
    items = std::move (s); applied.assign (items.size(), false); buttons.clear(); int n = 0;
    for (int i = 0; i < (int) items.size(); ++i)
    { auto* b = buttons.add (new juce::TextButton ("Appliquer")); b->onClick = [this, i] { apply (i); }; addChildComponent (b); b->setVisible (! items[(size_t) i].changes.empty()); n += b->isVisible(); }
    all.setVisible (n > 1); resized(); setVisible (true); toFront (false); repaint();
}
void Report::apply (int i)
{
    if (applied[(size_t) i] || items[(size_t) i].changes.empty()) return;
    for (const auto& c : items[(size_t) i].changes) p.setValue (c.first, c.second);
    applied[(size_t) i] = true; buttons[i]->setButtonText (u8 ("Fait")); buttons[i]->setEnabled (false);
}
void Report::resized()
{
    auto r = getLocalBounds().withSizeKeepingCentre (660, 110 + 46 * juce::jmax (1, (int) items.size())).reduced (24, 16); r.removeFromTop (36);
    for (auto* b : buttons) b->setBounds (r.removeFromTop (46).removeFromRight (100).withSizeKeepingCentre (100, 30));
    r = r.removeFromBottom (32); close.setBounds (r.removeFromRight (100)); r.removeFromRight (8); all.setBounds (r.removeFromRight (140));
}
void Report::paint (juce::Graphics& g)
{
    g.fillAll (col::bg.withAlpha (0.85f)); auto r = getLocalBounds().withSizeKeepingCentre (660, 110 + 46 * juce::jmax (1, (int) items.size()));
    g.setColour (col::panel); g.fillRoundedRectangle (r.toFloat(), 10); g.setColour (col::line); g.drawRoundedRectangle (r.toFloat(), 10, 1); r = r.reduced (24, 16);
    g.setColour (col::text); g.setFont (font (20, true)); g.drawText ("Analyse de ta voix", r.removeFromTop (36), Justification::topLeft);
    for (const auto& s : items)
    {
        auto t = r.removeFromTop (46).withTrimmedRight (s.changes.empty() ? 0 : 112); g.setColour (col::text); g.setFont (font (15, true)); g.drawText (u8 (s.title.c_str()), t.removeFromTop (22), Justification::bottomLeft);
        g.setColour (col::dim); g.setFont (font (13)); g.drawFittedText (u8 (s.why.c_str()), t.removeFromTop (20), Justification::centredLeft, 1, 0.75f);
    }
}

// ---------------------------------------------------------------- Fenêtre
VocalysEditor::VocalysEditor (VocalysProcessor& v)
    : AudioProcessorEditor (v), report (v), p (v), body (*this), chain (v), inKnob (v.apvts, "inGain", u8 ("Entrée"), " dB"), outKnob (v.apvts, "outGain", "Sortie", " dB")
{
    setLookAndFeel (&look); addAndMakeVisible (body); body.setBounds (0, 0, W, H);
    for (auto* c : std::initializer_list<juce::Component*> { &chain, &in, &out, &preset, &prev, &next, &save, &simple, &advanced, &analyse, &keyAuto, &relisten, &live, &listen, &bypass, &moduleOn, &key, &scale, &inKnob, &outKnob }) body.addAndMakeVisible (c);
    body.addChildComponent (report);

    prev.setButtonText ("<"); next.setButtonText (">"); save.setButtonText ("Enregistrer"); simple.setButtonText ("Simple"); advanced.setButtonText (u8 ("Avancé")); analyse.setButtonText ("Analyser ma voix");
    keyAuto.setButtonText ("Auto"); relisten.setButtonText (u8 ("Réécouter")); live.setButtonText ("Direct"); listen.setButtonText (u8 ("Écoute du beat")); bypass.setButtonText ("Bypass"); moduleOn.setButtonText (u8 ("Activé"));
    prev.setTitle (u8 ("Préréglage précédent")); next.setTitle (u8 ("Préréglage suivant"));
    relisten.setTooltip (u8 ("Oublie la tonalité trouvée et recommence l'écoute")); live.setTooltip (u8 ("Retard réduit pour s'enregistrer en s'écoutant. L'autotune devient moins précis sur les voix très graves."));
    listen.setTooltip (u8 ("À activer sur une 2e copie de Vocalys posée sur la piste du beat : elle trouve la tonalité et la donne aux pistes de voix, sans toucher au son.")); bypass.setTooltip (u8 ("Compare avec la voix d'origine"));
    analyse.setTooltip (u8 ("Lance la lecture, puis clique : 8 secondes de voix suffisent."));
    preset.onClick = [this] { presetMenu(); }; prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); }; save.onClick = [this] { savePreset(); };
    simple.onClick = [this] { setAdvanced (false); }; advanced.onClick = [this] { setAdvanced (true); }; relisten.onClick = [this] { p.relisten(); };
    analyse.onClick = [this] { if (p.analysisState == 2) p.stopAnalysis(); else p.startAnalysis(); };
    for (auto* n : noteNames) key.addItem (u8 (n), key.getNumItems() + 1);
    scale.addItemList ({ "Majeur", "Mineur", "Chromatique" }, 1); key.setTitle (u8 ("Tonalité")); scale.setTitle ("Gamme");
    keyAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "key", key); scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "scale", scale);
    for (auto& b : { std::pair<juce::TextButton*, const char*> { &keyAuto, "keyAuto" }, { &live, "live" }, { &listen, "role" }, { &bypass, "bypass" } })
    { b.first->setClickingTogglesState (true); buttonAtts.add (new juce::AudioProcessorValueTreeState::ButtonAttachment (p.apvts, b.second, *b.first)); }
    moduleOn.setClickingTogglesState (true);

    const std::pair<const char*, const char*> e[] = { { "tuneSpeed", "Vitesse autotune" }, { "airAmt", "Brillance" }, { "cpRatio", "Compression" }, { "dbMix", "Largeur" }, { "dlMix", "Delay" }, { "rvMix", "Reverb" } };
    for (const auto& k : e) { easy.add (new Knob (p.apvts, k.first, u8 (k.second), u8 (paramDefs[findParam (k.first)].unit))); body.addAndMakeVisible (easy.getLast()); }
    // En mode simple, tourner un bouton allume l'effet correspondant
    for (int i = 0; i < easy.size(); ++i) { const auto id = moduleDefs[paramDefs[findParam (e[i].first)].module].id; easy[i]->slider.onDragStart = [this, id] { if (p.getValue (id) < 0.5f) p.setValue (id, 1); }; }
    chain.onSelect = [this] { buildKnobs(); };
    for (int i = 0; i < numPresets; ++i) if (u8 (presets[i].name) == p.presetName) factory = i;
    buildKnobs(); setAdvanced (p.apvts.state.getProperty ("advanced", false));
    const float z = juce::jlimit (0.75f, 2.0f, (float) p.apvts.state.getProperty ("zoom", 1.0f));   // lu avant : les limites changent déjà la taille
    setResizable (true, true); setResizeLimits (W * 3 / 4, H * 3 / 4, W * 2, H * 2); getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (juce::roundToInt (W * z), juce::roundToInt (H * z)); startTimerHz (30);
}
VocalysEditor::~VocalysEditor() { stopTimer(); setLookAndFeel (nullptr); }
void VocalysEditor::paint (juce::Graphics& g) { g.fillAll (col::bg); }
void VocalysEditor::resized() { const float z = (float) getWidth() / W; body.setTransform (juce::AffineTransform::scale (z)); p.apvts.state.setProperty ("zoom", z, nullptr); }
void VocalysEditor::setAdvanced (bool a) { isAdvanced = a; p.apvts.state.setProperty ("advanced", a, nullptr); simple.setToggleState (! a, juce::dontSendNotification); advanced.setToggleState (a, juce::dontSendNotification); layoutBody(); }
void VocalysEditor::select (int m) { chain.selected = m; buildKnobs(); chain.repaint(); }
void VocalysEditor::buildKnobs()
{
    knobs.clear(); moduleAtt.reset(); moduleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, moduleDefs[chain.selected].id, moduleOn);
    for (const auto& d : paramDefs) if (d.module == chain.selected) { knobs.add (new Knob (p.apvts, d.id, u8 (d.name), u8 (d.unit))); body.addAndMakeVisible (knobs.getLast()); }
    report.toFront (false); layoutBody();
}
void VocalysEditor::layoutBody()
{
    // En-tête
    prev.setBounds (190, 16, 30, 34); preset.setBounds (224, 16, 230, 34); next.setBounds (458, 16, 30, 34); save.setBounds (496, 16, 96, 34);
    simple.setBounds (690, 16, 78, 34); advanced.setBounds (772, 16, 78, 34); bypass.setBounds (862, 16, 78, 34);
    // Tonalité et outils
    keyAuto.setBounds (116, 88, 60, 30); key.setBounds (184, 88, 78, 30); scale.setBounds (268, 88, 124, 30); relisten.setBounds (184, 88, 100, 30);
    analyse.setBounds (520, 86, 170, 34); live.setBounds (712, 88, 80, 30); listen.setBounds (800, 88, 124, 30);
    // Niveaux
    inKnob.setBounds (24, 150, 92, 112); in.setBounds (60, 276, 20, 286); outKnob.setBounds (844, 150, 92, 112); out.setBounds (880, 276, 20, 286);
    chain.setVisible (isAdvanced); moduleOn.setVisible (isAdvanced); chain.setBounds (140, 150, 680, 64); moduleOn.setBounds (716, 236, 88, 30);
    for (auto* k : easy) k->setVisible (! isAdvanced);
    for (auto* k : knobs) k->setVisible (isAdvanced);
    for (int i = 0; i < easy.size(); ++i) easy[i]->setBounds (156 + (i % 3) * 218, 214 + (i / 3) * 176, 212, 164);
    const int n = knobs.size(), w = juce::jmin (210, 648 / juce::jmax (1, n));
    for (int i = 0; i < n; ++i) knobs[i]->setBounds (480 - n * w / 2 + i * w, 330, w, juce::jmin (190, w + 44));
    report.setBounds (0, 0, W, H); body.repaint();
}
void VocalysEditor::draw (juce::Graphics& g)
{
    g.fillAll (col::bg); g.setColour (col::text); g.setFont (font (25, true)); g.drawText ("Vocalys", 24, 14, 150, 38, Justification::centredLeft);
    auto box = [&g] (int x, int y, int w, int h) { g.setColour (col::panel); g.fillRoundedRectangle (Rectangle<int> (x, y, w, h).toFloat(), 9); };
    box (16, 72, 928, 62); box (16, 144, 108, 440); box (836, 144, 108, 440);
    g.setColour (col::dim); g.setFont (font (14)); g.drawText (u8 ("Tonalité"), 32, 88, 80, 30, Justification::centredLeft);
    const int k = p.effectiveKey(); const bool autoKey = p.getValue ("keyAuto") > 0.5f;
    if (autoKey)
    {
        g.setColour (k < 0 ? col::dim : col::cool); g.setFont (font (16, true));
        const auto t = k < 0 ? (p.keyProgress > 0 ? u8 ("Écoute… ") + juce::String (juce::roundToInt (p.keyProgress * 100)) + " %" : u8 ("Lance la lecture")) : u8 (noteNames[k % 12]) + (k >= 12 ? " mineur" : " majeur");
        g.drawText (t, 296, 80, 200, 24, Justification::centredLeft);
        if (k >= 0) { g.setColour (col::dim); g.setFont (font (12)); g.drawText (p.isListener() ? u8 ("donnée aux pistes de voix") : p.keyFromBeat() ? u8 ("trouvée sur le beat") : u8 ("trouvée sur cette piste"), 296, 104, 200, 18, Justification::centredLeft); }
    }
    if (p.isListener())
    {
        box (132, 144, 696, 440); g.setColour (col::text); g.setFont (font (20, true)); g.drawText (u8 ("Cette copie écoute le beat"), 132, 310, 696, 30, Justification::centred);
        g.setColour (col::dim); g.setFont (font (15)); g.drawText (u8 ("Le son n'est pas modifié. Désactive « Écoute du beat » pour traiter une voix."), 132, 342, 696, 24, Justification::centred); return;
    }
    const float ni = p.noteIn; auto note = [] (float m) { const int n = juce::roundToInt (m); return u8 (noteNames[(n % 12 + 12) % 12]) + juce::String (n / 12 - 1); };
    const auto noteText = ni > 0 ? u8 ("Tu chantes ") + note (ni) + u8 (" → ") + note (p.noteOut) : juce::String();
    if (! isAdvanced)
    {
        box (132, 144, 696, 440); g.setColour (col::text); g.setFont (font (17, true)); g.drawText (p.presetName, 156, 156, 360, 30, Justification::centredLeft); g.setColour (col::cool); g.setFont (font (14)); g.drawText (noteText, 520, 156, 284, 30, Justification::centredRight); return;
    }
    box (132, 224, 696, 360); const auto& d = moduleDefs[chain.selected]; g.setColour (col::text); g.setFont (font (20, true)); g.drawText (u8 (d.name), 156, 236, 300, 30, Justification::centredLeft);
    g.setColour (col::dim); g.setFont (font (14)); g.drawText (u8 (d.help), 156, 266, 540, 22, Justification::centredLeft);
    juce::String info; if (chain.selected == Tune) info = noteText; if (chain.selected == Comp) info = u8 ("Réduction : ") + juce::String (-p.reduction.load(), 1) + " dB";
    g.setColour (col::cool); g.drawText (info, 156, 544, 648, 24, Justification::centred);
}
void VocalysEditor::timerCallback()
{
    in.feed (p.inPeak.exchange (0)); out.feed (p.outPeak.exchange (0)); preset.setButtonText (p.presetName);
    const bool a = p.getValue ("keyAuto") > 0.5f, l = p.isListener(); key.setVisible (! a); scale.setVisible (! a); relisten.setVisible (a); key.setEnabled (juce::roundToInt (p.getValue ("scale")) != Chromatic);
    const int st = p.analysisState; analyse.setButtonText (st == 1 || st == 2 ? u8 ("J'écoute… ") + juce::String (juce::roundToInt (p.analysisProgress() * 100)) + " %" : "Analyser ma voix"); analyse.setToggleState (st == 1 || st == 2, juce::dontSendNotification);
    if (st == 4) { p.analysisState = 0; report.show (p.analysisReport()); }
    analyse.setEnabled (! l); for (auto* k : easy) k->setVisible (! l && ! isAdvanced); for (auto* k : knobs) k->setVisible (! l && isAdvanced); chain.setVisible (! l && isAdvanced); moduleOn.setVisible (! l && isAdvanced);
    if (isAdvanced) chain.repaint();
    body.repaint (132, 72, 696, 512);
}
void VocalysEditor::step (int d) { factory = (factory + d + numPresets) % numPresets; p.loadFactory (factory); body.repaint(); }
void VocalysEditor::presetMenu()
{
    juce::PopupMenu m; m.setLookAndFeel (&look); juce::StringArray cats;
    for (const auto& x : presets) cats.addIfNotAlreadyThere (u8 (x.cat));
    for (const auto& c : cats)
    {
        juce::PopupMenu sub; bool here = false;
        for (int i = 0; i < numPresets; ++i) if (u8 (presets[i].cat) == c) { const bool on = u8 (presets[i].name) == p.presetName; here = here || on; sub.addItem (i + 1, u8 (presets[i].name), true, on); }
        m.addSubMenu (c, sub, true, nullptr, here);
    }
    auto files = VocalysProcessor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.vocalys"); files.sort(); juce::PopupMenu mine;
    for (int i = 0; i < files.size(); ++i) mine.addItem (1001 + i, files[i].getFileNameWithoutExtension());
    m.addSeparator(); m.addSubMenu (u8 ("Mes préréglages"), mine, ! files.isEmpty()); m.addItem (900, u8 ("Ouvrir le dossier (pour les partager)"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (preset), [safe = juce::Component::SafePointer<VocalysEditor> (this), files] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 900) { auto f = VocalysProcessor::presetFolder(); f.createDirectory(); f.revealToUser(); }
        else if (r > 1000) safe->p.loadPreset (files[r - 1001]); else { safe->factory = r - 1; safe->p.loadFactory (r - 1); }
    });
}
void VocalysEditor::savePreset()
{
    dialog = std::make_unique<juce::AlertWindow> (u8 ("Enregistrer le préréglage"), u8 ("Donne-lui un nom :"), juce::MessageBoxIconType::NoIcon, this); dialog->setLookAndFeel (&look);
    dialog->addTextEditor ("nom", p.presetName + " perso"); dialog->addButton ("Enregistrer", 1, juce::KeyPress (juce::KeyPress::returnKey)); dialog->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<VocalysEditor> (this)] (int r)
    {
        if (safe == nullptr) return; const auto n = juce::File::createLegalFileName (safe->dialog->getTextEditorContents ("nom").trim());
        safe->dialog->setVisible (false); if (r != 1 || n.isEmpty()) return;
        auto f = VocalysProcessor::presetFolder().getChildFile (n + ".vocalys"); if (f.exists()) f = f.getNonexistentSibling();   // n'écrase jamais
        if (! safe->p.savePreset (f)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Vocalys", u8 ("Impossible d'écrire dans ") + f.getFullPathName());
    }));
}
