"""Import/session/export using shipped executables and synthetic WAV/MP3/FLAC.

Python generates/inspects fixtures only; the application runs as a separate
native process. Also tests a package copy with the optional LAME DLL absent.
"""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np
import soundfile as sf

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from test_paths import CLI, BIN


def run(*args, check=True):
    result = subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=90)
    if check and result.returncode:
        raise RuntimeError(f"{args}: {result.returncode}\n{result.stdout}\n{result.stderr}")
    return result


def probe(path):
    return dict(line.split("=", 1) for line in run(CLI, "probe", path).stdout.splitlines() if "=" in line)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    absent = "--codec-absent" in sys.argv
    with tempfile.TemporaryDirectory(prefix="bc_portable_audio_") as directory:
        work = Path(directory)
        sr = 48000
        t = np.arange(sr * 2) / sr
        voice = .08 * np.sin(2 * np.pi * 180 * t)
        stereo = np.column_stack([voice, voice * .7])
        for extension, subtype in (("wav", "PCM_24"), ("flac", "PCM_24"), ("mp3", "MPEG_LAYER_III")):
            source = work / f"source.{extension}"
            sf.write(source, stereo, sr, subtype=subtype)
            original = digest(source)
            before = probe(source)
            assert int(before["channels"]) == 2 and int(before["sample_rate"]) == sr, before
            session = work / f"{extension}.bcnstudio.json"
            session.write_text(json.dumps({
                "schema": 2, "source": str(source), "source_sha256": original,
                "regions": [{"kind": 0, "start": 10000, "end": 30000,
                             "approved": True, "enabled": True, "from_detection": True,
                             "reduction_db": -12, "edit_mode": 0, "fade_ms": 15,
                             "decision_source": "automatic", "training_eligible": False}],
                "events": [], "corrections": []
            }), encoding="utf-8")
            out = work / f"out_{extension}"
            result = run(BIN / "bc_studio.exe", "--session-export", session, out, check=False)
            outputs = list(out.glob("*.mp3")) + list(out.glob("*.wav"))
            if absent and extension == "mp3":
                assert result.returncode != 0 and not outputs, (result.returncode, outputs)
                report = (out / "breathclick_export_report.json").read_text(encoding="utf-8")
                assert "libmp3lame" in report or "encoder" in report, report
            else:
                assert result.returncode == 0 and len(outputs) == 1, (result.returncode, outputs, result.stderr)
                after = probe(outputs[0])
                assert after["channels"] == before["channels"] and after["sample_rate"] == before["sample_rate"], after
                if extension != "mp3":
                    assert after["frames"] == before["frames"], (extension, before, after)
                else:
                    assert abs(int(after["frames"]) - int(before["frames"])) <= int(sr * .03), (before, after)
            assert digest(source) == original, f"Original changed: {source}"
            print(f"PORTABLE AUDIO OK: {extension}, stereo, duration, original hash; codec_absent={absent}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
