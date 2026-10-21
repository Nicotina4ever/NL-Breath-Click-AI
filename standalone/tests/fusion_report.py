"""Report di provenienza della fusione e valutazione su finestre annotate.

Non modifica soglie e non addestra nulla. Confronta DSP, Respiro-en e fusione
sulle copie di materiale_flat, mostra contributo esclusivo e valuta i match
contro le annotazioni complete disponibili (2209, 1921, 1922).
"""
import hashlib
import json
import os
import subprocess
import sys

ROOT = r"K:\AI\Auto_Editing\AI_BreathClick"
CLI = os.path.join(ROOT, "build", "bin", "Release", "bc_studio_cli.exe")
WORK = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\breathclick_studio\2026-10-21"
ANN = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\modello\annotazioni.txt"
OUT = os.path.join(WORK, "fusion_report")

FILES = {
    "1919": "1919.wav",
    "2209": "01-261013_2209.wav",
    "1921": "01-261015_1921.wav",
    "1922": "01-261015_1922.wav",
}


def run(*args):
    result = subprocess.run(args, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(f"{args}\n{result.stdout}\n{result.stderr}")
    return result


def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_annotations():
    truth = {}
    for line in open(ANN, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 4:
            continue
        name, kind, start, end = parts
        if kind != "fiato":
            continue
        truth.setdefault(name, []).append((float(start), float(end)))
    return truth


def score(events, truth):
    used = set()
    tp = 0
    for event in events:
        a, b = event["start_s"], event["end_s"]
        best = None
        for i, (x, y) in enumerate(truth):
            if i in used:
                continue
            overlap = max(0.0, min(b, y) - max(a, x))
            if overlap <= 0:
                continue
            coverage = overlap / max(1e-9, min(b - a, y - x))
            if coverage >= 0.25:
                best = i
                break
        if best is None:
            continue
        used.add(best)
        tp += 1
    return {"tp": tp, "fp": len(events) - tp, "fn": len(truth) - tp,
            "matched_truth": len(used)}


def main():
    os.makedirs(OUT, exist_ok=True)
    truth_all = parse_annotations()
    report = {"schema": 1, "note": "nessuna soglia modificata", "files": {}}
    for key, name in FILES.items():
        source = os.path.join(WORK, "input", name)
        entry = {"file": source, "methods": {}}
        analyses = {}
        for detector in ("dsp", "ai", "fusion"):
            path = os.path.join(OUT, f"{key}_{detector}.analysis.json")
            run(CLI, "analyze", source, "--detector", detector, "--json", path)
            analyses[detector] = json.load(open(path, encoding="utf-8"))
        for detector in ("dsp", "ai", "fusion"):
            data = analyses[detector]
            entry["methods"][detector] = {
                "events": len(data["events"]),
                "events_detail": data["events"],
                "excluded": data.get("excluded_events", []),
            }
            if detector == "fusion":
                sources = {}
                for event in data["events"]:
                    sources[event.get("source", "?")] = sources.get(event.get("source", "?"), 0) + 1
                entry["fusion_sources"] = sources
                entry["fusion_exclusive_dsp"] = [
                    e for e in data["events"] if e.get("source") == "dsp"]
        # AI/fusion render byte comparison
        hashes = {}
        for detector in ("ai", "fusion"):
            outdir = os.path.join(OUT, f"render_{key}_{detector}")
            run(CLI, "process", source, "--out-dir", outdir,
                "--detector", detector, "--reduction-db", "-12", "--fade-ms", "15")
            files = [p for p in os.listdir(outdir) if p.endswith(".wav")]
            assert len(files) == 1, files
            hashes[detector] = sha(os.path.join(outdir, files[0]))
        entry["ai_fusion_render_equal"] = hashes["ai"] == hashes["fusion"]
        entry["render_sha256"] = hashes
        if name in truth_all:
            entry["annotation"] = {
                "truth_breaths": len(truth_all[name]),
                "evaluation": {
                    detector: score(analyses[detector]["events"], truth_all[name])
                    for detector in ("dsp", "ai", "fusion")
                },
            }
        report["files"][key] = entry
    with open(os.path.join(OUT, "fusion_report.json"), "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2, ensure_ascii=False)

    lines = ["# Report fusione DSP + Respiro-en", "",
             "Nessuna soglia modificata; valutazione only-report.", ""]
    for key, entry in report["files"].items():
        lines.append(f"## {key}")
        lines.append(f"- AI/fusione render identici: {entry['ai_fusion_render_equal']}")
        lines.append(f"- sorgenti fusione: {entry.get('fusion_sources')}")
        lines.append(f"- contributo esclusivo DSP: {len(entry.get('fusion_exclusive_dsp', []))}")
        if "annotation" in entry:
            lines.append(f"- verità: {entry['annotation']['truth_breaths']} respiri")
            for detector, ev in entry["annotation"]["evaluation"].items():
                lines.append(f"  - {detector}: TP {ev['tp']}, FP {ev['fp']}, FN {ev['fn']}")
        lines.append("")
    open(os.path.join(OUT, "fusion_report.md"), "w", encoding="utf-8").write("\n".join(lines))
    print(json.dumps({k: {
        "fusion_sources": v.get("fusion_sources"),
        "exclusive_dsp": len(v.get("fusion_exclusive_dsp", [])),
        "ai_fusion_equal": v["ai_fusion_render_equal"],
        "annotation": v.get("annotation"),
    } for k, v in report["files"].items()}, indent=2))
    print("FUSION REPORT OK", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main())
