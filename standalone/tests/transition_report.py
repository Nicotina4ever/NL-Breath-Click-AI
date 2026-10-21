"""Misura i raccordi Taglia/Dimezza sui file revisionati 1919.

Non modifica audio: per ogni giunzione TimeMap misura il salto massimo tra
campioni adiacenti e il RMS locale. Serve a documentare la baseline fade-out/
fade-in, non a certificare la qualita' percettiva.
"""
import json
import os
import sys

import numpy as np
import soundfile as sf

WORK = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\breathclick_studio\2026-10-21"
FILES = [
    os.path.join(WORK, "review_1919_final", "1919_reviewed_cut.wav"),
    os.path.join(WORK, "review_1919_final", "1919_reviewed_halve.wav"),
]
OUT = os.path.join(WORK, "transition_report")
os.makedirs(OUT, exist_ok=True)
report = []
for path in FILES:
    audio, sr = sf.read(path, dtype="float32")
    if audio.ndim > 1:
        audio = audio[:, 0]
    edit = json.load(open(path + ".edit.json", encoding="utf-8"))
    joins = []
    for segment in edit["time_map"][1:]:
        pos = segment["edited_start"]
        radius = int(round(0.015 * sr))
        lo = max(1, pos - radius)
        hi = min(len(audio) - 1, pos + radius)
        jumps = np.abs(np.diff(audio[lo:hi + 1]))
        joins.append({
            "edited_pos": pos,
            "seconds": pos / sr,
            "max_adjacent_jump": float(jumps.max()) if len(jumps) else 0.0,
            "rms_local": float(np.sqrt(np.mean(audio[lo:hi] ** 2))) if hi > lo else 0.0,
        })
    report.append({"file": path, "joins": joins})
with open(os.path.join(OUT, "transition_report.json"), "w", encoding="utf-8") as f:
    json.dump(report, f, indent=2)
lines = ["# Raccordi Taglia/Dimezza — misura baseline", ""]
for item in report:
    lines.append(f"## {os.path.basename(item['file'])}")
    for j in item["joins"]:
        lines.append(f"- giunzione a {j['seconds']:.6f} s: salto max "
                     f"{j['max_adjacent_jump']:.6f}, RMS locale {j['rms_local']:.6f}")
    lines.append("")
lines.append("La misura non dimostra assenza di artefatti percettivi; il "
             "raccordo e' una rampa fade-out/fade-in e va ascoltato.")
open(os.path.join(OUT, "transition_report.md"), "w", encoding="utf-8").write("\n".join(lines))
print(json.dumps(report, indent=2))
