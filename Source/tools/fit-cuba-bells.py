#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy>=1.26,<3", "scipy>=1.11,<2"]
# ///
# SPDX-License-Identifier: MIT
"""Generate modal estimates from a local export of the Pulso recordings service."""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.optimize import lsq_linear
from scipy.signal import find_peaks

# Service preset and the first of the adjacent open, body and damped notes.
# Cross-preset duplicates were screened by spectral similarity and modal pitch.
BELLS = (
    ("Mambo 1", "hand-percussions-set-1", 90),
    ("Mambo 2", "hand-percussions-set-2", 90),
    ("Mambo 3", "timbales-set-3", 78),
    ("Cha Cha 1", "hand-percussions-set-4", 90),
    ("Cha Cha 2", "hand-percussions-set-5", 90),
    ("Cha Cha 3", "hand-percussions-set-6", 90),
    ("Bongo 1", "hand-percussions-set-7", 90),
    ("Bongo 2", "hand-percussions-set-8", 90),
)
TRAINING = ((71, 1), (99, 1), (99, 2))
HOLDOUT = ((113, 3),)
RATE = 48000


def hits(directory, preset, note, takes=TRAINING):
    for velocity, take in takes:
        path = directory / preset / f"{note}-{velocity}-{take}.wav"
        rate, audio = wavfile.read(path)
        if rate != RATE or not np.issubdtype(audio.dtype, np.integer):
            raise ValueError(f"Expected 48 kHz PCM in {path}")
        x = audio.astype(float)
        if x.ndim > 1:
            x = x.mean(axis=1)
        x /= np.iinfo(audio.dtype).max
        start = np.flatnonzero(abs(x) > .012 * max(abs(x)))
        if len(start) == 0:
            raise ValueError(f"Silent capture in {path}")
        yield x[start[0]:start[0] + RATE]


def modes(open_hits, body_hits):
    # Select resonances common to several takes, with both striking surfaces
    # contributing to the bank. Early and sustained windows catch short modes
    # without selecting isolated FFT peaks from the contact transient.
    scores = []
    for group in (open_hits, body_hits):
        parts = []
        for x in group:
            for start, end in ((4, 67), (12, 160)):
                window = x[start * 48:end * 48]
                part = abs(np.fft.rfft(window * np.hanning(len(window)), RATE))[:9500]
                parts.append(part / max(part.max(), 1e-9))
        scores.append(np.mean(parts, axis=0))
    total = np.maximum(scores[0], .70 * scores[1])
    peaks = find_peaks(total, distance=23)[0]
    eligible = peaks[(peaks >= 270) & (peaks <= 9000)]
    chosen = sorted(sorted(eligible, key=lambda f: total[f], reverse=True)[:16])
    if len(chosen) != 16:
        raise ValueError("Expected 16 identifiable modal peaks")
    first = max((f for f in chosen if f < 1400), key=lambda f: scores[0][f])
    chosen.remove(first)
    return [first] + chosen


def modal_envelopes(group, frequencies):
    # Demodulate a narrow band around each peak. Aggregate amplitudes across
    # takes after a single shared gain adjustment per paired capture.
    centers = np.arange(22, 227, 9) * .001
    width = 1824
    window = np.hanning(width)
    oscillators = np.exp(-2j * np.pi * np.outer(frequencies, np.arange(width) / RATE)) * window
    starts = (centers * RATE).astype(int) - width // 2
    magnitudes = [abs(oscillators @ np.stack([x[s:s + width] for s in starts]).T)
                  for x in group]
    return centers, np.median(magnitudes, axis=0)


def fit_modes(directory, preset, start):
    mouth = list(hits(directory, preset, start))
    body = list(hits(directory, preset, start + 1))
    for i in range(len(mouth)):
        normalizer = max(abs(mouth[i]))
        mouth[i] /= normalizer
        body[i] /= normalizer
    frequencies = modes(mouth, body)
    t, mouth_env = modal_envelopes(mouth, frequencies)
    _, body_env = modal_envelopes(body, frequencies)
    fit = []
    for i, hz in enumerate(frequencies):
        m, b = mouth_env[i], body_env[i]
        target = m if m[:4].max() >= b[:4].max() else b
        use = (target >= target[:4].max() * .025) & (t <= .152)
        if np.count_nonzero(use) < 4:
            use[:4] = True
        design = np.array([np.ones_like(t), -t, np.expm1(-t / .024)]).T
        params = lsq_linear(design[use], np.log(np.maximum(target[use], 1e-8)),
                            bounds=([-20, 8, 0], [12, 150, 2.8])).x
        # Preserve the fitted sustained loss. Estimating the strike amplitude
        # near 20 ms avoids extrapolating a noisy partial through the attack.
        _, loss, early = params
        compensate = np.exp(loss * t[:2] + early * (1 - np.exp(-t[:2] / .024)))
        gains = [float(np.median(env[:2] * compensate)) for env in (m, b)]
        fit.append([hz, loss, early, *gains])
    peak = max(row[3] for row in fit)
    for i, row in enumerate(fit):
        # Signed analytic coupling is retained across the two surfaces.
        # The takes cannot supply a repeatable absolute modal phase.
        sign = -1 if i % 2 else 1
        row[3:] = [sign * np.clip(gain / peak, 0.004, 2.4) for gain in row[3:]]
    return fit


def decay_slope(x):
    centers = np.arange(18, 112, 8) * .001
    windows = [x[int(t * RATE) - 240:int(t * RATE) + 240] for t in centers]
    rms = np.sqrt(np.mean(np.square(windows), axis=1))
    usable = rms > rms.max() * .018
    return -np.polyfit(centers[usable], np.log(rms[usable]), 1)[0]


def grip_scale(directory, preset, first):
    open_loss = np.median([decay_slope(x) for x in hits(directory, preset, first)])
    damped_loss = np.median([decay_slope(x) for x in hits(directory, preset, first + 2)])
    # Refer to the engine's nominal extra loss on a dry strike (about 25/s).
    # The room and articulation labels are uncertain, so bound the correction.
    return np.clip((damped_loss - open_loss) / 25, .35, 1.35)


def header(directory):
    lines = [
        "// SPDX-License-Identifier: MIT", "#pragma once",
        "// Modal estimates from the Pulso Cuba WAV exports.",
        "// Generated by tools/fit-cuba-bells.py. No recorded audio is included.",
        "constexpr ShellBank cubaBanks[] = {",
    ]
    for name, preset, first in BELLS:
        fit = fit_modes(directory, preset, first)
        lines.append(f"    {{{{ // {name}")
        for hz, loss, early, mouth, body in fit:
            lines.append(f"        {{{hz:4d}, {loss:6.2f}, {early:.2f}, {mouth:7.4f}, {body:7.4f}}},")
        lines.append(f"    }}, 0.25, 0.31, {grip_scale(directory, preset, first):.3f}}},")
    return "\n".join(lines + ["};", ""])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("recordings", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.write_text(header(args.recordings))
