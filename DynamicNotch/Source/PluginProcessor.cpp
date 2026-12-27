#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

DynamicNotchProcessor::DynamicNotchProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    raw = { get ("enable"), get ("outputGain"), get ("mode"), get ("fmin"), get ("fmax"), get ("step"),
            get ("qNarrow"), get ("qWide"), get ("threshold"), get ("maxReduction"), get ("slope"), get ("envelopeMs"),
            get ("stereoLink"), get ("delta"), get ("autoDetect") };
}

// Les identifiants sont définitifs : en renommer un casserait les projets enregistrés.
AudioProcessorValueTreeState::ParameterLayout DynamicNotchProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const char* id, const char* name, const char* unit, float mn, float mx, float def, float step, int decimals)
    {
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (mn, mx, step), def,
            AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([decimals] (float v, int) { return String (v, decimals); })));
    };

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "enable", 1 }, "Enable", true));
    addFloat ("outputGain",   "Output Gain",   "dB", -24.0f,  6.0f,     0.0f,     0.1f, 1);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray { "10 bandes", "Peigne" }, 0));
    addFloat ("fmin",         "Freq min",      "Hz", 1000.0f, 5000.0f,  3000.0f,  10.0f, 0);
    addFloat ("fmax",         "Freq max",      "Hz", 8000.0f, 20000.0f, 15800.0f, 10.0f, 0);
    addFloat ("step",         "Step",          "Hz", 100.0f,  400.0f,   200.0f,   1.0f, 0);
    addFloat ("qNarrow",      "Q narrow",      "",   50.0f,   400.0f,   200.0f,   1.0f, 0);
    addFloat ("qWide",        "Q wide",        "",   1.0f,    10.0f,    2.0f,     0.1f, 1);
    addFloat ("threshold",    "Threshold",     "dB", -20.0f,  20.0f,    0.0f,     0.5f, 1);
    addFloat ("maxReduction", "Max reduction", "dB", 0.0f,    12.0f,    3.0f,     0.1f, 1);
    addFloat ("slope",        "Slope",         "",   0.1f,    3.0f,     1.0f,     0.1f, 1);
    addFloat ("envelopeMs",   "Envelope",      "ms", 5.0f,    500.0f,   50.0f,    1.0f, 0);

    // Ajoutés en 1.1 : toujours à la fin, et désactivés pour ne pas changer les anciens projets.
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "stereoLink", 2 }, "Stereo Link", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "delta", 2 }, "Delta", false));

    // Ajouté en 1.2. Paramètre séparé : un 3e choix dans Mode décalerait l'automation des anciens projets.
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "autoDetect", 3 }, "Auto", false));
    return layout;
}

DynamicNotchCore::Params DynamicNotchProcessor::getCoreParams() const
{
    DynamicNotchCore::Params p;
    p.enabled        = raw.enable->load() > 0.5f;
    p.outputGainDb   = raw.outputGain->load();
    p.mode           = raw.autoDetect->load() > 0.5f ? DynamicNotchCore::modeAuto : roundToInt (raw.mode->load());
    p.fmin           = raw.fmin->load();
    p.fmax           = raw.fmax->load();
    p.step           = raw.step->load();
    p.qNarrow        = raw.qNarrow->load();
    p.qWide          = raw.qWide->load();
    p.thresholdDb    = raw.threshold->load();
    p.maxReductionDb = raw.maxReduction->load();
    p.slope          = raw.slope->load();
    p.envelopeMs     = raw.envelopeMs->load();
    p.stereoLink     = raw.stereoLink->load() > 0.5f;
    p.delta          = raw.delta->load() > 0.5f;
    return p;
}

void DynamicNotchProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    core.setParams (getCoreParams());
    core.prepare (sampleRate, samplesPerBlock, getMainBusNumOutputChannels());
}

bool DynamicNotchProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return layouts.getMainInputChannelSet() == out
        && (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo());
}

void DynamicNotchProcessor::run (AudioBuffer<float>& buffer, bool bypassed)
{
    ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() < getMainBusNumOutputChannels())
        return;

    auto p = getCoreParams();
    p.enabled = p.enabled && ! bypassed;
    core.setParams (p);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    const int channels = getMainBusNumOutputChannels();
    if (tap.active.load())
        tap.fifo.prepareToWrite (jmin (buffer.getNumSamples(), tap.fifo.getFreeSpace()), start1, size1, start2, size2);

    auto copyTo = [&] (std::vector<float>& target)
    {
        const float scale = 1.0f / (float) channels;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float* source = buffer.getReadPointer (ch);
            auto add = ch == 0 ? static_cast<void (*) (float*, const float*, float, int)> (FloatVectorOperations::copyWithMultiply)
                               : static_cast<void (*) (float*, const float*, float, int)> (FloatVectorOperations::addWithMultiply);
            add (target.data() + start1, source, scale, size1);
            add (target.data() + start2, source + size1, scale, size2);
        }
    };

    const bool tapped = size1 + size2 > 0 && channels > 0;
    if (tapped) copyTo (tap.before);
    core.process (buffer.getArrayOfReadPointers(), buffer.getArrayOfWritePointers(), buffer.getNumSamples());
    if (tapped) copyTo (tap.after);
    tap.fifo.finishedWrite (tapped ? size1 + size2 : 0);
}

void DynamicNotchProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)          { run (buffer, false); }
void DynamicNotchProcessor::processBlockBypassed (AudioBuffer<float>& buffer, MidiBuffer&)  { run (buffer, true); }

AudioProcessorEditor* DynamicNotchProcessor::createEditor()
{
    return new DynamicNotchEditor (*this);
}

void DynamicNotchProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("stateVersion", 1, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DynamicNotchProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DynamicNotchProcessor();
}
