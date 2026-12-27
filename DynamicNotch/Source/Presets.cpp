#include "Presets.h"

using namespace juce;

namespace presets
{
static bool isPresetParameter (const String& id) { return id != "enable" && id != "delta"; }

template <typename Fn>
static void forEach (DynamicNotchProcessor& proc, Fn&& fn)
{
    for (auto* p : proc.getParameters())
        if (auto* ranged = dynamic_cast<RangedAudioParameter*> (p))
            if (isPresetParameter (ranged->paramID))
                fn (*ranged);
}

const std::vector<Factory>& factory()
{
    static const std::vector<Factory> list {
        { "Réglages par défaut", {} },
        { "Auto",                { { "autoDetect", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 4.0f } } },
        { "Auto ferme",          { { "autoDetect", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 9.0f } } },
        { "Auto patient",        { { "autoDetect", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 6.0f }, { "patience", 2.0f } } },
        { "Lissage léger",       { { "autoDetect", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 3.0f }, { "smooth", 3.0f } } },
        { "Lissage marqué",      { { "autoDetect", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 6.0f }, { "smooth", 8.0f } } },
        { "Doux",                { { "threshold", 4.0f }, { "maxReduction", 2.0f }, { "slope", 0.5f }, { "envelopeMs", 100.0f } } },
        { "Sélectif",            { { "threshold", 3.0f } } },
        { "Ferme",               { { "threshold", 3.0f }, { "maxReduction", 9.0f }, { "slope", 1.5f } } },
        { "Peigne sélectif",     { { "mode", 1.0f }, { "threshold", 3.0f } } },
        { "Peigne ferme",        { { "mode", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 8.0f }, { "slope", 1.5f } } },
    };
    return list;
}

static String bandKey (const char* name, size_t i) { return name + String ((int) i); }

Values capture (DynamicNotchProcessor& proc)
{
    Values values;
    forEach (proc, [&] (RangedAudioParameter& p) { values[p.paramID] = p.convertFrom0to1 (p.getValue()); });
    const auto bands = proc.getManualBands();
    for (size_t i = 0; i < bands.size(); ++i)
        if (bands[i].hz > 0.0f)
        {
            values[bandKey ("bandHz", i)] = bands[i].hz;
            values[bandKey ("bandDb", i)] = bands[i].maxDb;
        }
    return values;
}

void apply (DynamicNotchProcessor& proc, const Values& values)
{
    auto find = [&values] (const String& id, float fallback)
    {
        const auto it = values.find (id);
        return it != values.end() && std::isfinite (it->second) ? it->second : fallback;
    };

    proc.undo.beginNewTransaction();
    forEach (proc, [&] (RangedAudioParameter& p)
    {
        const float target = p.convertTo0to1 (find (p.paramID, p.convertFrom0to1 (p.getDefaultValue())));
        p.beginChangeGesture();
        p.setValueNotifyingHost (target);
        p.endChangeGesture();
    });

    if (find ("manual", 0.0f) > 0.5f)       // sinon, les bandes manuelles déjà placées sont gardées
    {
        DynamicNotchProcessor::ManualBands bands;
        for (size_t i = 0; i < bands.size(); ++i)
            bands[i] = { find (bandKey ("bandHz", i), 0.0f), find (bandKey ("bandDb", i), 0.0f) };
        proc.setManualBands (bands);
    }
}

File folder()
{
    return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("DynamicNotch").getChildFile ("Presets");
}

Array<File> userFiles()
{
    auto files = folder().findChildFiles (File::findFiles, false, "*.dnpreset");
    files.sort();
    return files;
}

bool save (const File& file, const Values& values)
{
    XmlElement xml ("DynamicNotchPreset");
    xml.setAttribute ("version", 1);
    for (auto& [id, value] : values)
        xml.setAttribute (id, (double) value);
    return file.getParentDirectory().createDirectory().wasOk() && xml.writeTo (file);
}

bool load (const File& file, Values& values)
{
    const auto xml = parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("DynamicNotchPreset"))
        return false;
    values.clear();
    for (int i = 0; i < xml->getNumAttributes(); ++i)
        if (xml->getAttributeName (i) != "version")
            values[xml->getAttributeName (i)] = xml->getAttributeValue (i).getFloatValue();
    return true;
}
}
