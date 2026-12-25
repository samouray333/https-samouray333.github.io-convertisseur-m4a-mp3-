#include "Plugin.h"
#include "Editor.h"
using namespace vq;
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

static juce::uint64 pack (const Order& o) { juce::uint64 v = 0; for (int i = 0; i < NumModules; ++i) v |= (juce::uint64) o[(size_t) i] << (4 * i); return v; }
static Order unpack (juce::uint64 v) { Order o; for (int i = 0; i < NumModules; ++i) o[(size_t) i] = (int) ((v >> (4 * i)) & 15); return o; }
static juce::String orderText (const Order& o) { juce::StringArray a; for (int m : o) a.add (moduleDefs[m].id); return a.joinIntoString (","); }
static Order orderFrom (const juce::String& t)
{
    const auto a = juce::StringArray::fromTokens (t, ",", ""); Order o; o.fill (-1);
    if (a.size() == NumModules) for (int i = 0; i < NumModules; ++i) o[(size_t) i] = findModule (a[i].toRawUTF8());
    return validOrder (o) ? o : defaultOrder();
}

APVTS::ParameterLayout VocalysProcessor::layout()
{
    APVTS::ParameterLayout l; using namespace juce;
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "inGain", 1 }, u8 ("Entrée"), NormalisableRange<float> (-24, 24, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "outGain", 1 }, "Sortie", NormalisableRange<float> (-24, 24, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    StringArray notes; for (auto* n : noteNames) notes.add (u8 (n));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "keyAuto", 1 }, u8 ("Tonalité automatique"), true));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, u8 ("Tonalité"), notes, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Gamme", StringArray { "Majeur", "Mineur", "Chromatique" }, 2));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "live", 1 }, "Enregistrement direct", false, AudioParameterBoolAttributes().withAutomatable (false)));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "role", 1 }, u8 ("Écoute du beat"), false, AudioParameterBoolAttributes().withAutomatable (false)));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    for (const auto& m : moduleDefs) l.add (std::make_unique<AudioParameterBool> (ParameterID { m.id, 1 }, u8 (m.name), m.defaultOn));
    for (int i = 0; i < NumParams; ++i)
    {
        const auto& d = paramDefs[i]; NormalisableRange<float> r (d.min, d.max, d.step);
        if (d.log) r.setSkewForCentre (std::sqrt (d.min * d.max));
        auto at = AudioParameterFloatAttributes().withLabel (u8 (d.unit).trim());
        if (i == DlDiv) at = at.withStringFromValueFunction ([] (float v, int) { return u8 (delayNames[jlimit (0, 6, roundToInt (v))]); })
                              .withValueFromStringFunction ([] (const String& t) { for (int k = 0; k < 7; ++k) if (u8 (delayNames[k]) == t) return (float) k; return t.getFloatValue(); });
        else { const int dec = d.step >= 1 ? 0 : d.step >= 0.1f ? 1 : 2; at = at.withStringFromValueFunction ([dec] (float v, int) { return dec == 0 ? String (roundToInt (v)) : String (v, dec); }); }
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { d.id, 1 }, u8 (moduleDefs[d.module].name) + " " + u8 (d.name), r, d.def, at));
    }
    return l;
}

VocalysProcessor::VocalysProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo()).withOutput ("Output", juce::AudioChannelSet::stereo())),
      apvts (*this, nullptr, "Vocalys", layout())
{
    for (int i = 0; i < NumParams; ++i) raw[i] = apvts.getRawParameterValue (paramDefs[i].id);
    for (int i = 0; i < NumModules; ++i) onRaw[i] = apvts.getRawParameterValue (moduleDefs[i].id);
    role = apvts.getRawParameterValue ("role"); live = apvts.getRawParameterValue ("live"); inGain = apvts.getRawParameterValue ("inGain"); outGain = apvts.getRawParameterValue ("outGain");
    keyAuto = apvts.getRawParameterValue ("keyAuto"); key = apvts.getRawParameterValue ("key"); scale = apvts.getRawParameterValue ("scale"); bypass = apvts.getRawParameterValue ("bypass");
    packedOrder = pack (defaultOrder());
}
VocalysProcessor::~VocalysProcessor() { cancelPendingUpdate(); setListening (false); }

void VocalysProcessor::setListening (bool b)
{
    if (counted.exchange (b) == b) return;
    if (b) ++SharedKey::get().listeners; else if (--SharedKey::get().listeners == 0) SharedKey::get().value = -1;
}
bool VocalysProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto i = l.getMainInputChannelSet(), o = l.getMainOutputChannelSet(); const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo();
    return (i == s && o == s) || (i == m && (o == m || o == s));
}
int VocalysProcessor::effectiveKey() const
{
    if (keyAuto->load() > 0.5f) { const int s = SharedKey::get().value; return s >= 0 && ! isListener() ? s : foundKey.load(); }
    const int sc = juce::roundToInt (scale->load()); return sc == Chromatic ? 24 : juce::roundToInt (key->load()) + (sc == Minor ? 12 : 0);
}
void VocalysProcessor::fill (Settings& s) const
{
    for (int i = 0; i < NumParams; ++i) s.p[i] = raw[i]->load();
    for (int i = 0; i < NumModules; ++i) s.on[i] = onRaw[i]->load() > 0.5f;
    const auto o = unpack (packedOrder); if (validOrder (o)) s.order = o;
    s.inDb = inGain->load(); s.outDb = outGain->load(); s.live = live->load() > 0.5f;
    // Tonalité inconnue : toutes les notes sont permises, pour ne jamais tirer vers une fausse note
    const int k = effectiveKey(); s.key = k < 0 ? 0 : k % 12; s.scale = k < 0 || k >= 24 ? Chromatic : k >= 12 ? Minor : Major;
}
void VocalysProcessor::prepareToPlay (double rate, int block)
{
    sr = rate; fill (settings); engine.prepare (sr, settings); wasLive = settings.live; wasListener = isListener();
    keys.prepare (sr); analyzer.prepare (sr); if (analysisState == 2 || analysisState == 3) analysisState = 1;
    scratch.setSize (2, juce::jmax (32, block)); dry.setSize (2, juce::jmax (32, block));
    for (auto& d : dryLine) d.prepare ((int) (0.03 * sr) + 64);
    bypassMix = bypass->load(); latency = wasListener ? 0 : engine.latency(); setLatencySamples (latency); setListening (wasListener);
}
void VocalysProcessor::handleAsyncUpdate() { setLatencySamples (latency); setListening (isListener()); }

void VocalysProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { render (b, bypass->load() > 0.5f); }
void VocalysProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { render (b, true); }

void VocalysProcessor::render (juce::AudioBuffer<float>& buf, bool bypassed)
{
    juce::ScopedNoDenormals nd; const int total = buf.getNumSamples(), nIn = getTotalNumInputChannels(), nOut = getTotalNumOutputChannels();
    if (total == 0 || nOut == 0 || nIn == 0) return;
    fill (settings); const bool listener = isListener();
    if (settings.live != wasLive || listener != wasListener)
    {
        // La latence change : on repart d'une chaîne propre (seul cas où le fil audio réserve de la mémoire)
        if (settings.live != wasLive) engine.prepare (sr, settings);
        wasLive = settings.live; wasListener = listener; latency = listener ? 0 : engine.latency(); triggerAsyncUpdate();
    }
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto bpm = pos->getBpm()) settings.bpm = juce::jlimit (30.0, 400.0, *bpm);
    if (relistenFlag.exchange (false)) { keys.reset(); foundKey = -1; if (listener) SharedKey::get().value = -1; }
    if (analysisState == 1) { analyzer.restart(); voiced = 0; analysisState = 2; }
    int st = 3; if (analysisState.compare_exchange_strong (st, 4)) {}

    float pin = 0, pout = 0; const int cap = scratch.getNumSamples(), lat = engine.latency();
    for (int at = 0; at < total; at += cap)
    {
        const int n = juce::jmin (cap, total - at); auto* L = scratch.getWritePointer (0); auto* R = scratch.getWritePointer (1); auto* dL = dry.getWritePointer (0); auto* dR = dry.getWritePointer (1);
        juce::FloatVectorOperations::copy (L, buf.getReadPointer (0, at), n); juce::FloatVectorOperations::copy (R, buf.getReadPointer (nIn > 1 ? 1 : 0, at), n);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (L[i] + R[i]); pin = std::max (pin, std::abs (m)); keys.push (std::isfinite (m) ? m : 0.0f);
            if (analysisState == 2) { analyzer.push (m); if (analyzer.done()) analysisState = 4; }
            dryLine[0].push (L[i]); dryLine[1].push (R[i]); dL[i] = dryLine[0].back (lat); dR[i] = dryLine[1].back (lat);
        }
        if (! listener)
        {
            engine.process (L, R, n, settings); const float t = bypassed ? 1.0f : 0.0f, k = (float) (1 / (0.01 * sr));
            for (int i = 0; i < n; ++i)
            {
                if (bypassMix != t) bypassMix = juce::jlimit (0.0f, 1.0f, bypassMix + (t > bypassMix ? k : -k));
                L[i] += bypassMix * (dL[i] - L[i]); R[i] += bypassMix * (dR[i] - R[i]);
            }
        }
        for (int i = 0; i < n; ++i) pout = std::max (pout, std::max (std::abs (L[i]), std::abs (R[i])));
        if (nOut == 1) { auto* o = buf.getWritePointer (0, at); for (int i = 0; i < n; ++i) o[i] = 0.5f * (L[i] + R[i]); }
        else { buf.copyFrom (0, at, L, n); buf.copyFrom (1, at, R, n); }
    }
    voiced = analyzer.voicedFrames(); keyProgress = keys.progress();
    if (keys.key >= 0) { foundKey = keys.key + (keys.scale == 1 ? 12 : 0); if (listener) SharedKey::get().value = foundKey.load(); }
    inPeak = std::max (inPeak.load(), pin); outPeak = std::max (outPeak.load(), pout); reduction = listener ? 0 : engine.reduction;
    noteIn = settings.on[Tune] && ! listener ? engine.detected() : 0; noteOut = engine.target();
}

void VocalysProcessor::setValue (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
}
Order VocalysProcessor::getOrder() const { return unpack (packedOrder); }
void VocalysProcessor::setOrder (const Order& o) { if (validOrder (o)) { packedOrder = pack (o); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); } }
void VocalysProcessor::resetToDefaults()
{
    for (const auto& d : paramDefs) setValue (d.id, d.def);
    for (const auto& m : moduleDefs) setValue (m.id, m.defaultOn ? 1.0f : 0.0f);
    setOrder (defaultOrder());
}
void VocalysProcessor::resetSound() { resetToDefaults(); presetName = "Voix propre"; }
void VocalysProcessor::loadFactory (int i)
{
    if (i < 0 || i >= numPresets) return;
    resetToDefaults(); parsePreset (presets[i].values, [this] (const std::string& id, float v) { setValue (id, v); }); presetName = u8 (presets[i].name);
}
juce::File VocalysProcessor::presetFolder() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("QMtech").getChildFile ("Vocalys").getChildFile ("Presets"); }
bool VocalysProcessor::savePreset (const juce::File& f)
{
    juce::XmlElement x ("VocalysPreset"); x.setAttribute ("order", orderText (getOrder()));
    for (const auto& d : paramDefs) x.setAttribute (d.id, getValue (d.id));
    for (const auto& m : moduleDefs) x.setAttribute (m.id, getValue (m.id));
    f.getParentDirectory().createDirectory(); if (! x.writeTo (f)) return false;
    presetName = f.getFileNameWithoutExtension(); return true;
}
bool VocalysProcessor::loadPreset (const juce::File& f)
{
    const auto x = juce::parseXML (f); if (x == nullptr || ! x->hasTagName ("VocalysPreset")) return false;
    resetToDefaults(); setOrder (orderFrom (x->getStringAttribute ("order")));
    for (const auto& d : paramDefs) if (x->hasAttribute (d.id)) setValue (d.id, juce::jlimit (d.min, d.max, (float) x->getDoubleAttribute (d.id)));
    for (const auto& m : moduleDefs) if (x->hasAttribute (m.id)) setValue (m.id, x->getDoubleAttribute (m.id) > 0.5 ? 1.0f : 0.0f);
    presetName = f.getFileNameWithoutExtension(); return true;
}
void VocalysProcessor::getStateInformation (juce::MemoryBlock& mb)
{
    auto s = apvts.copyState(); s.setProperty ("order", orderText (getOrder()), nullptr); s.setProperty ("preset", presetName, nullptr);
    s.setProperty ("foundKey", effectiveKey() >= 24 ? foundKey.load() : (keyAuto->load() > 0.5f ? effectiveKey() : foundKey.load()), nullptr);
    if (auto x = s.createXml()) copyXmlToBinary (*x, mb);
}
void VocalysProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return;
    auto s = juce::ValueTree::fromXml (*x); setOrder (orderFrom (s["order"].toString())); presetName = s.getProperty ("preset", "Voix propre").toString();
    foundKey = juce::jlimit (-1, 23, (int) s.getProperty ("foundKey", -1)); apvts.replaceState (s);
}
juce::AudioProcessorEditor* VocalysProcessor::createEditor() { return new VocalysEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalysProcessor(); }
