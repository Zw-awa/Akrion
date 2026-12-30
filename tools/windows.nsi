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
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Akrion requires 64-bit Windows." /SD IDOK
    Abort
  ${EndIf}
FunctionEnd

Section "Akrion"
  SetOutPath "$INSTDIR"
  File /r "${PAYLOAD}\*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  ${If} $INSTDIR == "${APPDIR}"
    CreateShortcut "$SMPROGRAMS\Akrion.lnk" "$INSTDIR\akrion-gui.exe"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "Akrion"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${LABEL}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\akrion-gui.exe"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
  ${EndIf}
SectionEnd

Section "Uninstall"
  ${If} $INSTDIR == "${APPDIR}"
    Delete "$SMPROGRAMS\Akrion.lnk"
    DeleteRegKey HKCU "${UNINSTALL_KEY}"
  ${EndIf}
  !include "${REMOVE_FILES}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
