@echo off
setlocal
set "LIGHTBURN_ADDON_ID=%~1"
if "%LIGHTBURN_ADDON_ID%"=="" set "LIGHTBURN_ADDON_ID=taper-warp-tools"
if not "%~2"=="" goto :usage
if /i not "%LIGHTBURN_ADDON_ID%"=="taper-warp-tools" goto :usage
call "%~dp0addons\taper-warp-tools\package.cmd"
exit /b %errorlevel%

:usage
echo Usage: package.cmd [taper-warp-tools]
exit /b 1
