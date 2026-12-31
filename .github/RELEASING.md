# Desktop releases

The [Desktop workflow](workflows/windows.yml) runs on pull requests, pushes to `main` and `ci/**`, manual runs and `v*` tags. Download the `windows-x64` and `linux-x64` artifacts from a successful run to try the build. Run the setup executable or extract the inner ZIP and run `akrion-gui.exe` from its folder. Development downloads carry the `dev-` prefix.

## Rehearse locally

Use PowerShell, Python 3.12, CMake, Ninja WiX 5.0.2 (`dotnet tool install wix --version 5.0.2 --tool-path build/wix`) and NSIS 3.13 (`makensis.exe`) on PATH, Qt 6.9.3 with SerialPort and MinGW 13.1 x64. Set `QT_ROOT` if discovery selects a different kit. Run each command from the repository root and stop on failure.

```powershell
python -m unittest discover -s tests -p 'test_*.py'
./tools/qt.ps1 deploy -Ninja -AgentSafe -QtVersion 6.9.3
./tools/qt.ps1 test -Ninja -AgentSafe -QtVersion 6.9.3
python tools/package_windows.py --wix build/wix/wix.exe
```

`build/qt-ninja/release/` contains the EXE, MSI, portable ZIP, checksums and notes. The packager tests the extracted ZIP and a private installation with both themes, the CLI and all five plugins. It then uninstalls and verifies that user files survive. See `build/qt-ninja/smoke/` for the screenshots and diagnostic JSON.

The local MSI check extracts an administrative image. The Windows runner passes `--install-msi` to test installation into Program Files, launch the installed binaries and uninstall them.

On Ubuntu 24.04, use the Linux job in the workflow to install the pinned Qt kit and AppImage runtime. Set `QT_ROOT` to the absolute `gcc_64` kit directory. Run the build and packaging steps from the repository root.

```sh
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_ROOT"
cmake --build build/linux --parallel 4
ctest --test-dir build/linux --output-on-failure
python3 tools/package_linux.py --runtime build/runtime-x86_64
```

The packager extracts and tests all four Linux formats and exercises the AppImage launcher in extract-and-run mode. Outputs go to `build/linux/release/`.

## Prepare a candidate

1. Set the numeric version in `project(Akrion VERSION …)` in `CMakeLists.txt`. Set `AKRION_PRERELEASE` to `rc.1`, `rc.2`, etc. for candidates and an empty string for stable builds. The GUI, CLI and downloads include the suffix. Plugin manifests keep the numeric version. MSI uses a numeric ordering for development, alpha, beta, RC and stable builds. Use patch numbers 0–64 and prerelease counters 1–299.
2. Keep `## [Unreleased]` at the top of [CHANGELOG.md](../CHANGELOG.md). Move the candidate changes below it into a separate heading such as `## [0.3.0-rc.1] - YYYY-MM-DD` with the actual release date. Include upgrade steps, affected plugin APIs and known limitations. Each version needs its own entry.
3. Rehearse `python tools/package_windows.py --wix build/wix/wix.exe --tag v0.3.0-rc.1` with the intended tag. Use `vX.Y.Z` for stable versions or append `-alpha.N`, `-beta.N` or `-rc.N` with N starting at 1. Review the generated notes and Windows and Linux artifacts for the intended commit.
4. Push the reviewed tag. Only a tag push can create a draft. The release job verifies all seven checksums and the commit, attests the downloads, then attaches them and their checksums to the draft. Prerelease tags select the prerelease flag. A manual run creates a test artifact only.
5. Review the draft and its assets before publishing. Check the actual shipped Qt and compiler runtime notices and source availability. Document physical device coverage separately from demo tests. For a stability claim, record the board, baud rate, duration, sequence gaps and replay result after disconnection.

If the draft step fails, inspect the tag and existing draft before retrying. If an upload stopped midway, compare existing assets against the original run and upload only verified missing files from that run. Use a new version for changes to published files.

## Verify a published download

Use the installer or ZIP filename for the selected version. Compare the digest with the first field of its `.sha256` file and check the GitHub build attestation.

```powershell
Get-FileHash ./Akrion-v0.3.0-rc.1-windows-x64.zip -Algorithm SHA256
gh attestation verify ./Akrion-v0.3.0-rc.1-windows-x64.zip --repo Zw-awa/Akrion
```
