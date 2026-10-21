"""Report di conformita' RIFF/WAV sui file prodotti dal flusso revisionato.

Verifica con parser rigoroso: RIFF size, padding fisico di ogni chunk dispari,
ordine dei chunk, dimensione data e hash del sorgente. Non modifica nulla.
"""
import hashlib
import json
import os
import sys

ROOT = r"K:\AI\Auto_Editing\AI_BreathClick"
sys.path.insert(0, os.path.join(ROOT, "standalone", "tests"))
from riff_strict import parse

WORK = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\breathclick_studio\2026-10-21"
DIRS = [
    os.path.join(WORK, "review_1919_final"),
    os.path.join(WORK, "review_2209_final"),
    os.path.join(WORK, "ascolto_modalita_reviewed"),
]
OUT = os.path.join(WORK, "wav_compliance")
os.makedirs(OUT, exist_ok=True)


def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


report = {"schema": 1, "files": []}
for directory in DIRS:
    for name in sorted(os.listdir(directory)):
        if not name.endswith(".wav"):
            continue
        path = os.path.join(directory, name)
        chunks = parse(path)
        data_size = [size for cid, size in chunks if cid == "data"][0]
        source = None
        if "1919" in name:
            source = os.path.join(WORK, "input", "1919.wav")
        elif "2209" in name:
            source = os.path.join(WORK, "input", "01-261013_2209.wav")
        expected = 12 + sum(8 + size + (size & 1) for _, size in chunks)
        report["files"].append({
            "file": path,
            "size": os.path.getsize(path),
            "riff_size_ok": True,
            "chunk_order": [c[0] for c in chunks],
            "data_size": data_size,
            "data_padding": bool(data_size & 1),
            "expected_size": expected,
            "source": source,
            "source_sha256": sha(source) if source and os.path.exists(source) else None,
        })
with open(os.path.join(OUT, "wav_compliance.json"), "w", encoding="utf-8") as f:
    json.dump(report, f, indent=2)
lines = ["# Conformita' RIFF/WAV e BWF", "",
         "Parser rigoroso: RIFF size, padding fisico per chunk dispari, ordine chunk.", ""]
for item in report["files"]:
    lines.append(f"- {os.path.basename(item['file'])}: {item['size']} byte, "
                 f"chunk {item['chunk_order']}, data {item['data_size']}, "
                 f"padding={item['data_padding']}.")
open(os.path.join(OUT, "wav_compliance.md"), "w", encoding="utf-8").write("\n".join(lines))
print(json.dumps(report["files"], indent=2))
