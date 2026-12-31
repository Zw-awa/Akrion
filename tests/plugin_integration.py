"""Black-box tests against real native plugin binaries and isolated profiles."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

BUILD = Path(sys.argv.pop(1)).resolve()
EXE = BUILD / ('akrion.exe' if os.name == 'nt' else 'akrion')


class Plugins(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cache={}
        for line in (BUILD/'CMakeCache.txt').read_text().splitlines():
            if '=' in line and ':' in line and not line.startswith('//'):
                key,value=line.split('=',1);cache[key.split(':')[0]]=value
        cls.sample_build=BUILD/'independent-sdk'
        source=Path(__file__).resolve().parents[1]
        args=[cache['CMAKE_COMMAND'],'-S',str(source/'examples/plugins/hello'),'-B',str(cls.sample_build),
              '-G',cache['CMAKE_GENERATOR'],'-DAKRION_SDK='+str(source/'include'),
              '-DQt6_DIR='+cache['Qt6_DIR'],'-DCMAKE_BUILD_TYPE='+cache['CMAKE_BUILD_TYPE'],
              '-DCMAKE_CXX_COMPILER='+cache['CMAKE_CXX_COMPILER'],'-DCMAKE_MAKE_PROGRAM='+cache['CMAKE_MAKE_PROGRAM']]
        for cmd in (args,[cache['CMAKE_COMMAND'],'--build',str(cls.sample_build),'--parallel','2']):
            result=subprocess.run(cmd,capture_output=True,text=True,timeout=120)
            if result.returncode:raise RuntimeError(result.stdout+result.stderr)

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='akrion-plugin-', dir=BUILD)
        self.root = Path(self.temp.name)
        self.env = dict(os.environ, AKRION_HOME=str(self.root/'home'),
                        AKRION_STORE=str(self.root/'runs'), AKRION_BUNDLES=str(BUILD/'bundled'))

    def tearDown(self):
        self.temp.cleanup()

    def run_cli(self, *args, code=0, env=None):
        result = subprocess.run([str(EXE), *map(str,args)], env=env or self.env,
                                capture_output=True, text=True, encoding='utf-8', timeout=30)
        self.assertEqual(result.returncode, code, result.stdout + result.stderr)
        return result.stdout

    def installed(self):
        return {x['id']:x for x in json.loads(self.run_cli('plugins','list'))}

    def package(self, name='test.fixture'):
        source = BUILD / ('fixtures' if name.startswith('test.') else 'bundled') / name
        dest = self.root / ('package-'+name)
        shutil.copytree(source,dest)
        return dest

    def change_manifest(self, path, **changes):
        file = path/'plugin.json'
        value = json.loads(file.read_text())
        value.update(changes)
        file.write_text(json.dumps(value))

    def test_defaults_empty_restart_restore(self):
        initial = self.installed()
        self.assertEqual(len(initial),5)
        self.assertTrue(all(p['active'] for p in initial.values()))
        for name in initial:
            self.run_cli('plugins','uninstall',name)
        self.assertEqual(self.installed(),{})
        self.assertEqual(self.installed(),{})  # no default reinstallation
        self.assertNotIn('demo',self.run_cli('help'))
        self.run_cli('demo','--duration','0.01',code=2)
        self.run_cli('plugins','restore')
        self.assertTrue(all(p['active'] for p in self.installed().values()))

    def test_legacy_upgrade_preserves_profile_and_user_choices(self):
        run = json.loads(self.run_cli('demo', '--duration', '0.05', '--json'))['data']['run_id']
        self.run_cli('plugins', 'disable', 'akrion.serial')
        self.run_cli('plugins', 'uninstall', 'akrion.waveform')
        self.run_cli('plugins', 'install', self.package())
        profile = self.root / 'home'
        state_file = profile / 'state.json'
        state = json.loads(state_file.read_text())
        for item in state['plugins'].values():
            item.pop('origin', None)
            item.pop('digest', None)
        state_file.write_text(json.dumps(state))
        settings = profile / 'settings' / 'akrion.serial.json'
        settings.parent.mkdir(exist_ok=True)
        settings.write_text('{"baud":115200}')
        old = state['plugins']['akrion.records']['path']
        self.change_manifest(Path(old), version='0.2.0', api=1)
        self.run_cli('--safe', 'plugins', 'list')
        self.assertEqual(json.loads(state_file.read_text()), state)
        current = self.installed()
        upgraded = json.loads(state_file.read_text())['plugins']
        self.assertNotEqual(upgraded['akrion.records']['path'], old)
        self.assertTrue(current['akrion.records']['active'])
        self.assertFalse(current['akrion.serial']['enabled'])
        self.assertNotIn('akrion.waveform', current)
        self.assertEqual(upgraded['test.fixture'], state['plugins']['test.fixture'])
        self.assertEqual(settings.read_text(), '{"baud":115200}')
        self.run_cli('validate', run)
        self.assertEqual(json.loads(state_file.read_text())['plugins'], upgraded)

    def test_bundle_refresh_is_atomic_and_skips_manual_replacements(self):
        self.run_cli('plugins', 'uninstall', 'akrion.serial')
        self.run_cli('plugins', 'install', self.package('akrion.serial'))
        state_file = self.root / 'home' / 'state.json'
        before = json.loads(state_file.read_text())
        bundles = self.root / 'updates'
        shutil.copytree(BUILD / 'bundled', bundles)
        self.env['AKRION_BUNDLES'] = str(bundles)
        self.change_manifest(bundles / 'akrion.serial', version='1.0.0')
        panel = bundles / 'akrion.algorithms' / 'Panel.qml'
        panel.write_bytes(panel.read_bytes() + b'\n// new build\n')
        self.change_manifest(bundles / 'akrion.records', requires=['missing.plugin'])
        self.assertTrue(self.installed()['akrion.records']['active'])
        self.assertEqual(json.loads(state_file.read_text()), before)
        self.change_manifest(bundles / 'akrion.records', requires=[], version='1.0.0')
        self.installed()
        after = json.loads(state_file.read_text())['plugins']
        self.assertEqual(after['akrion.serial'], before['plugins']['akrion.serial'])
        self.assertEqual((Path(after['akrion.algorithms']['path']) / 'Panel.qml').read_bytes(), panel.read_bytes())
        self.change_manifest(bundles / 'akrion.records', version='0.2.0')
        self.installed()
        self.assertEqual(json.loads(state_file.read_text())['plugins'], after)

    def test_failed_native_upgrade_restarts_with_previous_payload(self):
        bundles = self.root / 'updates'
        fixture = bundles / 'test.fixture'
        shutil.copytree(BUILD / 'fixtures/test.fixture', fixture)
        self.env['AKRION_BUNDLES'] = str(bundles)
        self.assertTrue(self.installed()['test.fixture']['active'])
        state = self.root / 'home' / 'state.json'
        original = state.read_bytes()
        self.change_manifest(fixture, version='1.0.1')
        self.run_cli('plugins', 'list', code=3, env=dict(self.env, AKRION_TEST_FAIL='1'))
        self.assertEqual(state.read_bytes(), original)
        self.assertTrue(self.installed()['test.fixture']['active'])
        self.assertEqual(state.read_bytes(), original)
        self.change_manifest(fixture, version='1.0.2')
        self.assertTrue(self.installed()['test.fixture']['active'])
        self.assertNotEqual(state.read_bytes(), original)
        self.assertFalse((state.parent / 'bundle-attempt.json').exists())

    def test_manual_update_and_rollback(self):
        package = self.package()
        self.run_cli('plugins', 'install', package)
        self.run_cli('plugins', 'disable', 'test.fixture')
        self.change_manifest(package, version='1.1.0', requires=['missing.plugin'])
        self.run_cli('plugins', 'update', 'test.fixture', package, code=2)
        self.assertEqual(self.installed()['test.fixture']['version'], '1.0.0')
        self.change_manifest(package, requires=[])
        self.run_cli('--headless', 'plugins', 'update', 'test.fixture', package)
        info = json.loads(self.run_cli('--headless', 'plugins', 'info', 'test.fixture'))['data']
        self.assertEqual(info['origin'], 'manual')
        self.assertEqual(info['version'], '1.1.0')
        self.assertTrue(info['rollbackAvailable'])
        self.assertFalse(info['enabled'])
        self.run_cli('--safe', 'plugins', 'rollback', 'test.fixture')
        self.assertEqual(self.installed()['test.fixture']['version'], '1.0.0')
        self.run_cli('plugins', 'rollback', 'test.fixture', code=2)
        self.run_cli('plugins', 'update', 'akrion.serial', package, code=2)

    def test_headless_pipe_and_stream(self):
        env = dict(self.env, QT_QPA_PLATFORM='missing-platform')
        env.pop('DISPLAY', None)
        def request(line, code=0):
            result = subprocess.run([EXE, '--headless', '--stdin'], env=env, input=line + '\n',
                                    capture_output=True, text=True, encoding='utf-8', timeout=15)
            self.assertEqual(result.returncode, code, result.stdout + result.stderr)
            messages = [json.loads(row) for row in result.stdout.splitlines()]
            self.assertEqual(messages[-1]['schema'], 'akrion.cli/1')
            self.assertEqual(messages[-1]['ok'], code == 0)
            return messages
        for bad in ['{', '{"args":[]}', '{"args":[2]}', '{"args":["unknown"]}',
                    '{"args":["record"]}', '{"args":["demo","--invalid"]}']:
            request(bad, 2)
        self.assertIsInstance(json.loads(self.run_cli('plugins', 'list', '--json')), list)
        for command in ['commands', 'version', 'doctor', 'ports', 'components', 'plugins']:
            request(json.dumps({'args': [command]}))
        result = request('{"args":["demo","--duration","0.05"]}')
        run = result[-1]['data']['run_id']
        request(json.dumps({'args': ['validate', run]}))
        replay = request(json.dumps({'args': ['replay', run, '--speed', '1000', '--frames']}))
        self.assertGreater(len(replay), 2)
        self.assertEqual(replay[0]['type'], 'started')
        self.assertTrue(all(m['schema'] == 'akrion.cli.event/1' for m in replay[:-1]))
        self.assertTrue(all(m['type'] == 'frame' for m in replay[1:-1]))
        self.assertEqual(replay[-1]['data']['frames'], len(replay) - 2)

    def test_safe_mode_preserves_enabled_configuration(self):
        plugins=json.loads(self.run_cli('--safe','plugins','list'))
        self.assertTrue(all(p['enabled'] and not p['active'] for p in plugins))
        self.assertTrue(all(p['active'] for p in self.installed().values()))

    def test_failed_activation_rolls_back_commands_and_stops(self):
        self.run_cli('plugins','install',self.package())
        env=dict(self.env, AKRION_TEST_FAIL='1', AKRION_TEST_STOP_LOG=str(self.root/'stopped'))
        self.assertNotIn('fixture-ping',self.run_cli('help',env=env))
        state=json.loads(self.run_cli('plugins','list',env=env))
        failed=next(p for p in state if p['id']=='test.fixture')
        self.assertIn('Intentional',failed['error'])
        self.assertTrue((self.root/'stopped').read_text().count('stopped')>=1)
        self.assertIn('alive',self.run_cli('fixture-ping'))

    def test_dependency_removal_requires_confirmation(self):
        package=self.package()
        self.change_manifest(package,requires=['akrion.ndjson'])
        self.run_cli('plugins','install',package)
        self.assertTrue(self.installed()['test.fixture']['active'])
        self.run_cli('plugins','uninstall','akrion.ndjson',code=2)
        self.run_cli('plugins','uninstall','akrion.ndjson','--cascade')
        self.assertFalse(self.installed()['test.fixture']['enabled'])
        self.assertTrue(self.installed()['akrion.records']['active'])

    def test_bad_metadata_and_duplicate_rejected(self):
        package=self.package()
        self.run_cli('plugins','install',package)
        self.run_cli('plugins','install',package,code=2)

        self.change_manifest(package,api=42)
        self.run_cli('plugins','install',package,code=2)
        self.change_manifest(package,api=2,id='test.wrong')
        self.run_cli('plugins','install',package,code=2)
        self.change_manifest(package,id='test.fixture',entry='../outside.dll')
        self.run_cli('plugins','install',package,code=2)

    def test_api_one_requires_explicit_rebuild(self):
        package=self.package()
        self.change_manifest(package,api=1)
        result=subprocess.run([str(EXE),'plugins','install',str(package)],env=self.env,
                              capture_output=True,text=True,encoding='utf-8',timeout=30)
        self.assertEqual(result.returncode,2)
        self.assertIn('API 1 is incompatible with host API 2',result.stderr)

    def test_missing_dependency_and_cycle_do_not_block_other_plugins(self):
        package=self.package()
        self.change_manifest(package,requires=['missing.plugin'])
        self.run_cli('plugins','install',package,code=2)
        # Simulate a previously installed package becoming invalid externally.
        state_file=self.root/'home'/'state.json'
        state=json.loads(state_file.read_text())
        state['plugins']['test.fixture']={'path':str(package),'enabled':True}
        state_file.write_text(json.dumps(state))
        self.assertIn('Unavailable dependency',self.installed()['test.fixture']['error'])
        self.assertTrue(self.installed()['akrion.ndjson']['active'])
        self.run_cli('plugins','uninstall','test.fixture')
        self.change_manifest(package,requires=['test.fixture'])
        self.run_cli('plugins','install',package,code=2)
        state=json.loads(state_file.read_text())
        state['plugins']['test.fixture']={'path':str(package),'enabled':True}
        state_file.write_text(json.dumps(state))
        self.assertFalse(self.installed()['test.fixture']['active'])
        self.assertTrue(self.installed()['akrion.records']['active'])

    def test_bounded_input_failure_is_explicit(self):
        self.run_cli('plugins','install',self.package())
        self.assertIn('overload',self.run_cli('fixture-overload',code=3))

    def test_record_validate_export_archive_without_waveform(self):
        self.run_cli('plugins','uninstall','akrion.waveform')
        result=json.loads(self.run_cli('demo','--duration','0.05','--json'))
        run_id=result['data']['run_id']
        summary=result['data']['summary']['transport']
        self.assertGreater(summary['frame_count'],0)
        self.assertEqual(summary['dropped_frame_count'],0)
        self.run_cli('validate',run_id,'--json')
        output=self.root/'frames.csv'
        self.run_cli('export',run_id,'--output',output)
        self.assertGreater(output.stat().st_size,50)
        archive=self.root/'run.akrion'
        self.run_cli('pack',run_id,'--output',archive)
        self.run_cli('unpack',archive,'--output',self.root/'unpacked')
        self.run_cli('validate',self.root/'unpacked')
        self.run_cli('plugins','uninstall','akrion.algorithms')
        self.run_cli('replay',run_id,'--speed','10000','--frames')
        self.run_cli('plugins','uninstall','akrion.records')
        self.assertTrue((self.root/'runs'/run_id/'serial.raw').exists())
        self.run_cli('plugins','restore')
        self.run_cli('validate',run_id)

    def test_corrupt_configuration_is_not_silently_reset(self):
        self.installed()
        state=self.root/'home'/'state.json'
        state.write_text('{invalid')
        self.run_cli('plugins','list',code=3)
        self.assertEqual(state.read_text(),'{invalid')

    def test_gui_default_empty_independent_and_restored(self):
        env=dict(self.env, QT_QPA_PLATFORM='offscreen',QT_QUICK_BACKEND='software')
        screenshots=BUILD/'acceptance'
        screenshots.mkdir(exist_ok=True)
        def smoke(name):
            env['AKRION_SCREENSHOT']=str(screenshots/(name+'.png'))
            result=subprocess.run([str(BUILD / ('akrion-gui' + EXE.suffix)),'--smoke-test'],env=env,
                                  capture_output=True,text=True,encoding='utf-8',timeout=30)
            self.assertEqual(result.returncode,0,result.stdout+result.stderr)
            self.assertTrue((screenshots/(name+'.png')).exists())
        smoke('default')
        appearance=self.root/'home'/'appearance.json'
        saved={'theme':'dark','layout':{'akrion.waveform/plot/channelWidth':243,'selectedMain':'akrion.waveform/plot'}}
        appearance.write_text(json.dumps(saved))
        for name in self.installed():self.run_cli('plugins','uninstall',name)
        smoke('empty')
        self.run_cli('plugins','install',self.sample_build/'package')
        smoke('independent')
        self.run_cli('plugins','restore')
        smoke('restored')
        self.assertEqual(json.loads(appearance.read_text()),saved)

    def test_independent_sdk_empty_host_settings_and_alternate_decoder(self):
        for name in self.installed():self.run_cli('plugins','uninstall',name)
        package=self.sample_build/'package'
        self.run_cli('plugins','install',package)
        self.assertIn('visits=1',self.run_cli('hello'))
        self.run_cli('plugins','uninstall','example.hello')
        self.run_cli('plugins','install',package)
        self.assertIn('visits=2',self.run_cli('hello'))
        self.run_cli('plugins','install',self.package())
        output=self.run_cli('fixture-stream','example.scalar')
        frames=[json.loads(line) for line in output.splitlines() if line.startswith('{')]
        self.assertEqual([f['values']['signal'] for f in frames],[1.5,2.5])
        self.assertNotIn('akrion.ndjson',self.installed())


if __name__ == '__main__':
    unittest.main()
