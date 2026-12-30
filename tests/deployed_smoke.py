"""Smoke a standalone desktop bundle without a developer Qt environment."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

package = Path(sys.argv[1]).resolve()
output = Path(sys.argv[2]).resolve()
output.mkdir(parents=True, exist_ok=True)
env = dict(os.environ)
for key in list(env):
    if key.upper().startswith(('QT_', 'QML', 'AKRION_')):
        env.pop(key)
env['PATH'] = os.pathsep.join(p for p in env.get('PATH', '').split(os.pathsep)
                            if 'qt' not in p.lower() and 'mingw' not in p.lower())
suffix = '.exe' if os.name == 'nt' else ''
env['QT_QPA_PLATFORM'] = 'windows' if suffix else 'offscreen'
if not suffix:
    env['QT_QUICK_BACKEND'] = 'software'
    env.pop('LD_LIBRARY_PATH', None)
env['QT_FORCE_STDERR_LOGGING'] = '1'
with tempfile.TemporaryDirectory(prefix='akrion-package-') as temp:
    env.update(AKRION_HOME=temp+'/profile', AKRION_STORE=temp+'/runs')
    profile = Path(temp) / 'profile'
    profile.mkdir()
    for theme, language, title in [('light', 'en', 'Settings'), ('dark', 'zh-CN', '设置')]:
        (profile / 'appearance.json').write_text(json.dumps({'language': language}), encoding='utf-8')
        metrics = output / (theme + '.json')
        env['AKRION_TEST_METRICS'] = str(metrics)
        metrics.unlink(missing_ok=True)
        env.update(AKRION_TEST_THEME=theme, AKRION_SCREENSHOT=str(output/(theme+'.png')))
        result = subprocess.run([str(package/('akrion-gui' + suffix)), '--smoke-test'], cwd=package,
                                env=env, capture_output=True, text=True, timeout=30)
        (output/(theme+'.log')).write_text(result.stdout+result.stderr, encoding='utf-8')
        if result.returncode:
            raise RuntimeError(result.stdout+result.stderr)
        actual = json.loads(metrics.read_text(encoding='utf-8'))
        if actual['language'] != language or actual['settingsTitle'] != title:
            raise RuntimeError(f'Unexpected language in packaged application: {actual}')
    result = subprocess.run([str(package/('akrion' + suffix)), 'doctor', '--json'], cwd=package,
                            env=env, capture_output=True, text=True, timeout=30)
    if result.returncode:
        raise RuntimeError(result.stdout+result.stderr)
    machine = subprocess.run([package / ('akrion' + suffix), '--headless', '--stdin'],
                             input='{"args":["doctor"]}\n', cwd=package, env=env, capture_output=True,
                             text=True, encoding='utf-8', check=True, timeout=30)
    envelope = json.loads(machine.stdout)
    if envelope['schema'] != 'akrion.cli/1' or envelope['data'] != json.loads(result.stdout):
        raise RuntimeError('Headless diagnostics differ from the CLI')
    (output/'doctor.json').write_text(result.stdout, encoding='utf-8')
    doctor = json.loads(result.stdout)
    expected = {'akrion.algorithms', 'akrion.ndjson', 'akrion.records', 'akrion.serial', 'akrion.waveform'}
    active = {p['id'] for p in doctor['plugins'] if p['active']}
    if not doctor['ok'] or active != expected or len(doctor['plugins']) != len(expected):
        raise RuntimeError(f'Unexpected default bundle: {doctor}')
print('Standalone desktop GUI (light/dark) and CLI passed without developer Qt paths.')
