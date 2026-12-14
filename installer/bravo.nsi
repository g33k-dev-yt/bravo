; Bravo Virtual Console - Windows installer (beta 1.0.0)
; Build: makensis bravo.nsi  (NSIS available at "C:\Program Files (x86)\NSIS\makensis.exe")

Unicode True
SetCompressor /SOLID lzma

!include "MUI2.nsh"

Name "Bravo Virtual Console"
OutFile "Bravo_Setup_beta_1.0.0.exe"
InstallDir "$PROGRAMFILES64\Bravo"
RequestExecutionLevel admin

VIProductVersion "1.0.0.0"
VIAddVersionKey "ProductName" "Bravo Virtual Console"
VIAddVersionKey "FileDescription" "Bravo Virtual Console installer"
VIAddVersionKey "CompanyName" "Moron Bytes Game Studio"
VIAddVersionKey "FileVersion" "1.0.0.0"

!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Polish"

Section "Bravo (required)"
    SetOutPath "$INSTDIR"
    File "..\Windows\bravo.exe"
    File "..\Windows\README.txt"
    File "..\Windows\launcher_preview.png"
    File "..\Windows\launcher_preview_pl.png"
    SetOutPath "$INSTDIR\assets\branding"
    File "..\Windows\assets\branding\bravo_text_logo.png"
    SetOutPath "$INSTDIR\games"
    File "..\Windows\games\simple_chess.brv"
    File "..\Windows\games\tiny_garden.brv"
    File "..\Windows\games\star_dodger.brv"
    File "..\Windows\games\brick_buster.brv"

    CreateDirectory "$SMPROGRAMS\Bravo Virtual Console"
    CreateShortcut "$SMPROGRAMS\Bravo Virtual Console\Bravo Virtual Console.lnk" "$INSTDIR\bravo.exe"
    CreateShortcut "$DESKTOP\Bravo Virtual Console.lnk" "$INSTDIR\bravo.exe"
    WriteUninstaller "$INSTDIR\uninstall.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "DisplayName" "Bravo Virtual Console"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "DisplayVersion" "1.0.0"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "Publisher" "Moron Bytes Game Studio"
SectionEnd

Section "Uninstall"
    Delete "$DESKTOP\Bravo Virtual Console.lnk"
    RMDir /r "$SMPROGRAMS\Bravo Virtual Console"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole"
    ; Remove program files but keep user saves/settings (bravo_saves, bravo_data).
    RMDir /r "$INSTDIR\games"
    RMDir /r "$INSTDIR\assets"
    Delete "$INSTDIR\bravo.exe"
    Delete "$INSTDIR\README.txt"
    Delete "$INSTDIR\launcher_preview.png"
    Delete "$INSTDIR\launcher_preview_pl.png"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
SectionEnd
