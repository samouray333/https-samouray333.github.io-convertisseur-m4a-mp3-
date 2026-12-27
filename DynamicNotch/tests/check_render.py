"""Test de bout en bout, bibliothèque standard seule.
make fichier.wav           : bruit + sinus à 9600 Hz (bande traitée) et 5500 Hz (hors bandes)
check avant.wav apres.wav  : 9600 Hz réduit d'environ 6 dB, 5500 Hz intact
check avant.wav apres.wav auto : les deux sont réduits, le mode Auto trouve aussi 5500 Hz"""
import math, random, struct, sys, wave

SR, N = 44100, 44100 * 6

def level(path, f):
    with wave.open(path) as w:
        assert (w.getnchannels(), w.getframerate(), w.getnframes(), w.getsampwidth()) == (2, SR, N, 2), w.getparams()
        x = struct.unpack("<%dh" % (2 * N), w.readframes(N))[::2]
    start, re, im = N // 3, 0.0, 0.0
    for i in range(start, N):
        a = 2 * math.pi * f * i / SR
        re += x[i] * math.cos(a); im += x[i] * math.sin(a)
    return 20 * math.log10(math.hypot(re, im))

if sys.argv[1] == "make":
    rng = random.Random(1)
    frames = bytearray()
    for i in range(N):
        v = rng.gauss(0, 60) + 3000 * (math.sin(2 * math.pi * 9600 * i / SR) + math.sin(2 * math.pi * 5500 * i / SR))
        frames += struct.pack("<hh", int(v), int(v))
    with wave.open(sys.argv[2], "wb") as w:
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes(bytes(frames))
else:
    treated, untouched = (level(sys.argv[3], f) - level(sys.argv[2], f) for f in (9600, 5500))
    print("9600 Hz : %.2f dB, 5500 Hz : %.2f dB" % (treated, untouched))
    expected = -6 if sys.argv[4:] == ["auto"] else 0
    sys.exit(0 if abs(treated + 6) < 0.5 and abs(untouched - expected) < 0.5 else 1)
