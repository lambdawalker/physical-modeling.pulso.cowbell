Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "WordFunc.nsh"
Var OldVersion
Var OldSuffix
Var RemovePrevious
Var CLAPDir
Var VSTDir
Var OldVSTDir
Name "Foundry"
OutFile "..\dist\Foundry-${VERSION}-Windows-x64-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Foundry"
RequestExecutionLevel user
SetCompressor /SOLID lzma
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Foundry"
VIAddVersionKey "FileDescription" "Foundry cowbell instrument setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Foundry contributors"
!define UninstallKey "Software\Microsoft\Windows\CurrentVersion\Uninstall\FoundryCowbell"
!insertmacro MUI_PAGE_WELCOME
!define MUI_PAGE_HEADER_TEXT "Choose the VST3 folder"
!define MUI_PAGE_HEADER_SUBTEXT "Install Foundry and Foundry Multi for your DAW."
!define MUI_DIRECTORYPAGE_VARIABLE $VSTDir
!define MUI_DIRECTORYPAGE_TEXT_TOP "Choose a writable folder your DAW scans for VST3 plug-ins. The default folder is for your Windows account. CLAP plug-ins go in $LOCALAPPDATA\Programs\Common\CLAP. The standalone app will be installed separately."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "VST3 plug-in folder"
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckVSTDir
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\Foundry.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Function .onInit
  StrCpy $CLAPDir "$LOCALAPPDATA\Programs\Common\CLAP"
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Foundry requires 64-bit Windows."
    Abort
  ${EndIf}
  ReadRegStr $OldVSTDir HKCU "${UninstallKey}" "VST3Dir"
  StrCpy $RemovePrevious "0"
  ReadRegStr $OldVersion HKCU "${UninstallKey}" "DisplayVersion"
  ReadRegStr $0 HKCU "${UninstallKey}" "VersionedVST3"
  StrCpy $OldSuffix ""
  ${If} $0 == "1"
    StrCpy $OldSuffix "-$OldVersion"
  ${EndIf}
  StrCpy $VSTDir "$OldVSTDir"
  ${If} $VSTDir == ""
    StrCpy $VSTDir "$LOCALAPPDATA\Programs\Common\VST3"
  ${EndIf}
  ${GetParameters} $0
  ${GetOptions} $0 "/VST3DIR=" $1
  ${IfNot} ${Errors}
    StrCpy $VSTDir "$1"
  ${EndIf}
  ClearErrors
  ${GetOptions} $0 "/REMOVEPREVIOUS" $1
  ${IfNot} ${Errors}
    StrCpy $RemovePrevious "1"
  ${EndIf}
  ClearErrors
FunctionEnd

Function CheckVSTDir
  ClearErrors
  CreateDirectory "$VSTDir"
  GetTempFileName $0 "$VSTDir"
  ${If} ${Errors}
    MessageBox MB_ICONSTOP "Choose a VST3 folder you have permission to write to." /SD IDOK
    SetErrorLevel 1
    Abort
  ${EndIf}
  Delete "$0"
  GetFullPathName $VSTDir "$VSTDir"
  SetErrorLevel 0
FunctionEnd

!macro RemovePlugin DIR NAME
  Delete "${DIR}\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
  RMDir "${DIR}\${NAME}.vst3\Contents\x86_64-win"
  RMDir "${DIR}\${NAME}.vst3\Contents"
  RMDir "${DIR}\${NAME}.vst3"
!macroend

Section "Install"
  SetOutPath "$CLAPDir"
  File "..\bin\windows\Foundry-${VERSION}.clap"
  File "..\bin\windows\FoundryMulti-${VERSION}.clap"
  WriteRegStr HKCU "${UninstallKey}" "CLAPDir" "$CLAPDir"
  Call CheckVSTDir
  ${If} $OldVersion != ""
  ${AndIf} $OldVSTDir != ""
    ${VersionCompare} "$OldVersion" "${VERSION}" $2
    ${If} $2 == 2
      IfSilent +3
      MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "Remove the previous Foundry $OldVersion VST3 pair after updating? Existing projects may need it. Choose No to keep both versions." IDNO +2
      StrCpy $RemovePrevious "1"
    ${Else}
      StrCpy $RemovePrevious "0"
    ${EndIf}
  ${Else}
    StrCpy $RemovePrevious "0"
  ${EndIf}
  ClearErrors
  SetOutPath "$VSTDir\Foundry-${VERSION}.vst3\Contents\x86_64-win"
  File "..\bin\windows\Foundry-${VERSION}.vst3\Contents\x86_64-win\Foundry-${VERSION}.vst3"
  SetOutPath "$VSTDir\FoundryMulti-${VERSION}.vst3\Contents\x86_64-win"
  File "..\bin\windows\FoundryMulti-${VERSION}.vst3\Contents\x86_64-win\FoundryMulti-${VERSION}.vst3"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File "..\Source\standalone\out\Foundry.exe"
  File "${SDL_DLL}"
  File "..\Source\standalone\out\Foundry.app\Contents\Resources\Notices.txt"
  File "..\Source\standalone\PLAY.txt"
  File "..\Source\fit1.txt"
  File "..\Source\calibrate.py"
  ${If} ${Errors}
    SetErrorLevel 1
    Abort
  ${EndIf}
  WriteRegStr HKCU "${UninstallKey}" "VST3Dir" "$VSTDir"
  WriteRegStr HKCU "${UninstallKey}" "VersionedVST3" "1"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Foundry.lnk" "$INSTDIR\Foundry.exe"
  WriteRegStr HKCU "${UninstallKey}" "DisplayName" "Foundry Cowbell"
  WriteRegStr HKCU "${UninstallKey}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UninstallKey}" "DisplayIcon" "$INSTDIR\Foundry.exe"
  WriteRegStr HKCU "${UninstallKey}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegDWORD HKCU "${UninstallKey}" "NoModify" 1
  WriteRegDWORD HKCU "${UninstallKey}" "NoRepair" 1
  ${If} $OldVersion == "${VERSION}"
  ${AndIf} $OldVSTDir != "$VSTDir"
  ${AndIf} $OldVSTDir != ""
    StrCpy $RemovePrevious "1"
  ${EndIf}
  ${If} $RemovePrevious == "1"
    !insertmacro RemovePlugin "$OldVSTDir" "Foundry$OldSuffix"
    !insertmacro RemovePlugin "$OldVSTDir" "FoundryMulti$OldSuffix"
  ${EndIf}
SectionEnd
Section "Uninstall"
  ReadRegStr $CLAPDir HKCU "${UninstallKey}" "CLAPDir"
  ${If} $CLAPDir != ""
    Delete "$CLAPDir\Foundry-${VERSION}.clap"
    Delete "$CLAPDir\FoundryMulti-${VERSION}.clap"
  ${EndIf}
  ReadRegStr $VSTDir HKCU "${UninstallKey}" "VST3Dir"
  ${If} $VSTDir != ""
    !insertmacro RemovePlugin "$VSTDir" "Foundry-${VERSION}"
    !insertmacro RemovePlugin "$VSTDir" "FoundryMulti-${VERSION}"
  ${EndIf}
  SetShellVarContext current
  Delete "$SMPROGRAMS\Foundry.lnk"
  Delete "$INSTDIR\Foundry.exe"
  Delete "$INSTDIR\SDL2.dll"
  Delete "$INSTDIR\PLAY.txt"
  Delete "$INSTDIR\fit1.txt"
  Delete "$INSTDIR\calibrate.py"
  Delete "$INSTDIR\Notices.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${UninstallKey}"
SectionEnd
