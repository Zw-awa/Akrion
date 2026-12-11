"""Windows rendering acceptance matrix. Run with the matching Qt bin on PATH."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

parser=argparse.ArgumentParser()
parser.add_argument('build',type=Path)
parser.add_argument('--matrix',action='store_true')
args=parser.parse_args()
build=args.build.resolve()
output=build/'ui-acceptance'
output.mkdir(exist_ok=True)
env=dict(os.environ,QT_QPA_PLATFORM='windows',QT_FORCE_STDERR_LOGGING='1',QT_FONT_DPI='96')
for key in ['QT_QUICK_BACKEND','QT_SCREEN_SCALE_FACTORS','AKRION_TEST_EMPTY','AKRION_TEST_DIALOG']:
    env.pop(key,None)
results=[]
with tempfile.TemporaryDirectory(prefix='ui-capture-',dir=build) as temp:
    root=Path(temp)
    env.update(AKRION_HOME=str(root/'profile'),AKRION_STORE=str(root/'runs'),AKRION_BUNDLES=str(build/'bundled'))
    config=root/'demo.json'
    subprocess.run([str(build/'akrion.exe'),'init',str(config)],env=env,check=True,capture_output=True)
    data=json.loads(config.read_text())
    data['scenario']={'input':{'component':'sine'},'noise':{'component':'none'},'algorithm':{'component':'passthrough'}}
    config.write_text(json.dumps(data))
    def capture(name,theme='light',size='1280x800',scale=1,dialog='',empty=False,tool='akrion.serial/connection',duration='.1'):
        runenv=dict(env,AKRION_SCREENSHOT=str(output/(name+'.png')),AKRION_TEST_METRICS=str(output/(name+'.json')),
                    AKRION_TEST_THEME=theme,AKRION_TEST_SIZE=size,QT_SCALE_FACTOR=str(scale),
                    AKRION_TEST_DURATION=duration,AKRION_TEST_WINDOW='1',AKRION_TEST_CONFIG=str(config),
                    AKRION_TEST_TOOL=tool,AKRION_TEST_DIALOG=dialog)
        if empty:runenv['AKRION_TEST_EMPTY']='1'
        result=subprocess.run([str(build/'akrion-gui.exe'),'--smoke-test'],env=runenv,
                              capture_output=True,text=True,encoding='utf-8',timeout=30)
        (output/(name+'.log')).write_text(result.stderr,encoding='utf-8')
        if result.returncode:raise RuntimeError(name+': '+result.stdout+result.stderr)
        metrics=json.loads((output/(name+'.json')).read_text())
        results.append(dict(name=name,requested_size=size,requested_scale=scale,**metrics))
        print(name,metrics,flush=True)
    capture('light-wave',duration='1',tool='akrion.records/recording')
    capture('dark-wave',theme='dark',duration='1',tool='akrion.records/recording')
    capture('light-empty',empty=True)
    capture('dark-settings',theme='dark',dialog='settings',empty=True)
    capture('light-plugins',dialog='plugins',empty=True)
    capture('records',tool='akrion.records/recording',empty=True)
    capture('narrow-settings',size='640x400',scale=2,dialog='settings',empty=True)
    capture('narrow-plugins',size='640x400',scale=2,dialog='plugins',empty=True)
    capture('narrow-wave',size='640x400',scale=2,duration='1')
    if args.matrix:
        for theme in ('light','dark','system'):
            for size in ('1280x800','1920x1080'):
                for scale in (1,1.25,1.5,2):
                    capture(f'{theme}-{size}-{scale}',theme,size,scale,empty=True)
    # A fully empty host and an independently built plugin must share the theme.
    installed=json.loads(subprocess.check_output([str(build/'akrion.exe'),'plugins','list'],env=env))
    for plugin in installed:subprocess.run([str(build/'akrion.exe'),'plugins','uninstall',plugin['id']],env=env,check=True,capture_output=True)
    capture('empty-host',empty=True)
    capture('empty-host-dark',theme='dark',empty=True)
    subprocess.run([str(build/'akrion.exe'),'plugins','install',str(build/'independent-sdk/package')],env=env,check=True,capture_output=True)
    capture('independent-dark',theme='dark',empty=True)
(output/'results.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
