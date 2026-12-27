; makensis /DAPP_VERSION=1.0.0 /DAPP_EXE=...\DynamicNotch.exe /DVST3_DIR=...\DynamicNotch.vst3 /DOUT=...\Setup.exe DynamicNotch.nsi
Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

Name "DynamicNotch ${APP_VERSION}"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES64\DynamicNotch"
RequestExecutionLevel admin          ; le dossier VST3 commun l'exige
SetCompressor /SOLID lzma
!define UNINST "Software\Microsoft\Windows\CurrentVersion\Uninstall\DynamicNotch"

!define MUI_ICON "${NSISDIR}/Contrib/Graphics/Icons/modern-install.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\DynamicNotch.exe"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "French"

VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey /LANG=1036 "ProductName" "DynamicNotch"
VIAddVersionKey /LANG=1036 "FileDescription" "Installation de DynamicNotch"
VIAddVersionKey /LANG=1036 "FileVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=1036 "LegalCopyright" "DynamicNotch"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "DynamicNotch nécessite Windows 64 bits." /SD IDOK
    Abort
  ${EndIf}
  SetRegView 64
  SetShellVarContext all
FunctionEnd

Function un.onInit
  SetRegView 64
  SetShellVarContext all
FunctionEnd

Section "Application DynamicNotch" SecApp
  SectionIn RO
  SetOutPath "$INSTDIR"
  File "/oname=DynamicNotch.exe" "${APP_EXE}"
  File "/oname=LICENCES.txt" "../LICENCES.txt"
  WriteUninstaller "$INSTDIR\Desinstaller.exe"
  CreateShortcut "$SMPROGRAMS\DynamicNotch.lnk" "$INSTDIR\DynamicNotch.exe"
  WriteRegStr HKLM "${UNINST}" "DisplayName" "DynamicNotch"
  WriteRegStr HKLM "${UNINST}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKLM "${UNINST}" "Publisher" "DynamicNotch"
  WriteRegStr HKLM "${UNINST}" "DisplayIcon" "$INSTDIR\DynamicNotch.exe"
  WriteRegStr HKLM "${UNINST}" "UninstallString" '"$INSTDIR\Desinstaller.exe"'
  WriteRegDWORD HKLM "${UNINST}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINST}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINST}" "EstimatedSize" $0
SectionEnd

Section "Plugin VST3" SecVst
  SetOutPath "$COMMONFILES64\VST3\DynamicNotch.vst3"
  File /r "${VST3_DIR}/*.*"
SectionEnd

Section "Raccourci sur le bureau" SecDesk
  SetOutPath "$INSTDIR"
  CreateShortcut "$DESKTOP\DynamicNotch.lnk" "$INSTDIR\DynamicNotch.exe"
SectionEnd

Section "Uninstall"
  Delete "$INSTDIR\DynamicNotch.exe"
  Delete "$INSTDIR\LICENCES.txt"
  Delete "$INSTDIR\Desinstaller.exe"
  RMDir "$INSTDIR"
  RMDir /r "$COMMONFILES64\VST3\DynamicNotch.vst3"
  Delete "$SMPROGRAMS\DynamicNotch.lnk"
  Delete "$DESKTOP\DynamicNotch.lnk"
  DeleteRegKey HKLM "${UNINST}"
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} "L'application autonome : ouvrir, écouter et exporter des fichiers audio."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecVst} "Le plugin pour FL Studio, REAPER, Cubase, Ableton (C:\Program Files\Common Files\VST3)."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "Un raccourci vers l'application."
!insertmacro MUI_FUNCTION_DESCRIPTION_END
