Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
Name "Timbrys"
OutFile "Timbrys-Installeur-Windows.exe"
RequestExecutionLevel admin
InstallDir "$PROGRAMFILES64\Echo Matras\Timbrys"
SetCompressor /SOLID lzma
!define UN "Software\Microsoft\Windows\CurrentVersion\Uninstall\Timbrys"
!define MUI_ICON "timbrys.ico"
!define MUI_UNICON "timbrys.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\Timbrys.exe"
!define MUI_FINISHPAGE_RUN_NOTCHECKED
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "French"
VIProductVersion "1.1.0.0"
VIAddVersionKey "ProductName" "Timbrys"
VIAddVersionKey "CompanyName" "Echo Matras"
VIAddVersionKey "FileDescription" "Installeur Timbrys"
VIAddVersionKey "FileVersion" "1.1.0"
VIAddVersionKey "LegalCopyright" "Echo Matras"
Function .onInit
  SetRegView 64
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd
Section "Plugin VST3" s1
  SetOutPath "$COMMONFILES64\VST3"
  RMDir /r "$COMMONFILES64\VST3\Timbrys.vst3"
  File /r "dist\Timbrys.vst3"
SectionEnd
Section "Application autonome" s2
  SetShellVarContext all
  SetOutPath "$INSTDIR"
  File "dist\Timbrys.exe"
  CreateShortCut "$SMPROGRAMS\Timbrys.lnk" "$INSTDIR\Timbrys.exe"
  CreateShortCut "$DESKTOP\Timbrys.lnk" "$INSTDIR\Timbrys.exe"
SectionEnd
Section -fin
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Desinstaller.exe"
  WriteRegStr HKLM "${UN}" "DisplayName" "Timbrys"
  WriteRegStr HKLM "${UN}" "DisplayVersion" "1.1.0"
  WriteRegStr HKLM "${UN}" "Publisher" "Echo Matras"
  WriteRegStr HKLM "${UN}" "UninstallString" '"$INSTDIR\Desinstaller.exe"'
SectionEnd
Section "Uninstall"
  SetShellVarContext all
  RMDir /r "$COMMONFILES64\VST3\Timbrys.vst3"
  Delete "$SMPROGRAMS\Timbrys.lnk"
  Delete "$DESKTOP\Timbrys.lnk"
  Delete "$INSTDIR\Timbrys.exe"
  Delete "$INSTDIR\Desinstaller.exe"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\Echo Matras"
  DeleteRegKey HKLM "${UN}"
SectionEnd
