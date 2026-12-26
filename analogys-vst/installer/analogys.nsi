Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!ifndef BUNDLE
  !error "Passer -DBUNDLE=chemin/vers/Analogys.vst3"
!endif
Name "Analogys 1.0.0"
!ifndef OUT
  !define OUT "Analogys-1.0.0-Setup.exe"
!endif
OutFile "${OUT}"
; Dossier VST3 commun : le seul que tous les DAW analysent, d'ou les droits admin.
RequestExecutionLevel admin
SetCompressor /SOLID lzma
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Analogys"
!define MUI_FINISHPAGE_TEXT "Analogys est installé. Dans ton DAW, relance l'analyse des plugins VST3, puis cherche Analogys (Echo Matras)."
!insertmacro MUI_PAGE_LICENSE "licences.txt"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "French"
VIProductVersion "1.0.0.0"
VIAddVersionKey /LANG=1036 "ProductName" "Analogys"
VIAddVersionKey /LANG=1036 "CompanyName" "Echo Matras"
VIAddVersionKey /LANG=1036 "FileDescription" "Installeur Analogys VST3"
VIAddVersionKey /LANG=1036 "FileVersion" "1.0.0"
VIAddVersionKey /LANG=1036 "LegalCopyright" "Echo Matras, algorithmes Airwindows (MIT)"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Analogys demande Windows 64 bits."
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd
Section
  ClearErrors
  SetOutPath "$COMMONFILES64\VST3\Analogys.vst3\Contents\x86_64-win"
  File "${BUNDLE}/Contents/x86_64-win/Analogys.vst3"
  ${If} ${Errors}
    MessageBox MB_ICONSTOP "Copie impossible : ferme ton DAW puis relance l'installeur."
    Abort
  ${EndIf}
  SetOutPath "$PROGRAMFILES64\Echo Matras\Analogys"
  File "licences.txt"
  WriteUninstaller "$OUTDIR\Desinstaller.exe"
  WriteRegStr HKLM "${UNKEY}" "DisplayName" "Analogys (VST3)"
  WriteRegStr HKLM "${UNKEY}" "DisplayVersion" "1.0.0"
  WriteRegStr HKLM "${UNKEY}" "Publisher" "Echo Matras"
  WriteRegStr HKLM "${UNKEY}" "UninstallString" '"$OUTDIR\Desinstaller.exe"'
  WriteRegStr HKLM "${UNKEY}" "QuietUninstallString" '"$OUTDIR\Desinstaller.exe" /S'
  WriteRegDWORD HKLM "${UNKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNKEY}" "NoRepair" 1
SectionEnd
Section "Uninstall"
  Delete "$COMMONFILES64\VST3\Analogys.vst3\Contents\x86_64-win\Analogys.vst3"
  RMDir "$COMMONFILES64\VST3\Analogys.vst3\Contents\x86_64-win"
  RMDir "$COMMONFILES64\VST3\Analogys.vst3\Contents"
  RMDir "$COMMONFILES64\VST3\Analogys.vst3"
  Delete "$PROGRAMFILES64\Echo Matras\Analogys\licences.txt"
  Delete "$PROGRAMFILES64\Echo Matras\Analogys\Desinstaller.exe"
  RMDir "$PROGRAMFILES64\Echo Matras\Analogys"
  RMDir "$PROGRAMFILES64\Echo Matras"
  DeleteRegKey HKLM "${UNKEY}"
SectionEnd
