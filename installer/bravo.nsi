; Bravo Virtual Console - Windows installer (0.1.3)
; Build: makensis bravo.nsi  (NSIS available at "C:\Program Files (x86)\NSIS\makensis.exe")
;
; The beta 1.0.0 release folders stay untouched; a fresh release can point the
; installer at a new build and an updated README without editing this file:
;   makensis /DBRAVO_EXE=C:\path\to\bravo.exe /DBRAVO_README=C:\path\to\README.txt bravo.nsi

Unicode True
SetCompressor /SOLID lzma

!include "MUI2.nsh"

; Folder with the launcher previews, logo and games (default: ..\Windows).
!ifndef BRAVO_DIR
  !define BRAVO_DIR "..\Windows"
!endif
; Runtime exe (default: the one in BRAVO_DIR).
!ifndef BRAVO_EXE
  !define BRAVO_EXE "${BRAVO_DIR}\bravo.exe"
!endif
; README.txt packed next to it.
!ifndef BRAVO_README
  !define BRAVO_README "${BRAVO_DIR}\README.txt"
!endif

Name "Bravo Virtual Console"
!ifndef BRAVO_OUTFILE
  !define BRAVO_OUTFILE "Bravo_Setup_0.1.3.exe"
!endif
OutFile "${BRAVO_OUTFILE}"
InstallDir "$PROGRAMFILES64\Bravo"
RequestExecutionLevel admin

VIProductVersion "0.1.3.0"
VIAddVersionKey "ProductName" "Bravo Virtual Console"
VIAddVersionKey "FileDescription" "Bravo Virtual Console installer"
VIAddVersionKey "CompanyName" "Moron Bytes Game Studio"
VIAddVersionKey "FileVersion" "0.1.3.0"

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
    File "${BRAVO_EXE}"
    File "${BRAVO_README}"
    File "${BRAVO_DIR}\launcher_preview.png"
    File "${BRAVO_DIR}\launcher_preview_pl.png"
    SetOutPath "$INSTDIR\assets\branding"
    File "${BRAVO_DIR}\assets\branding\bravo_text_logo.png"
    SetOutPath "$INSTDIR\games"
    File "${BRAVO_DIR}\games\simple_chess.brv"
    File "${BRAVO_DIR}\games\waterpolo.brv"
    File "${BRAVO_DIR}\games\tiny_garden.brv"
    File "${BRAVO_DIR}\games\star_dodger.brv"
    File "${BRAVO_DIR}\games\brick_buster.brv"

    CreateDirectory "$SMPROGRAMS\Bravo Virtual Console"
    CreateShortcut "$SMPROGRAMS\Bravo Virtual Console\Bravo Virtual Console.lnk" "$INSTDIR\bravo.exe"
    CreateShortcut "$DESKTOP\Bravo Virtual Console.lnk" "$INSTDIR\bravo.exe"
    WriteUninstaller "$INSTDIR\uninstall.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "DisplayName" "Bravo Virtual Console"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "DisplayVersion" "0.1.3"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole" "Publisher" "Moron Bytes Game Studio"
    ; .brv packages open with Bravo: double-click imports the game into the
    ; library (copy to the user games folder) and opens the launcher.
    WriteRegStr HKLM "Software\Classes\.brv" "" "Bravo.GamePackage"
    WriteRegStr HKLM "Software\Classes\Bravo.GamePackage" "" "Bravo Game Package"
    WriteRegStr HKLM "Software\Classes\Bravo.GamePackage" "FriendlyTypeName" "Gra Bravo"
    WriteRegStr HKLM "Software\Classes\Bravo.GamePackage\DefaultIcon" "" "$INSTDIR\bravo.exe,0"
    WriteRegStr HKLM "Software\Classes\Bravo.GamePackage\shell\open\command" "" '"$INSTDIR\bravo.exe" --import "%1"'
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

Section "Uninstall"
    Delete "$DESKTOP\Bravo Virtual Console.lnk"
    RMDir /r "$SMPROGRAMS\Bravo Virtual Console"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\BravoVirtualConsole"
    ; Remove the .brv association only when it still points at this install.
    ReadRegStr $0 HKLM "Software\Classes\.brv" ""
    StrCmp $0 "Bravo.GamePackage" 0 +2
      DeleteRegKey HKLM "Software\Classes\.brv"
    DeleteRegKey HKLM "Software\Classes\Bravo.GamePackage"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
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
