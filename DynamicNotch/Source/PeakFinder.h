#pragma once
#include <complex>
#include <vector>

/** Repère les pics spectraux étroits et durables. DSP pur ; seul prepare() alloue. */
class PeakFinder
{
public:
    struct Peak { double freq; double excessDb; };
    static constexpr int maxPeaks = 24;

    void prepare (double sampleRate);
    void reset();

    /** Ajoute un échantillon stéréo (right = 0 en mono). Renvoie vrai quand une analyse est à lancer. */
    bool push (double left, double right)
    {
        ring[(size_t) writePos] = { left, right };
        writePos = (writePos + 1) & (size - 1);
        if (++sinceLast < hop)
            return false;
        sinceLast = 0;
        return true;
    }

    /** Met à jour peaks() entre lowHz et highHz. */
    void analyse (double lowHz, double highHz, double minExcessDb);

    int  numPeaks() const               { return count; }
    const Peak& peak (int i) const      { return found[(size_t) i]; }
    /** Dépassement actuel autour d'une fréquence, en dB. */
    double excessNear (double freq) const;
    double secondsPerAnalysis() const  { return hop / sr; }
    double binWidth() const             { return sr / size; }

private:
    void transform();

    double sr = 44100.0;
    int size = 0, hop = 1, writePos = 0, sinceLast = 0, frames = 0, count = 0;
    double smoothing = 1.0;
    std::vector<std::complex<double>> ring, work, twiddles;
    std::vector<int> reversed;
    std::vector<double> window, power, levelDb, sums, excess;
    std::vector<Peak> found;
};
