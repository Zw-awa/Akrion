"""Compare an existing 0.2 executable with the refactored CLI on the same seed/config."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

old = Path(sys.argv[1]).resolve()
build = Path(sys.argv[2]).resolve()
new = build/'akrion.exe'
with tempfile.TemporaryDirectory(prefix='legacy-', dir=build) as directory:
    root=Path(directory)
    env=dict(os.environ,AKRION_HOME=str(root/'home'),AKRION_BUNDLES=str(build/'bundled'))
    def run(exe,*args):
        result=subprocess.run([str(exe),*map(str,args)],env=env,capture_output=True,
                              text=True,encoding='utf-8',timeout=30)
        if result.returncode:raise RuntimeError(result.stdout+result.stderr)
        return result.stdout
    config=root/'config.json'
    run(old,'init',config)
    records=[]
    for label,exe in [('before',old),('after',new)]:
        store=root/label
        run(exe,'demo','--config',config,'--seed','42','--duration','0.5','--store',store,'--json')
        directories=list(store.iterdir())
        path=next(p for p in directories if p.is_dir())
        run(new,'validate',path)
        output=root/(label+'.ndjson')
        run(new,'export',path,'--format','ndjson','--output',output)
        frames=[json.loads(line) for line in output.read_text().splitlines()]
        fields=['device_time_us','seq','algo_tick','emit_tick','algo_id','algo_enabled','values']
        records.append([{key:frame[key] for key in fields} for frame in frames])
        archive=root/(label+'.akrion')
        run(new,'pack',path,'--output',archive)
        run(new,'unpack',archive,'--output',root/(label+'-unpacked'))
        run(new,'validate',root/(label+'-unpacked'))
        run(new,'replay',path,'--speed','10000')
    assert records[0]==records[1], 'Numeric sample or device metadata changed'
    assert len(records[0])==50
    report={'frames':50,'seed':42,'numeric_and_device_metadata_identical':True,
            'legacy_read_validate_export_archive_replay':True}
    (build/'legacy-results.json').write_text(json.dumps(report,indent=2))
    print(json.dumps(report))
