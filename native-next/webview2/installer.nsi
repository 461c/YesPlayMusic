Unicode true
RequestExecutionLevel user
Name "YesPlayMusic"
OutFile "YesPlayMusic-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\Programs\YesPlayMusicNext"
SetCompressor /SOLID lzma
SetCompressorDictSize 32
BrandingText "YesPlayMusic"

!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\YesPlayMusicNext"
InstallDirRegKey HKCU "${ARP}" "InstallLocation"
Page directory
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

Section "Install"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File /r "stage\*.*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateDirectory "$SMPROGRAMS\YesPlayMusic"
  CreateShortcut "$SMPROGRAMS\YesPlayMusic\YesPlayMusic.lnk" "$INSTDIR\YesPlayMusic.exe"
  CreateShortcut "$SMPROGRAMS\YesPlayMusic\卸载 YesPlayMusic.lnk" "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "${ARP}" "DisplayName" "YesPlayMusic Next"
  WriteRegStr HKCU "${ARP}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  IfSilent done
  ExecWait '"$INSTDIR\MicrosoftEdgeWebview2Setup.exe" /silent /install'
  Exec '"$INSTDIR\YesPlayMusic.exe"'
SectionEnd

Section "Uninstall"
  SetShellVarContext current
  Delete "$SMPROGRAMS\YesPlayMusic\YesPlayMusic.lnk"
  Delete "$SMPROGRAMS\YesPlayMusic\卸载 YesPlayMusic.lnk"
  RMDir "$SMPROGRAMS\YesPlayMusic"
  DeleteRegKey HKCU "${ARP}"
  !include "remove-files.nsh"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
done:
SectionEnd
