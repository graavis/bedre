; makensis -DVERSION=1.0.0 -DVST3=path\to\Bedre.vst3 -DAPP=path\to\Bedre.exe -DOUT=path\to\setup.exe windows.nsi
Unicode true
ManifestDPIAware true
!include MUI2.nsh
!include x64.nsh
Name "Bedre ${VERSION}"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES64\Bedre"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "Bedre ${VERSION}"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Bedre"
!define MUI_WELCOMEPAGE_TEXT "This installs Bedre, a drum plugin for Cubase, Ableton Live, Reason and other DAWs that load VST3.$\r$\n$\r$\nIf your DAW is open, close it first."
!define MUI_FINISHPAGE_TEXT "Open your DAW and look for Bedre under instruments. If it isn't there, let the DAW rescan its VST3 plugins."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "CREDITS.txt"
!define MUI_PAGE_HEADER_TEXT "What to install"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
LicenseForceSelection off
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Bedre needs 64-bit Windows."
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd
Section "VST3 plugin" S1
  SectionIn RO
  RMDir /r "$COMMONFILES64\VST3\Bedre.vst3"
  SetOutPath "$COMMONFILES64\VST3\Bedre.vst3"
  File /r "${VST3}\*.*"
  SetOutPath "$INSTDIR"
  File "CREDITS.txt"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${KEY}" "DisplayName" "Bedre"
  WriteRegStr HKLM "${KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${KEY}" "Publisher" "Bedre"
  WriteRegStr HKLM "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKLM "${KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${KEY}" "NoRepair" 1
SectionEnd
Section "Bedre app, plays without a DAW" S2
  SetOutPath "$INSTDIR"
  File "${APP}"
  CreateShortcut "$SMPROGRAMS\Bedre.lnk" "$INSTDIR\Bedre.exe"
SectionEnd
Section "Uninstall"
  RMDir /r "$COMMONFILES64\VST3\Bedre.vst3"
  Delete "$INSTDIR\Bedre.exe"
  Delete "$INSTDIR\CREDITS.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\Bedre.lnk"
  DeleteRegKey HKLM "${KEY}"
SectionEnd
