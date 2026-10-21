"""Test della coda batch revisionata: solo file con piano vengono applicati.

Usa i piani revisionati reali di 1919/2209; gli altri WAV restano da_rivedere.
Non modifica gli originali.
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = r"K:\AI\Auto_Editing\AI_BreathClick"
CLI = os.path.join(ROOT, "build", "bin", "Release", "bc_studio_cli.exe")
WORK = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\breathclick_studio\2026-10-21"
INPUT = os.path.join(WORK, "input")
PLANS = os.path.join(WORK, "review_plans")


def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    if not all(os.path.exists(p) for p in (CLI, INPUT, PLANS)):
        print("SKIP: CLI o dati non disponibili")
        return 0
    before = {n: sha(os.path.join(INPUT, n)) for n in os.listdir(INPUT) if n.endswith(".wav")}
    temp = tempfile.mkdtemp(prefix="bc_batch_review_")
    try:
        result = subprocess.run(
            [CLI, "batch-review", INPUT, "--out-dir", temp, "--plans", PLANS],
            capture_output=True, text=True)
        assert result.returncode == 0, (result.stdout, result.stderr)
        report_path = os.path.join(temp, "batch_review_report.json")
        report = json.load(open(report_path, encoding="utf-8"))
        assert report["applied"] == 2, report
        assert report["skipped"] >= 2, report
        statuses = {item["status"] for item in report["files"]}
        assert "applicato" in statuses and "da_rivedere" in statuses, statuses
        for name, digest in before.items():
            assert sha(os.path.join(INPUT, name)) == digest, name
        wavs = [n for n in os.listdir(temp) if n.endswith(".wav")]
        assert len(wavs) == 2, wavs
        sys.path.insert(0, os.path.join(ROOT, "standalone", "tests"))
        from riff_strict import parse
        for name in wavs:
            parse(os.path.join(temp, name))
        print("BATCH REVIEW TEST OK", report["applied"], report["skipped"])
        return 0
    finally:
        shutil.rmtree(temp, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
