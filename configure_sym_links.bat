@echo off
:: Verifica si ya tiene permisos de administrador
net session >nul 2>&1
if %errorlevel% neq 0 (
    :: Si no es admin, se relanza a si mismo pidiendo UAC
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

:: Restaura la carpeta del script (al elevarse, Windows cambia a System32)
cd /d "%~dp0"

:: ==========================================
:: TU CODIGO VA AQUI ABAJO
:: ==========================================


mklink /D ".\dxc" ".\dxc_2026_09_29"