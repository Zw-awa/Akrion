# Translating Akrion

The workbench uses English source strings and Qt Linguist catalogs. Simplified Chinese translations live in [qml_zh_CN.ts](qml_zh_CN.ts). The system setting selects Simplified Chinese for Chinese display languages and English otherwise.

## Update the catalog

Configure a Windows build with Qt Linguist Tools and Ninja. Run these commands from the repository root.

```powershell
.\tools\qt.ps1 configure -Ninja -AgentSafe
cmake --build build/qt-ninja --target update-translations
```

Open `i18n/qml_zh_CN.ts` in Qt Linguist, translate the new entries and mark them finished. Preserve numbered arguments such as `%1` and `%2`. Commit the source changes and the updated `.ts` file together. The build compiles and embeds the `.qm` catalog.

```powershell
python -m unittest discover -s tests -p 'test_*.py'
.\tools\qt.ps1 build -Ninja -AgentSafe
.\tools\qt.ps1 test -Ninja -AgentSafe
```

## UI strings

- Wrap complete sentences in `qsTr()` and use `.arg()` for variable values. Give each plugin panel a distinct `pragma Translator` context.
- Mark panel and status strings passed through C++ with `QT_TRANSLATE_NOOP` and translate them at display time using `qsTranslate` with the same context.
- Keep identifiers, protocol values and data keys stable. For a translated dropdown, put stored values in `model` and display strings in `labels`.
- The Windows installer uses the English and Simplified Chinese language files in NSIS Modern UI. Declare custom installer messages as `LangString` entries in [windows.nsi](../tools/windows.nsi).
