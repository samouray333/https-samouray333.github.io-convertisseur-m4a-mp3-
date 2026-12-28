#include "Processor.h"
#include "Editor.h"
using namespace juce;

StringArray choicesFor (P::Id i)
{
    switch (i)
    {
        case P::tune_key: return { "Do", U ("Do♯"), U ("Ré"), U ("Mi♭"), "Mi", "Fa", U ("Fa♯"), "Sol", U ("La♭"), "La", U ("Si♭"), "Si" };
        case P::tune_scl: return { "Chromatique", "Majeur", "Mineur", "Penta majeure", "Penta mineure" };
        case P::comp_sty: return { "Lisse", "Punch", "Agressif" };
        case P::rev_typ: return { "Plaque", "Chambre", "Hall", "Caverne" };
        case P::dly_div: return { "1/32", "1/16", "1/8 T", "1/16 .", "1/8", "1/4 T", "1/8 .", "1/4", "1/2" };
        case P::harm_typ: return { "Tierce haute", "Tierce basse", "Tierces haut + bas", "Quinte", "Accord", "Octaves" };
        default: return {};
    }
}

AudioProcessorValueTreeState::ParameterLayout TimbrysProcessor::layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto bypass = [&l] { l.add (std::make_unique<AudioParameterBool> (ParameterID ("bypass", 1), "Bypass", false)); };
    for (int i = 0; i < P::count; ++i)
    {
        if (i == P::firstV2) bypass(); // garde l'ordre de la 1.1 pour les logiciels qui repèrent les paramètres par numéro
        const auto& p = P::info[i]; const ParameterID id (p.id, i < P::firstV2 ? 1 : 2); const auto name = U (p.name);
        if (p.type == 1) l.add (std::make_unique<AudioParameterBool> (id, name, p.def > 0.5f));
        else if (p.type == 2) l.add (std::make_unique<AudioParameterChoice> (id, name, choicesFor ((P::Id) i), (int) p.def));
        else
        {
            NormalisableRange<float> r (p.min, p.max); if (p.centre > 0) r.setSkewForCentre (p.centre);
            const String u (p.unit); const bool fine = u == "dB" || u == "s";
            l.add (std::make_unique<AudioParameterFloat> (id, name, r, p.def, AudioParameterFloatAttributes().withLabel (u)
                .withStringFromValueFunction ([fine, u] (float v, int) { if (std::abs (v) < 0.005f) v = 0; if (u == "Hz" && v >= 1000) return String (v / 1000, 1) + " kHz"; return String (v, fine ? 1 : 0) + (u.isEmpty() ? "" : " " + u); })
                .withValueFromStringFunction ([] (const String& s) { const auto t = s.replaceCharacter (',', '.'); return t.getFloatValue() * (t.containsIgnoreCase ("k") ? 1000.0f : 1.0f); })));
        }
    }
    return l;
}

TimbrysProcessor::TimbrysProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)),
      tree (*this, &undo, "Timbrys", layout())
{
    for (size_t i = 0; i < P::count; ++i) raw[i] = tree.getRawParameterValue (P::info[i].id);
    rawByp = tree.getRawParameterValue ("bypass"); startTimerHz (15);
}
TimbrysProcessor::~TimbrysProcessor() { stopTimer(); }

bool TimbrysProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto i = b.getMainInputChannelSet(), o = b.getMainOutputChannelSet();
    return (o == AudioChannelSet::stereo() && (i == AudioChannelSet::mono() || i == AudioChannelSet::stereo())) || (o == AudioChannelSet::mono() && i == AudioChannelSet::mono());
}

void TimbrysProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr, block); spare.assign ((size_t) jmax (block, 32), 0.0f); learn = idle; learnBuf.assign ((size_t) (sr * 10), 0.0f); learnPos = 0;
    wantedLatency = engine.latency (raw[P::tune_on]->load() > 0.5f, raw[P::live]->load() > 0.5f); setLatencySamples (wantedLatency);
}

void TimbrysProcessor::run (AudioBuffer<float>& b, bool forceBypass)
{
    ScopedNoDenormals nd; const int total = b.getNumSamples(); if (total == 0 || spare.empty()) return;
    double bpm = 120; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto t = pos->getBpm()) bpm = *t;
    bpmNow = bpm;
    P::Values v; for (size_t i = 0; i < P::count; ++i) v[i] = raw[i]->load (std::memory_order_relaxed);
    wantedLatency = engine.latency (v[P::tune_on] > 0.5f, v[P::live] > 0.5f);
    const int ins = getMainBusNumInputChannels(), outs = getMainBusNumOutputChannels();
    if (outs > 1 && ins == 1) b.copyFrom (1, 0, b, 0, 0, total);
    for (int o = 0; o < total;)
    {
        const int n = jmin (total - o, (int) spare.size()); float* l = b.getWritePointer (0) + o; float* r;
        if (outs > 1) r = b.getWritePointer (1) + o; else { r = spare.data(); FloatVectorOperations::copy (r, l, n); }
        if (learn == listening && b.getMagnitude (0, o, n) > 3.0e-5f)
        {
            const int m = jmin (n, (int) learnBuf.size() - learnPos); for (int i = 0; i < m; ++i) learnBuf[(size_t) (learnPos + i)] = 0.5f * (l[i] + r[i]);
            learnPos += m; learnProgress = (float) learnPos / (float) learnBuf.size(); if (learnPos >= (int) learnBuf.size()) learn = ready;
        }
        tapIn.push (l, r, n); engine.process (l, r, n, v, bpm, forceBypass || rawByp->load() > 0.5f); tapOut.push (l, r, n);
        if (outs == 1) for (int i = 0; i < n; ++i) l[i] = 0.5f * (l[i] + r[i]);
        o += n;
    }
    for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, total);
}
void TimbrysProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer&) { run (b, false); }
void TimbrysProcessor::processBlockBypassed (AudioBuffer<float>& b, MidiBuffer&) { run (b, true); }

void TimbrysProcessor::timerCallback()
{
    if (wantedLatency != getLatencySamples()) setLatencySamples (wantedLatency);
    if (learn == ready) { applyLearn (learnBuf.data(), (int) learnBuf.size(), getSampleRate()); learn = idle; }
}

void TimbrysProcessor::setParam (P::Id i, float v)
{
    if (auto* p = tree.getParameter (P::info[i].id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
}

//============================================================================== Réglage auto
void TimbrysProcessor::startLearn() { learn = idle; learnPos = 0; learnProgress = 0; learnMessage = {}; if (! learnBuf.empty()) learn = listening; }

bool TimbrysProcessor::applyLearn (const float* x, int n, double sr)
{
    constexpr int order = 12, N = 1 << order; const int frames = n / N; std::vector<float> lev; lev.reserve ((size_t) frames);
    for (int f = 0; f < frames; ++f) { double e = 0; for (int i = 0; i < N; ++i) { const float q = x[f * N + i]; e += q * q; } lev.push_back ((float) (10 * std::log10 (e / N + 1.0e-10))); }
    auto sorted = lev; std::sort (sorted.begin(), sorted.end());
    if (sorted.size() < 8) { learnMessage = U ("Pas assez de signal"); return false; }
    const float floorDb = sorted[sorted.size() / 20], top = sorted[sorted.size() * 95 / 100], gateAt = jmax (top - 22.0f, floorDb + 6.0f);
    if (top < -55) { learnMessage = U ("Voix trop faible : rapproche le micro ou monte le gain"); return false; }

    juce::dsp::FFT fft (order); juce::dsp::WindowingFunction<float> win (N, juce::dsp::WindowingFunction<float>::hann, false);
    std::vector<double> psd (N / 2, 0.0); std::vector<float> tmp (N * 2), sib; double rms = 0; int voiced = 0;
    auto band = [&] (auto& p, double a, double b) { const int i0 = jmax (1, (int) (a * N / sr)), i1 = jmin (N / 2 - 1, (int) (b * N / sr)); double s = 0; for (int i = i0; i <= i1; ++i) s += (double) p[(size_t) i]; return 10 * std::log10 (s / jmax (1, i1 - i0 + 1) + 1.0e-14); };
    for (int f = 0; f < frames; ++f)
    {
        if (lev[(size_t) f] < gateAt && lev[(size_t) f] < top - 3) continue;
        std::fill (tmp.begin(), tmp.end(), 0.0f); std::copy (x + f * N, x + (f + 1) * N, tmp.begin()); win.multiplyWithWindowingTable (tmp.data(), N); fft.performFrequencyOnlyForwardTransform (tmp.data());
        for (int i = 0; i < N / 2; ++i) { tmp[(size_t) i] *= tmp[(size_t) i]; psd[(size_t) i] += tmp[(size_t) i]; }
        sib.push_back ((float) (band (tmp, 5000, 10000) - band (tmp, 300, 2000))); rms += std::pow (10.0, lev[(size_t) f] * 0.1); ++voiced;
    }
    if (voiced * N < sr * 1.5) { learnMessage = U ("Pas assez de voix : chante ou parle en continu"); return false; }
    const double ref = band (psd, 600, 2000), rmsDb = 10 * std::log10 (rms / voiced); std::sort (sib.begin(), sib.end()); const float sibTop = sib[sib.size() * 9 / 10];

    // Hauteur médiane pour placer le coupe-bas juste sous la voix
    tdsp::Pitch pit; pit.prepare ((float) sr); std::vector<float> f0s; for (int i = 0; i < n; ++i) if (pit.push (x[i]) && pit.f0 > 0) f0s.push_back (pit.f0);
    float lowF0 = 130; if (f0s.size() > 20) { std::sort (f0s.begin(), f0s.end()); lowF0 = f0s[f0s.size() / 10]; }

    undo.beginNewTransaction (U ("Réglage auto"));
    // Écart à une balance de voix mixée type, corrigé à moitié et borné
    auto fix = [&] (double a, double b, double goal, float lo, float hi) { return jlimit (lo, hi, (float) (0.5 * (goal - (band (psd, a, b) - ref)))); };
    setParam (P::in, jlimit (-18.0f, 24.0f, (float) (-20 - rmsDb))); const float gain = getParam (P::in);
    setParam (P::bal, 0); setParam (P::lvl, 70); setParam (P::eq_on, 1); setParam (P::hpf, jlimit (50.0f, 160.0f, lowF0 * 0.7f)); setParam (P::body_f, jlimit (100.0f, 350.0f, lowF0 * 1.3f));
    setParam (P::body, fix (lowF0, lowF0 * 2.0, 9, -4, 4)); setParam (P::mud, fix (300, 600, 7, -5, 2)); setParam (P::pres, fix (2500, 5000, -10, -3, 5)); setParam (P::air, fix (9000, 15000, -20, -2, 6));
    setParam (P::dees_on, 1); setParam (P::dees, jlimit (10.0f, 65.0f, 40 + 2.5f * (sibTop + 8)));
    const float dyn = top - sorted[sorted.size() / 2]; setParam (P::comp_on, 1); setParam (P::comp, jlimit (35.0f, 68.0f, 42 + 2 * dyn));
    const bool noisy = floorDb + gain > -62 && floorDb < gateAt - 8; setParam (P::gate_on, noisy ? 1.0f : 0.0f); if (noisy) setParam (P::gate_thr, jlimit (-70.0f, -32.0f, floorDb + gain + 12));
    learnMessage = U ("Voix analysée, réglages appliqués"); presetName = U ("Réglage auto"); return true;
}

//============================================================================== Presets
File TimbrysProcessor::presetFolder() { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Echo Matras").getChildFile ("Timbrys").getChildFile ("Presets"); }
Array<File> TimbrysProcessor::userPresets() const { auto a = presetFolder().findChildFiles (File::findFiles, false, "*.timbrys"); a.sort(); return a; }

void TimbrysProcessor::loadFactory (int idx)
{
    const auto& l = factoryPresets(); if (! isPositiveAndBelow (idx, (int) l.size())) return;
    undo.beginNewTransaction ("Preset"); auto v = P::defaults(); for (auto& [id, x] : l[(size_t) idx].v) v[(size_t) id] = x;
    for (int i = 0; i < P::count; ++i) if (! keptByPresets ((P::Id) i)) setParam ((P::Id) i, v[(size_t) i]);
    presetName = U (l[(size_t) idx].name);
}
bool TimbrysProcessor::saveFile (const File& f)
{
    XmlElement x ("TimbrysPreset"); x.setAttribute ("version", 2);
    for (int i = 0; i < P::count; ++i) if (! keptByPresets ((P::Id) i)) x.setAttribute (P::info[i].id, (double) getParam ((P::Id) i));
    f.getParentDirectory().createDirectory(); if (! x.writeTo (f)) return false; presetName = f.getFileNameWithoutExtension(); return true;
}
bool TimbrysProcessor::loadFile (const File& f)
{
    const auto x = parseXML (f); if (x == nullptr || ! x->hasTagName ("TimbrysPreset")) return false;
    undo.beginNewTransaction ("Preset");
    for (int i = 0; i < P::count; ++i)
        if (! keptByPresets ((P::Id) i)) { const auto& p = P::info[i]; const float v = (float) x->getDoubleAttribute (p.id, p.def); setParam ((P::Id) i, std::isfinite (v) ? jlimit (p.min, p.max, v) : p.def); }
    presetName = f.getFileNameWithoutExtension(); return true;
}
void TimbrysProcessor::step (int d)
{
    const auto user = userPresets(); const int nf = (int) factoryPresets().size(), n = nf + user.size(); int at = d > 0 ? -1 : 0;
    for (int i = 0; i < n; ++i) if ((i < nf ? U (factoryPresets()[(size_t) i].name) : user[i - nf].getFileNameWithoutExtension()) == presetName) at = i;
    at = (at + d + n) % n; if (at < nf) loadFactory (at); else loadFile (user[at - nf]);
}

void TimbrysProcessor::switchAB()
{
    auto now = tree.copyState(); auto name = presetName;
    if (other.isValid()) { tree.replaceState (other.createCopy()); presetName = otherName; }
    other = now; otherName = name; isB = ! isB; undo.clearUndoHistory();
}
void TimbrysProcessor::copyAB() { other = tree.copyState(); otherName = presetName; }

void TimbrysProcessor::getStateInformation (MemoryBlock& m)
{
    auto s = tree.copyState(); s.setProperty ("preset", presetName, nullptr); if (auto x = s.createXml()) copyXmlToBinary (*x, m);
}
void TimbrysProcessor::setStateInformation (const void* d, int n)
{
    if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (tree.state.getType())) { auto t = ValueTree::fromXml (*x); presetName = t.getProperty ("preset", "").toString(); tree.replaceState (t); }
}
AudioProcessorEditor* TimbrysProcessor::createEditor() { return new TimbrysEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TimbrysProcessor(); }
