;--------------------------------
; fmod_sandbox.nsi - NSIS script for FMOD Sandbox
; Copyright (c), Firelight Technologies Pty, Ltd. 2005.
;--------------------------------

!include "MUI.nsh"

;--------------------------------

Name       "FMOD Sandbox v4.xx.xx"
BrandingText "FMOD Sandbox v4.xx.xx"
OutFile    "fmodsandbox4xxxxwin-installer.exe"
InstallDir "$PROGRAMFILES\FMOD SoundSystem\FMOD Sandbox"
; Registry key to check for directory (so if you install again, it will overwrite the old one automatically)
InstallDirRegKey HKLM "Software\FMOD Sandbox" "Install_Dir"
SetCompressor lzma

;--------------------------------

!define MUI_ABORTWARNING

;--------------------------------

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\documentation\LICENSE.TXT"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_WELCOME
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH

;--------------------------------

!insertmacro MUI_LANGUAGE "English"

;--------------------------------

Section "FMOD Sandbox (required)" SecSandbox

  SectionIn RO

;/*$ section fmod files install start $*/
  SetOutPath "$INSTDIR"
  
  ; ## main files ##
  ; .exe
  File "version\fmod_sandbox.exe"
  ; .dll
  File "version\OgreMain.dll"
  File "version\QtCore4.dll"
  File "version\QtGui4.dll"
  File "version\QtXml4.dll"
  File "bin\RenderSystem_Direct3D9.dll"
  File "bin\d3dx9_35.dll"
  ; CRT
  File "version\Microsoft.VC80.CRT\Microsoft.VC80.CRT.manifest"
  File "version\Microsoft.VC80.CRT\msvcm80.dll"
  File "version\Microsoft.VC80.CRT\msvcp80.dll"
  File "version\Microsoft.VC80.CRT\msvcr80.dll"

  ; ## media ##
  SetOutPath "$INSTDIR\media"
  ;SetOutPath "$INSTDIR\media\materials\scripts"
  File "version\media\sandbox.material"
  File "version\media\sandbox.overlay"
  ;SetOutPath "$INSTDIR\media\materials\textures"
  File "version\media\checkerboard.png"
  File "version\media\fmod_background.png"
  File "version\media\overlay_texture.png"
  ;SetOutPath "$INSTDIR\media\models"
  File "version\media\column.mesh"
  File "version\media\speaker.mesh"
  File "version\media\sphere.mesh"
  ;SetOutPath "$INSTDIR\media\sounds"
  ;File "version\media\sounds\Place FEVs and FSBs Here"
  SetOutPath "$INSTDIR\documentation"
  File "..\documentation\LICENSE.TXT"  
  File "..\documentation\FMOD_Sandbox.pdf" 
  
;/*$ section fmod files install end $*/

  ; Write the installation path into the registry
  WriteRegStr HKLM "SOFTWARE\FMOD Sandbox" "Install_Dir" "$INSTDIR"

  ; Write the uninstall keys for Windows
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FMOD Sandbox" "DisplayName" "FMOD Sandbox (remove only)"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FMOD Sandbox" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FMOD Sandbox" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FMOD Sandbox" "NoRepair" 1
  WriteUninstaller "uninstall.exe"

  ;Store installation folder
  WriteRegStr HKCU "Software\FMOD Sandbox" "" $INSTDIR

  DetailPrint "Ok"

SectionEnd

;--------------------------------

Section "Start Menu Shortcuts"

  SetOutPath "$INSTDIR"
  SetShellVarContext all
  CreateDirectory "$SMPROGRAMS\FMOD SoundSystem"
  CreateDirectory "$SMPROGRAMS\FMOD SoundSystem\FMOD Sandbox"
  CreateShortCut  "$SMPROGRAMS\FMOD SoundSystem\FMOD Sandbox\Uninstall.lnk" "$INSTDIR\uninstall.exe" "" "$INSTDIR\uninstall.exe" 0
  CreateShortCut  "$SMPROGRAMS\FMOD SoundSystem\FMOD Sandbox\FMOD Sandbox.lnk" "$INSTDIR\fmod_sandbox.exe" "" "$INSTDIR\fmod_sandbox.exe" 0
  
SectionEnd

;--------------------------------
;Descriptions

  ;Language strings
  LangString DESC_SecSandbox ${LANG_ENGLISH} "The FMOD Sandbox application and example files"

  ;Assign language strings to sections
  !insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SecSandbox} $(DESC_SecSandbox)
  !insertmacro MUI_FUNCTION_DESCRIPTION_END

;--------------------------------

Section "Uninstall"

  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FMOD Sandbox"
  DeleteRegKey HKLM "SOFTWARE\FMOD Sandbox"
 
  

;/*$ fmod files uninstall start $*/
  ;Delete "$INSTDIR\RUN ME! Install.bat"
  
  ; ## main files ##
  ; .exe
  Delete "$INSTDIR\fmod_sandbox.exe"
  ; .dll
  Delete "$INSTDIR\OgreMain.dll"
  Delete "$INSTDIR\QtCore4.dll"
  Delete "$INSTDIR\QtGui4.dll"
  Delete "$INSTDIR\QtXml4.dll"
  Delete "$INSTDIR\RenderSystem_Direct3D9.dll"
  Delete "$INSTDIR\d3dx9_35.dll"
  ; CRT
  Delete "$INSTDIR\Microsoft.VC80.CRT.manifest"
  Delete "$INSTDIR\msvcm80.dll"
  Delete "$INSTDIR\msvcp80.dll"
  Delete "$INSTDIR\msvcr80.dll"
  
  ; ## media ##
  Delete "$INSTDIR\media\sandbox.material"
  Delete "$INSTDIR\media\sandbox.overlay"
  Delete "$INSTDIR\media\checkerboard.png"
  Delete "$INSTDIR\media\fmod_background.png"
  Delete "$INSTDIR\media\overlay_texture.png"
  Delete "$INSTDIR\media\column.mesh"
  Delete "$INSTDIR\media\speaker.mesh"
  Delete "$INSTDIR\media\sphere.mesh"
  RMDir "$INSTDIR\media"
  Delete "$INSTDIR\documentation\FMOD_Sandbox.pdf" 
  Delete "$INSTDIR\documentation\LICENSE.TXT"
  RMDir "$INSTDIR\documentation"
  ;Delete files generate by the program
  Delete "$INSTDIR\sandbox.log"
  ;Delete All
  ;Delete "$INSTDIR\*.*"
  
  RMDir "$INSTDIR"
  
  
;/*$ fmod files uninstall end $*/

  Delete "$INSTDIR\Uninstall.exe"
  
  RMDir "$INSTDIR"

  ; Remove shortcuts, if any
  SetShellVarContext all
  Delete "$SMPROGRAMS\FMOD SoundSystem\FMOD Sandbox\uninstall.lnk"
  Delete "$SMPROGRAMS\FMOD SoundSystem\FMOD Sandbox\FMOD Sandbox.lnk"
  ;Delete "$SMPROGRAMS\FMOD SoundSystem\FMOD Sandbox\*.*"

  ; Remove directories used
  RMDir "$SMPROGRAMS\FMOD SoundSystem\FMOD Sandbox"

  DeleteRegKey /ifempty HKCU "Software\FMOD Sandbox"

SectionEnd
