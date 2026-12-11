"""Repeatable decoder/dispatch/waveform microbenchmark, not serial/GPU throughput."""
import json
import math
import os
from pathlib import Path
import statistics
import subprocess
import sys

build = Path(sys.argv[1]).resolve()
count = 250000
data = build / 'benchmark.ndjson'
with data.open('w', encoding='utf-8', newline='\n') as output:
    for i in range(count):
        frame = dict(schema='akrion.frame/1', device_time_us=i*1000, algo_tick=i,
                     emit_tick=i, seq=i, algo_id=1, algo_enabled=True,
                     values={f'ch{n}': round(math.sin(i*.01+n), 6) for n in range(8)})
        output.write(json.dumps(frame, separators=(',', ':'))+'\n')
env = dict(os.environ, QT_QPA_PLATFORM='offscreen')
results = []
for trial in range(3):
    for mode in ('direct', 'plugins'):
        result = subprocess.run([str(build/'akrion-stream-benchmark.exe'),mode,str(data)],
                                env=env,capture_output=True,text=True,timeout=60)
        if result.returncode:
            raise RuntimeError(result.stdout+result.stderr)
        row = json.loads(result.stdout)
        assert row['frames'] == count, row
        results.append(row)
summary = {mode:{key:statistics.median(row[key] for row in results if row['mode']==mode)
                 for key in results[0] if key != 'mode'} for mode in ('direct','plugins')}
report = dict(frames=count,channels=8,chunk_bytes=65536,snapshot_pixels=1000,
              snapshot_interval_ms=16,trials=results,median=summary)
(build/'benchmark-results.json').write_text(json.dumps(report,indent=2))
print(json.dumps(summary,indent=2))
