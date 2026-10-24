"""Execute native slice/plan/render and the actual background worker on synthetic media."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import numpy as np
import soundfile as sf

repo = Path(__file__).resolve().parents[2]
exe = Path(os.environ['BC_TEST_BIN']) / 'bc_studio_cli.exe'
worker = repo / 'reaper' / 'bc_job.ps1'

def call(*args, ok=True):
    result = subprocess.run([str(exe), *map(str, args)], capture_output=True, timeout=40)
    assert (result.returncode == 0) == ok, (args, result.stdout, result.stderr)
    return result

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

with tempfile.TemporaryDirectory(prefix='bc_reaper_bridge_') as temp:
    assert json.loads(call('capabilities').stdout)['reaper_bridge'] == 1
    root = Path(temp) / 'caffè 🎙'; root.mkdir()
    rate = 48000
    t = np.arange(rate * 3) / rate
    samples = np.stack((.2*np.sin(2*np.pi*330*t), .1*np.sin(2*np.pi*220*t)), axis=1).astype('float32')
    for extension, subtype in [('wav', 'FLOAT'), ('flac', 'PCM_24'), ('mp3', 'MPEG_LAYER_III')]:
        source = root / f'source.{extension}'
        sf.write(source, samples, rate, subtype=subtype)
        before = sha(source)
        segment = root / f'{extension}_segment.wav'
        call('slice', source, '--out', segment, '--start', '.25', '--duration', '1.5')
        audio, sr = sf.read(segment, dtype='float32', always_2d=True)
        reference, _ = sf.read(source, dtype='float32', always_2d=True)
        assert sr == rate and audio.shape == (72000, 2)
        # Different MP3 decoders need bounded tolerance; WAV crop must be exact.
        delta = np.max(np.abs(audio-reference[12000:84000]))
        assert delta <= (0 if extension == 'wav' else .005), (extension, delta)
        meta = json.loads(Path(str(segment)+'.source.json').read_text())
        assert meta['source_sha256'] == before and meta['source_start_frame'] == 12000
        call('slice', source, '--out', source, '--start', '0', '--duration', '1', ok=False)
        call('slice', source, '--out', segment, '--start', '0', '--duration', '1', ok=False)
        for offset, duration in [('nan', '1'), ('0', 'inf'), ('-1', '1'), ('2.5', '2')]:
            call('slice', source, '--out', root/'invalid.wav', '--start', offset, '--duration', duration, ok=False)
        call('verify-source', source, '--sha256', before)
        call('verify-source', source, '--sha256', '0'*64, ok=False)
        assert sha(source) == before
    # Full real worker, including safe Windows argv paths and a genuine hash conflict.
    source = root/'source.wav'
    jobroot = root/'analysis'; jobroot.mkdir()
    request = dict(mode='analyze', exe=str(exe), source=str(source), offset=.25, duration=1.5,
                   detector='dsp', reduction_db=-12, fade_ms=15)
    def run_job(folder, data, cancel=False):
        path = folder/'request.json'; path.write_text(json.dumps(data), encoding='utf-8')
        if cancel: (folder/'cancel').touch()
        subprocess.run(['powershell','-NoProfile','-NonInteractive','-ExecutionPolicy','Bypass',
                        '-File', str(worker), '-Request', str(path)], check=True, capture_output=True, timeout=45)
        return json.loads((folder/'result.json').read_text(encoding='utf-8-sig'))
    result = run_job(jobroot, request)
    assert result['status'] == 'complete', result
    plan = json.loads(Path(result['plan']).read_text(encoding='utf-8-sig'))
    plan['events'] = [dict(kind=0, start=12000, end=24000, mode='attenuate', enabled=True,
                           approved=True, state='manual', manual_operation=True, decision_source='user',
                           training_eligible=False, fade_ms=0, keep_fraction=.5)]
    for mode, frames in [('attenuate',72000),('silence',72000),('cut',60000),('halve',66000)]:
        folder = root/mode; folder.mkdir()
        plan['events'][0]['mode'] = mode
        path = folder/'reviewed.json'; path.write_text(json.dumps(plan), encoding='utf-8')
        output = run_job(folder, dict(mode='render',exe=str(exe),source=str(source),source_sha256=sha(source),
                                     prepared=result['prepared'],plan=str(path)))
        assert output['status'] == 'complete', output
        edited, _ = sf.read(output['output'], always_2d=True)
        assert len(edited) == frames, (mode, len(edited))
        if mode in ('attenuate','silence'):
            base, _ = sf.read(result['prepared'], always_2d=True)
            assert np.array_equal(edited[:12000], base[:12000]) and np.array_equal(edited[24000:],base[24000:])
            if mode=='silence': assert np.max(np.abs(edited[12000:24000])) == 0
    cancelled = root/'cancelled'; cancelled.mkdir()
    assert run_job(cancelled, request, cancel=True)['status'] == 'cancelled'
    stale = root/'stale'; stale.mkdir()
    before = sha(source)
    stale_result = run_job(stale, dict(mode='render',exe=str(exe),source=str(source),source_sha256='0'*64,
                                     prepared=result['prepared'],plan=str(path)))
    assert stale_result['status'] == 'failed' and not (stale/'input_edit.wav').exists()
    assert sha(source) == before
print('REAPER BRIDGE OK: real native WAV/MP3/FLAC crop, four edit modes, worker argv, cancellation and source conflict')
