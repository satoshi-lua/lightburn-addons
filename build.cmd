@echo off
setlocal
set "LIGHTBURN_ADDON_ID=%~1"
if "%LIGHTBURN_ADDON_ID%"=="" set "LIGHTBURN_ADDON_ID=taper-warp-tools"
if not "%~2"=="" goto :usage
if /i "%LIGHTBURN_ADDON_ID%"=="telegram-notifications" goto :telegram
if /i not "%LIGHTBURN_ADDON_ID%"=="taper-warp-tools" goto :usage
call "%~dp0addons\taper-warp-tools\build.cmd"
if errorlevel 1 exit /b 1
:telegram
call "%~dp0addons\telegram-notifications\build.cmd"
exit /b %errorlevel%

:usage
echo Usage: build.cmd [taper-warp-tools^|telegram-notifications]
exit /b 1
