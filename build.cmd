@echo off
setlocal
set "LIGHTBURN_ADDON_ID=%~1"
if "%LIGHTBURN_ADDON_ID%"=="" set "LIGHTBURN_ADDON_ID=taper-warp-tools"
if not "%~2"=="" goto :usage
if /i "%LIGHTBURN_ADDON_ID%"=="name-logo" goto :name_logo
if /i "%LIGHTBURN_ADDON_ID%"=="swap-positions" goto :swap_only
if /i "%LIGHTBURN_ADDON_ID%"=="telegram-notifications" goto :telegram
if /i "%LIGHTBURN_ADDON_ID%"=="rotary-settle" goto :rotary_only
if /i "%LIGHTBURN_ADDON_ID%"=="rotary-shape-check" goto :rotary_shape_check
if /i not "%LIGHTBURN_ADDON_ID%"=="taper-warp-tools" goto :usage
call "%~dp0addons\taper-warp-tools\build.cmd"
if errorlevel 1 exit /b 1
:rotary_only
call "%~dp0addons\rotary-settle\build.cmd"
if errorlevel 1 exit /b 1
if /i "%LIGHTBURN_ADDON_ID%"=="rotary-settle" exit /b 0
:telegram
call "%~dp0addons\telegram-notifications\build.cmd"
if errorlevel 1 exit /b 1
if /i "%LIGHTBURN_ADDON_ID%"=="telegram-notifications" exit /b 0
:swap_only
call "%~dp0addons\swap-positions\build.cmd"
if errorlevel 1 exit /b 1
if /i "%LIGHTBURN_ADDON_ID%"=="swap-positions" exit /b 0
:name_logo
call "%~dp0addons\name-logo\build.cmd"
if errorlevel 1 exit /b 1
if /i "%LIGHTBURN_ADDON_ID%"=="name-logo" exit /b 0
:rotary_shape_check
call "%~dp0addons\rotary-shape-check\build.cmd"
exit /b %errorlevel%

:usage
echo Usage: build.cmd [taper-warp-tools^|telegram-notifications^|swap-positions^|name-logo^|rotary-settle^|rotary-shape-check]
exit /b 1
