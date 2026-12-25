#include "../src/Editor.h"
#include <cstdio>
static int bad = 0;
#define CHECK(c, t) do { const bool ok_ = (c); if (! ok_) ++bad; printf ("%s %s\n", ok_ ? "ok  " : "RATE", t); } while (0)
static void play (VocalysProcessor& p, double sec, bool chords)
{
    static double t = 0; juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; const int ch[4][3] = { { 57,60,64 }, { 53,57,60 }, { 50,53,57 }, { 52,55,59 } };
    for (int k = 0; k < (int) (sec * 48000 / 512); ++k)
    {
        for (int i = 0; i < 512; ++i, t += 1 / 48000.0) { double s = 0; if (chords) for (int n : ch[(int) (t / 2) % 4]) for (int h = 1; h < 5; ++h) s += std::sin (6.283185307 * h * 440 * std::pow (2, (n - 69) / 12.0) * t) / h * 0.05; else for (int h = 1; h < 20; ++h) s += std::sin (6.283185307 * h * 205 * t) / h * 0.02; b.setSample (0, i, (float) s); b.setSample (1, i, (float) s); }
        p.processBlock (b, m);
    }
}
static void shot (juce::Component& c, const juce::File& dir, const char* n)
{ juce::MessageManager::getInstance()->runDispatchLoopUntil (150); auto f = dir.getChildFile (n); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f), o); }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; VocalysProcessor a, beat; a.prepareToPlay (48000, 512); beat.prepareToPlay (48000, 512);
    beat.setValue ("role", 1); play (beat, 16, true); juce::MessageManager::getInstance()->runDispatchLoopUntil (100); play (beat, 1, true);
    CHECK (a.effectiveKey() == 21, "la tonalite du beat (La mineur) arrive sur la piste de voix"); CHECK (beat.getLatencySamples() == 0, "la copie qui ecoute n'ajoute aucun retard");
    a.loadFactory (3); CHECK (a.getValue ("doub") > 0.5f && a.getValue ("tuneSpeed") == 0, "prereglage d'usine charge");
    auto o = a.getOrder(); std::reverse (o.begin(), o.end()); a.setOrder (o); a.setValue ("rvMix", 42); juce::MemoryBlock mb; a.getStateInformation (mb);
    { VocalysProcessor c; c.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (c.getOrder() == o && std::abs (c.getValue ("rvMix") - 42) < 0.01f && c.presetName == a.presetName && c.foundKey == 21, "projet sauve puis rouvert a l'identique"); }
    auto f = juce::File::createTempFile (".vocalys"); CHECK (a.savePreset (f), "prereglage perso ecrit"); a.resetSound(); CHECK (a.loadPreset (f) && a.getOrder() == o && std::abs (a.getValue ("rvMix") - 42) < 0.01f, "prereglage perso relu"); f.deleteFile();
    const int normal = a.getLatencySamples(); a.setValue ("live", 1); play (a, 0.1, false); juce::MessageManager::getInstance()->runDispatchLoopUntil (100); CHECK (a.getLatencySamples() < normal, "le mode direct reduit la latence"); a.setValue ("live", 0);
    a.loadFactory (0); a.startAnalysis(); play (a, 9, false); CHECK (a.analysisState == 4, "analyse terminee"); auto rep = a.analysisReport(); CHECK (! rep.empty(), "l'analyse donne un resultat");
    for (auto& s : rep) printf ("     %s : %s\n", s.title.c_str(), s.why.c_str());
    if (argc > 1)
    {
        const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])); dir.createDirectory(); a.analysisState = 0; a.loadFactory (3); play (a, 1, false);
        std::unique_ptr<VocalysEditor> e (dynamic_cast<VocalysEditor*> (a.createEditor())); e->setAdvanced (false); shot (*e, dir, "simple.png"); e->setAdvanced (true); shot (*e, dir, "avance.png");
        for (int m : { 2, 9 }) { e->select (m); shot (*e, dir, m == 2 ? "eq.png" : "delay.png"); }
        e->report.show (rep); shot (*e, dir, "analyse.png"); std::unique_ptr<juce::AudioProcessorEditor> b (beat.createEditor()); shot (*b, dir, "beat.png");
    }
    printf (bad ? "%d ECHEC(S)\n" : "Tout passe\n", bad); return bad != 0;
}
