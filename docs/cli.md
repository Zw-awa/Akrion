# CLI and headless automation

`akrion` runs without a display server. Use `akrion --headless` for process automation on Windows and Linux. Each invocation runs one command and exits. For AppImage add `--cli` before the arguments.

## Discover and run

```sh
akrion --version
akrion --headless commands
akrion --headless doctor
akrion --headless ports
akrion --headless demo --duration 0.5 --seed 42
akrion --headless runs list
```

`commands` reports commands registered in the current profile. The headless protocol covers host commands and the bundled recording, algorithm and serial commands. External plugin commands use their own CLI output. Set `AKRION_HOME` and `AKRION_STORE` to separate writable directories for an isolated job. A real capture needs an explicit duration in seconds, for example `akrion --headless record --port COM3 --baud 115200 --duration 30`.

## One JSON request over stdin

Pass `--headless --stdin` and write one UTF-8 line of up to 1 MiB. The `args` array contains strings, with one item per argument. For example, `{"args":["demo","--duration","0.5"]}`. Values containing spaces stay in one item.

```python
import json
import os
from pathlib import Path
import subprocess
import tempfile

with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    env = dict(os.environ, AKRION_HOME=str(root / 'profile'), AKRION_STORE=str(root / 'runs'))

    def run(*args):
        process = subprocess.run(
            ['akrion', '--headless', '--stdin'], env=env, timeout=30,
            input=json.dumps({'args': args}) + '\n', capture_output=True, encoding='utf-8')
        messages = [json.loads(line) for line in process.stdout.splitlines()]
        if not messages or messages[-1].get('schema') != 'akrion.cli/1':
            raise RuntimeError(process.stderr or 'Missing terminal result')
        result = messages[-1]
        if process.returncode or not result['ok']:
            raise RuntimeError(result.get('message', result['data']))
        return result['data']

    run_id = run('demo', '--duration', '0.5')['run_id']
    run('validate', run_id)
    print(run('replay', run_id, '--speed', '100'))
```

## Output contract

Read stdout as UTF-8 JSON lines. Keep stderr separate. For long replays consume lines incrementally.

- `akrion.cli.event/1` carries `command`, `type` and `data`. Replay emits `started`, then `frame` events when `--frames` is present.
- `akrion.cli/1` ends the command with `command`, `ok` and `data`. Failures include `exit_code` and may include `message`. Capture returns `data.run_id`, replay returns `data.frames`.
- Check both the process exit status and the terminal result. Zero indicates success. Invalid arguments use 2, runtime failures use 3, and interrupted recordings use 130. Other nonzero codes describe command-specific failures.

## Plugin lifecycle

```sh
akrion --headless plugins list
akrion --headless plugins info akrion.records
akrion --headless plugins install ./hello-v1
akrion --headless plugins update example.hello ./hello-v2
akrion --headless --safe plugins rollback example.hello
```

Install trusted local packages containing `plugin.json`. `info` exposes source, version, enabled and active state, dependencies, enabled dependents and rollback availability. Updates preserve enablement and keep one previous package for rollback. A running GUI picks up changes on restart. Bundled plugins follow application updates. `plugins disable ID` and `plugins uninstall ID` report dependent plugins. Add `--cascade` to disable those dependents as well.

## Application updates

```sh
akrion update check --channel stable
akrion update check --channel preview
akrion update download --channel preview --format zip --directory ./downloads
```

The default CLI channel is `stable`. `preview` also includes alpha, beta and RC versions. `data.status` is `empty`, `current`, `available`, `downloaded` or `error`. Choose a key from `data.assets` for `--format`. Windows uses `exe`, `msi` and `zip`. Linux uses `AppImage`, `deb`, `rpm` and `tar.gz`. The downloader checks the GitHub asset SHA-256 digest before saving the file. Run the verified installer or use the platform package manager to complete the upgrade.
