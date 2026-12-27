!macro customInstallMode
  StrCpy $isForceCurrentInstall "1"
!macroend
; Ferme Percys proprement s'il est ouvert (les données sont déjà enregistrées)
!macro customCheckAppRunning
  nsExec::Exec 'taskkill /IM "Percys.exe"'
  Pop $R0
  Sleep 800
!macroend
