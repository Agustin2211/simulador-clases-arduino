; Instalador para Windows 8.1. Instala solo para el usuario actual: no pide clave de administrador.
Unicode true
!include MUI2.nsh
!include x64.nsh
!include WinVer.nsh
!define CLAVE "Software\Microsoft\Windows\CurrentVersion\Uninstall\SimuladorClases"

Name "Simulador"
OutFile "${SALIDA}"
InstallDir "$LOCALAPPDATA\Programs\Simulador"
RequestExecutionLevel user
SetCompressor /SOLID lzma

!define MUI_ICON "${ICONO}"
!define MUI_UNICON "${ICONO}"
!define MUI_FINISHPAGE_RUN "$INSTDIR\simulador.exe"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Spanish"

Function .onInit
  ${IfNot} ${AtLeastWin8.1}
    MessageBox MB_ICONSTOP "Este programa necesita Windows 8.1 o más nuevo." /SD IDOK
    Abort
  ${EndIf}
FunctionEnd

; Solo lo que instala este programa: si hay archivos del usuario en la carpeta, quedan
!macro BORRAR_PROGRAMA
  Delete "$INSTDIR\*.dll"
  Delete "$INSTDIR\qt.conf"
  Delete "$INSTDIR\LEEME.txt"
  RMDir /r "$INSTDIR\componentes\AVR"
  RMDir "$INSTDIR\componentes"
  RMDir /r "$INSTDIR\platforms"
  RMDir /r "$INSTDIR\styles"
  RMDir /r "$INSTDIR\imageformats"
  RMDir /r "$INSTDIR\iconengines"
  RMDir /r "$INSTDIR\audio"
  RMDir /r "$INSTDIR\translations"
  RMDir /r "$INSTDIR\licencias"
  Delete "$INSTDIR\ejemplos\quien-apreto-primero.sim2"
  Delete "$INSTDIR\ejemplos\contador-con-reloj.sim2"
  Delete "$INSTDIR\ejemplos\semisumador.sim2"
  Delete "$INSTDIR\ejemplos\arduino-parpadeo.sim2"
  Delete "$INSTDIR\ejemplos\parpadeo-lento.c"
  Delete "$INSTDIR\ejemplos\parpadeo-lento.hex"
  RMDir "$INSTDIR\ejemplos"
!macroend

; Si el programa está abierto no se puede reemplazar: avisa y deja reintentar
!macro ESPERAR_CERRADO
  StrCpy $0 0
  ${Do}
    ClearErrors
    Delete "$INSTDIR\simulador.exe"
    ${IfNot} ${FileExists} "$INSTDIR\simulador.exe"
      ${ExitDo}
    ${EndIf}
    IntOp $0 $0 + 1
    ${If} $0 < 7 ; Puede estar terminando de cerrarse
      Sleep 500
    ${Else}
      MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "El Simulador está abierto. Guardá tu trabajo, cerralo y tocá Reintentar." /SD IDCANCEL IDRETRY +2
      Abort
    ${EndIf}
  ${Loop}
!macroend

Section
  !insertmacro ESPERAR_CERRADO
  !insertmacro BORRAR_PROGRAMA
  SetOutPath "$INSTDIR"
  ${If} ${RunningX64}
    File /r "${ORIGEN}/win64/*"
  ${Else}
    File /r "${ORIGEN}/win32/*"
  ${EndIf}
  WriteUninstaller "$INSTDIR\desinstalar.exe"

  CreateDirectory "$SMPROGRAMS\Simulador"
  CreateShortcut "$SMPROGRAMS\Simulador\Simulador.lnk" "$INSTDIR\simulador.exe"
  CreateShortcut "$SMPROGRAMS\Simulador\Ejemplos.lnk" "$INSTDIR\ejemplos"
  CreateShortcut "$DESKTOP\Simulador.lnk" "$INSTDIR\simulador.exe"

  WriteRegStr HKCU "Software\Classes\.sim2" "" "SimuladorClases.circuito"
  WriteRegStr HKCU "Software\Classes\SimuladorClases.circuito" "" "Circuito del Simulador"
  WriteRegStr HKCU "Software\Classes\SimuladorClases.circuito\DefaultIcon" "" "$INSTDIR\simulador.exe,0"
  WriteRegStr HKCU "Software\Classes\SimuladorClases.circuito\shell\open\command" "" '"$INSTDIR\simulador.exe" "%1"'
  WriteRegStr HKCU "${CLAVE}" "DisplayName" "Simulador"
  WriteRegStr HKCU "${CLAVE}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${CLAVE}" "DisplayIcon" "$INSTDIR\simulador.exe"
  WriteRegStr HKCU "${CLAVE}" "UninstallString" '"$INSTDIR\desinstalar.exe"'
  WriteRegDWORD HKCU "${CLAVE}" "NoModify" 1
  WriteRegDWORD HKCU "${CLAVE}" "NoRepair" 1
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

Section Uninstall
  !insertmacro ESPERAR_CERRADO
  !insertmacro BORRAR_PROGRAMA
  Delete "$INSTDIR\desinstalar.exe"
  SetOutPath "$TEMP"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\Simulador\Simulador.lnk"
  Delete "$SMPROGRAMS\Simulador\Ejemplos.lnk"
  RMDir "$SMPROGRAMS\Simulador"
  Delete "$DESKTOP\Simulador.lnk"
  DeleteRegKey HKCU "Software\Classes\SimuladorClases.circuito"
  DeleteRegKey HKCU "Software\Classes\.sim2"
  DeleteRegKey HKCU "${CLAVE}"
SectionEnd
