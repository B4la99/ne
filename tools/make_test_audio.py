#!/usr/bin/env python3
"""
Erzeugt Test-Sounds fuer die Audio-Engine in assets/:
  beep.wav   44100 Hz, mono, 16 Bit   kurzer Ton (Sinus mit Abklingen)
  click.wav  22050 Hz, mono, 16 Bit   kurzes Knacken (testet Umrechnung der Abtastrate auf 48000 Hz)
  music.wav  22050 Hz, stereo, 16 Bit 8 Sekunden Akkord-Arpeggio, nahtlos wiederholbar (Loop)
  music.ogg  dasselbe als OGG Vorbis (nur wenn ffmpeg installiert ist) - testet den OGG-Loader

Aufruf:  python tools/make_test_audio.py     (braucht: pip install numpy)
Alles ist selbst erzeugt, keine fremden Dateien, keine Lizenzfragen.
"""
import os, subprocess, shutil, wave
import numpy as np

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")


def write_wav(name, rate, samples):
    """samples: float-Array -1..1, Form (n,) = mono oder (n, 2) = stereo."""
    s = np.clip(samples, -1.0, 1.0)
    data = (s * 32767).astype("<i2")
    ch = 1 if data.ndim == 1 else data.shape[1]
    with wave.open(os.path.join(OUT, name), "wb") as w:
        w.setnchannels(ch); w.setsampwidth(2); w.setframerate(rate)
        w.writeframes(data.tobytes())
    print("geschrieben:", name, rate, "Hz,", ch, "Kanal/Kanaele,", round(len(data) / rate, 2), "s")


def tone(freq, length, rate, decay):
    """Ein Ton: Sinus + leiser Oberton, kurzer Einschwingen (5 ms, gegen Knacken), dann Abklingen."""
    t = np.arange(int(length * rate)) / rate
    wave_ = np.sin(2 * np.pi * freq * t) + 0.25 * np.sin(2 * np.pi * 2 * freq * t)
    env = np.minimum(1.0, t / 0.005) * np.exp(-decay * t)
    return wave_ * env


# ---- beep.wav ----
r = 44100
b = tone(660.0, 0.25, r, 9.0)
b *= np.linspace(1, 0, len(b)) ** 0.3            # am Ende sicher auf 0
write_wav("beep.wav", r, b * 0.7)

# ---- click.wav: gefiltertes Rauschen, schnell abklingend ----
r = 22050
rng = np.random.default_rng(1)
n = int(0.08 * r)
noise = rng.uniform(-1, 1, n)
noise = np.convolve(noise, np.ones(4) / 4, mode="same")      # etwas dumpfer
c = noise * np.exp(-np.arange(n) / r * 60.0)
write_wav("click.wav", r, c * 0.8)

# ---- music.wav: 4 Takte a 2 s (120 BPM), Arpeggio ----
r = 22050
bar = 2.0
total = int(4 * bar * r)
A = lambda n: 440.0 * 2 ** ((n - 9) / 12)        # n = Halbtoene ueber C4 (C4 = 0)
chords = [                                        # Am, F, C, G (je 4 Toene)
    [A(-3), A(0), A(4), A(9)],                    # A3 C4 E4 A4
    [A(-7), A(-3), A(0), A(5)],                   # F3 A3 C4 F4
    [A(0), A(4), A(7), A(12)],                    # C4 E4 G4 C5
    [A(-5), A(-1), A(2), A(7)],                   # G3 B3 D4 G4
]
bass = [A(-15), A(-19), A(-12), A(-17)]           # A2 F2 C3 G2
pattern = [0, 1, 2, 3, 2, 1, 2, 3]                # 8 Achtel pro Takt
left = np.zeros(total); right = np.zeros(total)


def add_circular(buf, start, sig):
    """Addiert sig ab start, am Ende des Puffers geht es vorn weiter -> der Loop ist nahtlos."""
    idx = (start + np.arange(len(sig))) % len(buf)
    np.add.at(buf, idx, sig)


for i, (chord, bf) in enumerate(zip(chords, bass)):
    base = int(i * bar * r)
    add_circular(left, base, tone(bf, 1.8, r, 1.6) * 0.5)         # Bass in der Mitte
    add_circular(right, base, tone(bf, 1.8, r, 1.6) * 0.5)
    for k, p in enumerate(pattern):
        start = base + int(k * 0.25 * r)
        note = tone(chord[p], 0.7, r, 5.0)
        note *= np.linspace(1, 0, len(note)) ** 0.5               # am Ende sicher 0
        pan = 0.25 + 0.5 * (k / 7.0)                              # wandert leicht von links nach rechts
        add_circular(left, start, note * (1 - pan) * 0.55)
        add_circular(right, start, note * pan * 0.55)

m = np.stack([left, right], axis=1)
m *= 0.8 / np.max(np.abs(m))
write_wav("music.wav", r, m)

# ---- music.ogg (optional) ----
if shutil.which("ffmpeg"):
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", os.path.join(OUT, "music.wav"),
                    "-c:a", "libvorbis", "-q:a", "3", os.path.join(OUT, "music.ogg")], check=True)
    print("geschrieben: music.ogg")
else:
    print("ffmpeg nicht gefunden: music.ogg wird uebersprungen (die Engine laedt .wav und .ogg)")
