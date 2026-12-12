"""Generates every game sound into assets/audio/ (Yousef, AvengersLabs2).

All sounds are synthesized here (no downloaded samples), so there is nothing to license.
The 911 operator line uses the Windows built-in text-to-speech voice (System.Speech).

Run from the repository root:
    python scripts/generate_audio.py            (all sounds)
    python scripts/generate_audio.py scream     (only some: music footsteps dtmf call scream chime swoosh)

Output (22050 Hz, mono, 16-bit WAV):
    music_jazz.wav          light jazz loop (plays the whole game)
    footstep_1..3.wav       footstep variations
    dtmf_0..9.wav           phone keypad beeps (real DTMF tone pairs)
    call_911.wav            ringing + "Nine one one, what's your emergency?" through a phone line
    scream.wav              woman's horror scream + jump-scare hit + hallway echo
    interact_chime.wav      soft chime when "PRESS E TO INTERACT" appears
    swoosh.wav              scene switch swoosh
"""

import math
import os
import random
import struct
import subprocess
import sys
import tempfile
import wave

RATE = 22050
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "audio")
TWO_PI = 2.0 * math.pi


# ---------------------------------------------------------------- helpers
def silence(seconds):
    return [0.0] * int(seconds * RATE)


def add_into(buffer, start, samples, wrap=False):
    """Adds samples into buffer at start (wrap=True loops the tail to the beginning)."""
    n = len(buffer)
    for i, s in enumerate(samples):
        j = start + i
        if j >= n:
            if not wrap:
                break
            j %= n
        buffer[j] += s


def normalize(samples, peak):
    biggest = max(1e-9, max(abs(s) for s in samples))
    scale = peak / biggest
    return [s * scale for s in samples]


def fade(samples, fade_in=0.005, fade_out=0.02):
    n = len(samples)
    fi = max(1, int(fade_in * RATE))
    fo = max(1, int(fade_out * RATE))
    out = list(samples)
    for i in range(min(fi, n)):
        out[i] *= i / fi
    for i in range(min(fo, n)):
        out[n - 1 - i] *= i / fo
    return out


def write_wav(name, samples):
    os.makedirs(OUT_DIR, exist_ok=True)
    path = os.path.join(OUT_DIR, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        frames = bytearray()
        for s in samples:
            v = max(-1.0, min(1.0, s))
            frames += struct.pack("<h", int(v * 32767))
        w.writeframes(bytes(frames))
    print(f"  {name:22s} {len(samples) / RATE:6.2f} s")


def read_wav_mono(path):
    with wave.open(path, "rb") as w:
        channels, width, rate, count = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(count)
    if width != 2:
        raise RuntimeError("expected 16-bit WAV")
    values = struct.unpack("<" + "h" * (len(raw) // 2), raw)
    mono = [sum(values[i:i + channels]) / (channels * 32768.0) for i in range(0, len(values), channels)]
    if rate != RATE:  # simple linear resample
        ratio = rate / RATE
        mono = [mono[min(len(mono) - 1, int(i * ratio))] for i in range(int(len(mono) / ratio))]
    return mono


# RBJ biquad filters
def biquad(samples, kind, freq, q):
    w0 = TWO_PI * freq / RATE
    alpha = math.sin(w0) / (2.0 * q)
    cosw = math.cos(w0)
    if kind == "low":
        b0, b1, b2 = (1 - cosw) / 2, 1 - cosw, (1 - cosw) / 2
    elif kind == "high":
        b0, b1, b2 = (1 + cosw) / 2, -(1 + cosw), (1 + cosw) / 2
    else:  # band-pass (0 dB peak)
        b0, b1, b2 = alpha, 0.0, -alpha
    a0, a1, a2 = 1 + alpha, -2 * cosw, 1 - alpha
    b0, b1, b2, a1, a2 = b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0
    x1 = x2 = y1 = y2 = 0.0
    out = []
    for x in samples:
        y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, x, y1, y
        out.append(y)
    return out


def note_freq(midi):
    return 440.0 * 2 ** ((midi - 69) / 12.0)


# ---------------------------------------------------------------- music (light jazz)
def electric_piano(freq, seconds, velocity):
    n = int(seconds * RATE)
    out = []
    for i in range(n):
        t = i / RATE
        env = math.exp(-t * 2.2) * min(1.0, t / 0.004)
        tone = math.sin(TWO_PI * freq * t) + 0.25 * math.sin(TWO_PI * 2 * freq * t) * math.exp(-t * 6)
        tone += 0.08 * math.sin(TWO_PI * 7.02 * freq * t) * math.exp(-t * 30)  # tine "bell" attack
        out.append(tone * env * velocity)
    return out


def upright_bass(freq, seconds, velocity):
    n = int(seconds * RATE)
    out = []
    for i in range(n):
        t = i / RATE
        env = math.exp(-t * 4.0) * min(1.0, t / 0.01)
        tone = math.sin(TWO_PI * freq * t) + 0.35 * math.sin(TWO_PI * 2 * freq * t) + 0.1 * math.sin(TWO_PI * 3 * freq * t)
        out.append(tone * env * velocity)
    return out


def vibraphone(freq, seconds, velocity):
    n = int(seconds * RATE)
    out = []
    for i in range(n):
        t = i / RATE
        env = math.exp(-t * 1.6) * min(1.0, t / 0.003)
        tremolo = 0.85 + 0.15 * math.sin(TWO_PI * 5.5 * t)
        tone = math.sin(TWO_PI * freq * t) + 0.2 * math.sin(TWO_PI * 4 * freq * t) * math.exp(-t * 8)
        out.append(tone * env * tremolo * velocity)
    return out


def ride(seconds, velocity, rng):
    n = int(seconds * RATE)
    noise = [rng.uniform(-1, 1) for _ in range(n)]
    noise = biquad(noise, "high", 5000, 0.7)
    return [noise[i] * math.exp(-(i / RATE) * 9) * velocity for i in range(n)]


def brush(seconds, velocity, rng):
    n = int(seconds * RATE)
    noise = [rng.uniform(-1, 1) for _ in range(n)]
    noise = biquad(noise, "band", 2500, 0.8)
    return [noise[i] * math.exp(-(i / RATE) * 14) * velocity for i in range(n)]


def make_music():
    rng = random.Random(7)
    bpm = 96
    beat = 60.0 / bpm
    bars = 16
    total = [0.0] * int(bars * 4 * beat * RATE)

    # ii - V - I - VI in C (Dm7 G7 Cmaj7 A7), rootless voicings (MIDI numbers)
    chords = [
        (50, [53, 57, 60, 64]),  # Dm7  : F A C E
        (43, [53, 57, 59, 64]),  # G7   : F A B E (13)
        (48, [52, 55, 59, 62]),  # Cmaj7: E G B D
        (45, [55, 57, 61, 64]),  # A7   : G A C# E
    ]
    swing = beat * 2.0 / 3.0  # swung "and"
    for bar in range(bars):
        root, voicing = chords[bar % 4]
        bar_start = bar * 4 * beat
        # Piano comping: beat 1 and the swung "and" of 2
        for hit, vel in ((0.0, 0.22), (beat + swing, 0.16)):
            for m in voicing:
                add_into(total, int((bar_start + hit) * RATE), electric_piano(note_freq(m), 1.6, vel), wrap=True)
        # Walking bass: root, 3rd/5th, 5th, approach note
        steps = [root, root + 4 if bar % 4 != 0 else root + 3, root + 7, root + 6]
        for k, m in enumerate(steps):
            add_into(total, int((bar_start + k * beat) * RATE), upright_bass(note_freq(m), beat * 0.95, 0.5), wrap=True)
        # Ride: ding, ding-da, ding, ding-da (swing)
        for k in range(4):
            add_into(total, int((bar_start + k * beat) * RATE), ride(0.35, 0.10, rng), wrap=True)
            if k % 2 == 1:
                add_into(total, int((bar_start + k * beat + swing) * RATE), ride(0.25, 0.06, rng), wrap=True)
        # Brushes on 2 and 4
        for k in (1, 3):
            add_into(total, int((bar_start + k * beat) * RATE), brush(0.3, 0.07, rng), wrap=True)

    # Sparse vibraphone melody (C major pentatonic + blue note), 2-bar phrases
    scale = [72, 74, 76, 79, 81, 84, 75]
    for phrase in range(bars // 2):
        start = phrase * 8 * beat
        length = rng.choice([3, 4, 5])
        t = start + rng.choice([0.0, beat, beat * 0.5])
        for _ in range(length):
            m = rng.choice(scale)
            add_into(total, int(t * RATE), vibraphone(note_freq(m), 1.2, 0.18), wrap=True)
            t += rng.choice([beat, beat + swing - beat * 0.5, beat * 1.5])
    return normalize(total, 0.38)


# ---------------------------------------------------------------- footsteps
def make_footstep(seed):
    rng = random.Random(seed)
    n = int(0.22 * RATE)
    thud_freq = 60 + rng.uniform(-8, 8)
    noise = biquad([rng.uniform(-1, 1) for _ in range(n)], "low", 1400 + rng.uniform(-300, 300), 0.8)
    out = []
    for i in range(n):
        t = i / RATE
        thud = math.sin(TWO_PI * thud_freq * t) * math.exp(-t * 35)
        scuff = noise[i] * math.exp(-t * 22) * 0.9
        out.append(thud + scuff)
    return normalize(fade(out, 0.002, 0.03), 0.55)


# ---------------------------------------------------------------- phone sounds
DTMF = {
    "1": (697, 1209), "2": (697, 1336), "3": (697, 1477),
    "4": (770, 1209), "5": (770, 1336), "6": (770, 1477),
    "7": (852, 1209), "8": (852, 1336), "9": (852, 1477),
    "0": (941, 1336),
}


def make_dtmf(digit):
    low, high = DTMF[digit]
    n = int(0.16 * RATE)
    out = [0.5 * math.sin(TWO_PI * low * i / RATE) + 0.5 * math.sin(TWO_PI * high * i / RATE) for i in range(n)]
    return normalize(fade(out, 0.004, 0.01), 0.4)


def phone_line(samples, rng):
    """Telephone sound: 300-3400 Hz band, light distortion and line hiss."""
    s = biquad(samples, "high", 320, 0.7)
    s = biquad(s, "low", 3300, 0.7)
    s = [math.tanh(x * 2.2) for x in s]
    return [x + rng.uniform(-1, 1) * 0.012 for x in s]


def tts_to_wav(text, path):
    script = (
        "Add-Type -AssemblyName System.Speech;"
        "$s = New-Object System.Speech.Synthesis.SpeechSynthesizer;"
        "try { $s.SelectVoice('Microsoft Zira Desktop') } catch {};"
        "$s.Rate = 0;"
        "$f = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(22050, "
        "[System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono);"
        f"$s.SetOutputToWaveFile('{path}', $f);"
        f"$s.Speak(\"{text}\");"
        "$s.Dispose()"
    )
    subprocess.run(["powershell", "-NoProfile", "-Command", script], check=True)


def make_911_call():
    rng = random.Random(911)
    out = []
    # US ringback tone (440 + 480 Hz): one ring, short gap
    ring_n = int(1.1 * RATE)
    ring = [0.5 * math.sin(TWO_PI * 440 * i / RATE) + 0.5 * math.sin(TWO_PI * 480 * i / RATE) for i in range(ring_n)]
    out += [x * 0.35 for x in fade(ring, 0.01, 0.03)]
    out += silence(0.35)
    # Pick-up click
    out += [rng.uniform(-1, 1) * math.exp(-i / (0.004 * RATE)) * 0.6 for i in range(int(0.05 * RATE))]
    out += silence(0.15)
    # Operator voice through the phone line
    with tempfile.TemporaryDirectory() as tmp:
        voice_path = os.path.join(tmp, "operator.wav")
        tts_to_wav("Nine one one, what's your emergency?", voice_path)
        voice = read_wav_mono(voice_path)
    # Trim the silence the TTS engine leaves around the words
    threshold = 0.01
    first = next((i for i, s in enumerate(voice) if abs(s) > threshold), 0)
    last = len(voice) - next((i for i, s in enumerate(reversed(voice)) if abs(s) > threshold), 0)
    voice = normalize(voice[first:last], 0.8)
    out += phone_line(voice, rng)
    out += silence(0.25)
    return normalize(out, 0.85)


# ---------------------------------------------------------------- horror scream
def smooth_noise(n, rate_hz, rng):
    """Slowly wandering random values in -1..1 (for pitch jitter / shimmer)."""
    step = max(1, int(RATE / rate_hz))
    points = [rng.uniform(-1, 1) for _ in range(n // step + 2)]
    out = []
    for i in range(n):
        k, f = divmod(i, step)
        a, b = points[k], points[k + 1]
        f /= step
        out.append(a + (b - a) * (3 * f * f - 2 * f * f * f))
    return out


def schroeder_reverb(samples, wet, rng_seed=1):
    """Small hallway reverb: 4 comb filters + 2 all-pass filters."""
    n = len(samples)
    combs = [(558, 0.80), (594, 0.79), (638, 0.78), (678, 0.77)]
    acc = [0.0] * n
    for delay, feedback in combs:
        buf = [0.0] * n
        for i in range(n):
            buf[i] = samples[i] + (buf[i - delay] * feedback if i >= delay else 0.0)
        for i in range(n):
            acc[i] += buf[i] * 0.25
    for delay, g in ((112, 0.5), (278, 0.5)):
        out = [0.0] * n
        for i in range(n):
            x_d = acc[i - delay] if i >= delay else 0.0
            y_d = out[i - delay] if i >= delay else 0.0
            out[i] = -g * acc[i] + x_d + g * y_d
        acc = out
    return [samples[i] * (1 - wet) + acc[i] * wet for i in range(n)]


def scream_pitch(t):
    """Woman's scream pitch (Hz): sharp jump, high hold, a voice crack, then it breaks down."""
    if t < 0.12:
        return 700 + (1250 - 700) * (t / 0.12)
    if t < 1.25:
        return 1250 + 170 * (t - 0.12) / 1.13          # climbs while she screams
    if t < 1.45:
        return 1420 - 470 * (t - 1.25) / 0.20         # voice cracks down
    if t < 1.65:
        return 950 + 400 * (t - 1.45) / 0.20          # and jumps back up
    if t < 2.6:
        return 1350 - 150 * (t - 1.65) / 0.95
    return 1200 - 450 * min(1.0, (t - 2.6) / 0.7)     # runs out of breath


def make_scream():
    rng = random.Random(666)
    voice_seconds = 3.3
    total_seconds = 4.6            # room for the echo tail
    n_voice = int(voice_seconds * RATE)
    n = int(total_seconds * RATE)
    jitter = smooth_noise(n_voice, 30, rng)    # shaky pitch
    shimmer = smooth_noise(n_voice, 45, rng)   # shaky loudness

    # 1) Glottal source: band-limited harmonics (no aliasing at this high pitch)
    phase = 0.0
    source = []
    for i in range(n_voice):
        t = i / RATE
        vibrato_depth = 0.025 + 0.04 * min(1.0, t / 2.5)   # gets more frantic
        f0 = scream_pitch(t) * (1.0 + vibrato_depth * math.sin(TWO_PI * 6.2 * t) + 0.02 * jitter[i])
        phase = (phase + f0 / RATE) % 1.0
        value = 0.0
        k = 1
        while k * f0 < 10000 and k <= 14:
            value += math.sin(TWO_PI * k * phase) / (k ** 0.95)
            k += 1
        # Rasp: the vocal cords "rattle" (sub-harmonic roughness) like a strained throat
        rasp = 1.0 - 0.35 * (0.5 + 0.5 * math.sin(TWO_PI * (f0 / 2.0) * t)) * (0.6 + 0.4 * math.sin(TWO_PI * 3.0 * t))
        # Breath noise, stronger when the glottis is open
        breath = rng.uniform(-1, 1) * (0.25 + 0.35 * (phase < 0.5))
        source.append(value * rasp * (1.0 + 0.18 * shimmer[i]) + breath)

    # 2) Female vowel resonances, moving from "AAH" toward "EEE"
    voice = [0.0] * n_voice
    block = 512
    for b in range(0, n_voice, block):
        t = b / RATE
        k = min(1.0, t / 2.0)
        formants = ((1050 - 200 * k, 3.0, 1.0),       # F1
                    (1550 + 900 * k, 4.0, 0.8),       # F2 rises = "ee"
                    (3050, 6.0, 0.55),                # F3
                    (4300, 8.0, 0.3))                 # F4 (shrill edge)
        lo = max(0, b - 256)
        chunk = source[lo:b + block]
        mixed = [0.0] * len(chunk)
        for freq, q, gain in formants:
            band = biquad(chunk, "band", freq, q)
            for j in range(len(chunk)):
                mixed[j] += band[j] * gain
        for j in range(b - lo, len(chunk)):
            voice[lo + j] = mixed[j]

    # 3) Loudness shape + throat distortion
    for i in range(n_voice):
        t = i / RATE
        env = min(1.0, t / 0.05)
        env *= 0.85 + 0.15 * math.sin(math.pi * min(1.0, t / 1.3))   # swells
        if t > 2.6:
            env *= max(0.0, 1.0 - (t - 2.6) / 0.7)
        voice[i] = math.tanh(voice[i] * env * 2.6)

    mix = [0.0] * n
    for i in range(n_voice):
        mix[i] = voice[i] * 0.85

    # 4) Jump-scare hit right at the start: deep falling boom + noise burst
    for i in range(int(1.6 * RATE)):
        t = i / RATE
        boom_f = 70 - 35 * min(1.0, t / 0.5)
        boom = math.sin(TWO_PI * boom_f * t) * math.exp(-t * 2.2)
        burst = rng.uniform(-1, 1) * math.exp(-t * 18) * 0.5
        mix[i] += (boom * 0.6 + burst) * 0.7

    # 5) Hospital hallway echo
    mix = schroeder_reverb(mix, 0.32)
    return normalize(fade(mix, 0.002, 0.4), 0.95)


# ---------------------------------------------------------------- UI sounds
def make_chime():
    n = int(0.45 * RATE)
    out = []
    for i in range(n):
        t = i / RATE
        a = math.sin(TWO_PI * 1318.5 * t) * math.exp(-t * 9)                       # E6
        b = math.sin(TWO_PI * 1975.5 * t) * math.exp(-max(0.0, t - 0.07) * 9) * (t > 0.07)  # B6
        out.append(a * 0.6 + b * 0.5)
    return normalize(fade(out, 0.002, 0.05), 0.32)


def make_swoosh():
    rng = random.Random(42)
    seconds = 0.7
    n = int(seconds * RATE)
    noise = [rng.uniform(-1, 1) for _ in range(n)]
    out = [0.0] * n
    # Band-pass whose centre sweeps up then down, processed in short blocks
    block = 256
    state = None
    for start in range(0, n, block):
        t = start / n
        centre = 300 + 2700 * math.sin(math.pi * t)
        chunk = biquad(noise[max(0, start - 64):start + block], "band", centre, 1.2)
        chunk = chunk[(start - max(0, start - 64)):]
        for k, v in enumerate(chunk):
            if start + k < n:
                out[start + k] = v
    for i in range(n):
        out[i] *= math.sin(math.pi * i / n) ** 1.5
    return normalize(fade(out, 0.01, 0.05), 0.6)


# ---------------------------------------------------------------- main
def main():
    # No arguments = build everything. Or name some: music footsteps dtmf call scream chime swoosh
    wanted = set(sys.argv[1:]) or {"music", "footsteps", "dtmf", "call", "scream", "chime", "swoosh"}
    print("Writing sounds to", os.path.normpath(OUT_DIR))
    if "music" in wanted:
        write_wav("music_jazz.wav", make_music())
    if "footsteps" in wanted:
        for k in range(3):
            write_wav(f"footstep_{k + 1}.wav", make_footstep(100 + k))
    if "dtmf" in wanted:
        for digit in "0123456789":
            write_wav(f"dtmf_{digit}.wav", make_dtmf(digit))
    if "call" in wanted:
        write_wav("call_911.wav", make_911_call())
    if "scream" in wanted:
        write_wav("scream.wav", make_scream())
    if "chime" in wanted:
        write_wav("interact_chime.wav", make_chime())
    if "swoosh" in wanted:
        write_wav("swoosh.wav", make_swoosh())
    print("Done.")


if __name__ == "__main__":
    sys.exit(main())
