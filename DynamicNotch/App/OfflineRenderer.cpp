#include "OfflineRenderer.h"
#include "Theme.h"
#include <map>

using namespace juce;
using theme::fr;

OfflineRenderer::Result OfflineRenderer::render (AudioFormatManager& formats, const File& input, const File& output,
                                                 DynamicNotchCore::Params params, int bits,
                                                 const std::function<bool (double)>& progress)
{
    ScopedNoDenormals noDenormals;
    Result r;
    auto fail = [&r] (const String& message) { r.error = message; return r; };

    if (input == output)
        return fail (fr ("Le fichier de sortie doit être différent du fichier d'origine."));

    std::unique_ptr<AudioFormatReader> reader (formats.createReaderFor (input));
    if (reader == nullptr)
        return fail (fr ("Impossible de lire ce fichier audio : ") + input.getFullPathName());
    if (reader->numChannels < 1 || reader->numChannels > 2)
        return fail (fr ("Seuls les fichiers mono et stéréo sont pris en charge."));
    if (reader->lengthInSamples <= 0)
        return fail ("Ce fichier audio est vide.");

    r.channels   = (int) reader->numChannels;
    r.sampleRate = reader->sampleRate;
    r.seconds    = (double) reader->lengthInSamples / reader->sampleRate;

    // Écriture dans un fichier temporaire : un export interrompu n'abîme jamais un fichier existant.
    TemporaryFile temp (output);
    std::unique_ptr<OutputStream> stream = temp.getFile().createOutputStream();
    if (stream == nullptr)
        return fail (fr ("Impossible d'écrire dans ce dossier : ") + output.getParentDirectory().getFullPathName());

    auto writer = WavAudioFormat().createWriterFor (stream, AudioFormatWriterOptions()
        .withSampleRate (reader->sampleRate)
        .withNumChannels (r.channels)
        .withBitsPerSample (bits)
        .withSampleFormat (bits == 32 ? AudioFormatWriterOptions::SampleFormat::floatingPoint
                                      : AudioFormatWriterOptions::SampleFormat::integral));
    if (writer == nullptr)
        return fail (fr ("Impossible de créer le fichier WAV."));

    constexpr int blockSize = 1024;
    DynamicNotchCore core;
    core.setParams (params);
    core.prepare (reader->sampleRate, blockSize, r.channels);

    AudioBuffer<float> buffer (r.channels, blockSize);
    std::map<int, double> sums;                    // fréquence -> somme des réductions

    if (params.mode == DynamicNotchCore::modeAuto)
    {
        // Première écoute de 3 s : les pics présents dès le début sont traités dès le début.
        const auto listen = jmin (reader->lengthInSamples, (int64) (3.0 * reader->sampleRate));
        for (int64 pos = 0; pos < listen; pos += blockSize)
        {
            const int n = (int) jmin ((int64) blockSize, listen - pos);
            if (! reader->read (buffer.getArrayOfWritePointers(), r.channels, pos, n))
                return fail (fr ("Erreur de lecture du fichier d'origine."));
            core.process (buffer.getArrayOfReadPointers(), buffer.getArrayOfWritePointers(), n);
        }
        core.restartKeepingPeaks();
    }
    Random random (1);
    float peak = 0.0f;
    int64 blocks = 0;

    for (int64 pos = 0; pos < reader->lengthInSamples; pos += blockSize, ++blocks)
    {
        const int n = (int) jmin ((int64) blockSize, reader->lengthInSamples - pos);
        if (! reader->read (buffer.getArrayOfWritePointers(), r.channels, pos, n))
            return fail (fr ("Erreur de lecture du fichier d'origine."));

        core.process (buffer.getArrayOfReadPointers(), buffer.getArrayOfWritePointers(), n);
        peak = jmax (peak, buffer.getMagnitude (0, n));

        // En mode Auto, une bande suit son pic : on regroupe par tranches de 50 Hz.
        const int grid = params.mode == DynamicNotchCore::modeAuto ? 50 : 1;
        for (int i = 0; i < core.getNumBands(); ++i)
            if (const float f = core.getBandFrequency (i); f > 0.0f)
                sums[roundToInt (f / (float) grid) * grid] += core.getBandReductionDb (i);

        if (bits == 16)                            // dither TPDF, 1 LSB
            for (int ch = 0; ch < r.channels; ++ch)
                for (auto *s = buffer.getWritePointer (ch), *end = s + n; s != end; ++s)
                    *s += (random.nextFloat() - random.nextFloat()) / 32768.0f;

        if (! writer->writeFromAudioSampleBuffer (buffer, 0, n))
            return fail (fr ("Erreur d'écriture (disque plein ?)."));

        if ((blocks & 31) == 0 && progress != nullptr && ! progress ((double) pos / (double) reader->lengthInSamples))
        {
            r.cancelled = true;
            return r;
        }
    }

    writer.reset();     // finalise l'en-tête WAV
    if (! temp.overwriteTargetFileWithTemporary())
        return fail (fr ("Impossible de remplacer le fichier de sortie (ouvert dans un autre logiciel ?)."));

    r.peakDb = Decibels::gainToDecibels (peak, -200.0f);
    for (auto& [freq, sum] : sums)
        r.bands.push_back ({ (float) freq, sum / (double) jmax ((int64) 1, blocks) });
    return r;
}
