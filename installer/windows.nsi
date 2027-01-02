; makensis -DVERSION=1.0.0 -DVST3=path\to\Bedre.vst3 -DAPP=path\to\Bedre.exe -DOUT=path\to\setup.exe windows.nsi
Unicode true
ManifestDPIAware true
!include MUI2.nsh
!include x64.nsh
!include FileFunc.nsh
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

; ---------- older copies ----------
; $0 = a .vst3 file; $1 becomes 1 if it is Bedre. The name in its version details is quick to read; the plugin ID inside the file decides.
Function IsBedre
  Push $2
  Push $3
  Push $4
  Push $5
  StrCpy $1 0
  System::Call 'version::GetFileVersionInfoSizeW(w r0, p 0) i .r2'
  ${If} $2 <> 0
    System::Alloc $2
    Pop $3
    StrCpy $5 ""
    System::Call 'version::GetFileVersionInfoW(w r0, i 0, i r2, p r3) i .r4'
    ${If} $4 <> 0
      System::Call 'version::VerQueryValueW(p r3, w "\StringFileInfo\040904E4\ProductName", *p .r4, p 0) i .r5'
      ${If} $5 <> 0
        System::Call 'kernel32::lstrcpynW(w .r5, p r4, i 64) p'
      ${EndIf}
    ${EndIf}
    System::Free $3
    ${If} $5 == "Bedre"
      ; findstr can't open a path with letters such as ā, so it reads a copy with a plain name
      InitPluginsDir
      SetOutPath "$PLUGINSDIR"
      System::Call 'kernel32::CopyFileW(w r0, w "$PLUGINSDIR\look", i 0) i .r4'
      ${If} $4 <> 0
        nsExec::Exec '"$SYSDIR\findstr.exe" /m /c:"BdreBed1" look'
        Pop $4
        ${If} $4 == 0
          StrCpy $1 1
        ${EndIf}
        Delete "$PLUGINSDIR\look"
      ${EndIf}
    ${EndIf}
  ${EndIf}
  Pop $5
  Pop $4
  Pop $3
  Pop $2
FunctionEnd
; Takes a folder from the stack and removes every Bedre in it and in the folders below.
Function RemoveOld
  Exch $0
  Push $1
  Push $2
  Push $3
  Push $4
  Push $5
  Push $6
  StrCpy $2 $0
  FindFirst $3 $4 "$2\*"
  ${DoWhile} $4 != ""
    StrCpy $6 "$2\$4" ; what would go
    StrCpy $0 ""       ; the plugin file in it
    ${If} $4 == "."
    ${OrIf} $4 == ".."
      Nop
    ${ElseIf} ${FileExists} "$6\*.*"
      StrCpy $5 $4 "" -5
      ${If} $5 == ".vst3" ; a plugin that is a folder
        FindFirst $1 $5 "$6\Contents\x86_64-win\*.vst3"
        FindClose $1
        ${If} $5 != ""
          StrCpy $0 "$6\Contents\x86_64-win\$5"
        ${EndIf}
      ${Else}
        ${GetFileAttributes} "$6" "REPARSE_POINT" $5 ; links can go round in circles
        ${If} $5 <> 1
          Push "$6"
          Call RemoveOld
        ${EndIf}
      ${EndIf}
    ${Else}
      StrCpy $5 $4 "" -5
      ${If} $5 == ".vst3"
        StrCpy $0 $6
      ${EndIf}
    ${EndIf}
    ${If} $0 != ""
      Call IsBedre
      ${If} $1 = 1
        remove:
        ClearErrors
        Delete "$0" ; the plugin itself first: if a DAW has it open, nothing is taken away
        ${If} ${Errors}
          MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "An older Bedre is in use:$\r$\n$6$\r$\n$\r$\nClose your DAW, then press Retry." /SD IDCANCEL IDRETRY remove
          SetErrorLevel 2
          Abort "An older Bedre is in use. Close your DAW and run this again."
        ${EndIf}
        ${If} $0 != $6
          RMDir /r "$6"
        ${EndIf}
        DetailPrint "Removed an older copy: $6"
      ${EndIf}
    ${EndIf}
    FindNext $3 $4
  ${Loop}
  FindClose $3
  Pop $6
  Pop $5
  Pop $4
  Pop $3
  Pop $2
  Pop $1
  Pop $0
FunctionEnd
; The VST3 folder each person has of their own.
Function RemoveOldOfEveryone
  Push $0
  Push $1
  Push $2
  ${GetParent} "$PROFILE" $0
  FindFirst $1 $2 "$0\*"
  ${DoWhile} $2 != ""
    ${If} $2 != "."
    ${AndIf} $2 != ".."
    ${AndIf} ${FileExists} "$0\$2\AppData\Local\Programs\Common\VST3\*.*"
      Push "$0\$2\AppData\Local\Programs\Common\VST3"
      Call RemoveOld
    ${EndIf}
    FindNext $1 $2
  ${Loop}
  FindClose $1
  Pop $2
  Pop $1
  Pop $0
FunctionEnd

Section "VST3 plugin" S1
  SectionIn RO
  Push "$COMMONFILES64\VST3"
  Call RemoveOld
  Call RemoveOldOfEveryone
  Delete "$INSTDIR\Bedre.exe" ; the app comes back below, unless it is unticked
  Delete "$SMPROGRAMS\Bedre.lnk"
  SetOutPath "$COMMONFILES64\VST3\Bedre.vst3"
  File /r "${VST3}\*.*"
  SetOutPath "$INSTDIR"
  File "CREDITS.txt"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${KEY}" "DisplayName" "Bedre"
  WriteRegStr HKLM "${KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${KEY}" "Publisher" "internetadraugi"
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
