Unicode true
RequestExecutionLevel user
!include MUI2.nsh
!include x64.nsh
!define APPDIR "$LOCALAPPDATA\Programs\Akrion"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Akrion"

Name "Akrion ${LABEL}"
OutFile "${OUTPUT}"
InstallDir "${APPDIR}"
SetCompressor /SOLID lzma
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Akrion"
VIAddVersionKey "ProductVersion" "${LABEL}"
VIAddVersionKey "FileVersion" "${VERSION}.0"
VIAddVersionKey "FileDescription" "Akrion Windows x64 Setup"
VIAddVersionKey "LegalCopyright" "Akrion contributors"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!define MUI_LANGDLL_ALLLANGUAGES
!define MUI_LANGDLL_WINDOWTITLE "Akrion"
!define MUI_LANGDLL_INFO "Choose setup language / 选择安装语言"
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"

LangString RequiresX64 ${LANG_ENGLISH} "Akrion requires 64-bit Windows."
LangString RequiresX64 ${LANG_SIMPCHINESE} "Akrion 需要 64 位 Windows。"

Function .onInit
  !insertmacro MUI_LANGDLL_DISPLAY
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(RequiresX64)" /SD IDOK
    Abort
  ${EndIf}
FunctionEnd

Section "Akrion"
  SetOutPath "$INSTDIR"
  File /r "${PAYLOAD}\*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  ${If} $INSTDIR == "${APPDIR}"
    CreateShortcut "$SMPROGRAMS\Akrion.lnk" "$INSTDIR\akrion-gui.exe"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallerLanguage" "$LANGUAGE"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "Akrion"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${LABEL}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\akrion-gui.exe"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
  ${EndIf}
SectionEnd

Function un.onInit
  ${If} $INSTDIR == "${APPDIR}"
    ReadRegStr $0 HKCU "${UNINSTALL_KEY}" "InstallerLanguage"
    ${If} $0 != ""
      StrCpy $LANGUAGE $0
    ${EndIf}
  ${EndIf}
FunctionEnd

Section "Uninstall"
  ${If} $INSTDIR == "${APPDIR}"
    Delete "$SMPROGRAMS\Akrion.lnk"
    DeleteRegKey HKCU "${UNINSTALL_KEY}"
  ${EndIf}
  !include "${REMOVE_FILES}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
