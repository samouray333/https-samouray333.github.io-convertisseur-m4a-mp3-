!macro customInstallMode
  StrCpy $isForceCurrentInstall "1"
!macroend
; Ferme Detectys proprement s'il est ouvert (les données sont déjà enregistrées)
!macro customCheckAppRunning
  nsExec::Exec 'taskkill /IM "Detectys.exe"'
  Pop $R0
  Sleep 800
!macroend
