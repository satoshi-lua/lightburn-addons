@echo off
setlocal
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
  echo Open "x64 Native Tools Command Prompt for VS" and run build.cmd.
  exit /b 1
)
rem Keep the existing launcher location, shortcuts and adjacent preferences.
pushd "%~dp0..\addons\taper-warp-tools" || exit /b 1
if not exist "build\" mkdir "build" || goto :failed
pushd "build" || goto :failed
if not exist "viewer\" mkdir "viewer" || goto :build_failed
for %%F in (vessel-viewer.html vessel-viewer.js vessel-studio.js vessel-studio-radiance.js) do (
  copy /y "..\viewer\%%F" "viewer\" >nul || goto :build_failed
)

cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /LD "%~dp0bridge\native_bridge.cpp" /link /OUT:native_bridge_v0730.dll user32.lib || goto :build_failed
rc /nologo /i "%~dp0assets" /fo "launcher.res" "%~dp0launcher\launcher.rc" || goto :build_failed
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT "%~dp0launcher\launcher.cpp" launcher.res /link /SUBSYSTEM:WINDOWS /OUT:TaperWarpTools.exe user32.lib || goto :build_failed
cl /nologo /std:c++17 /utf-8 /EHsc /MT "%~dp0tests\test_lightburn_profile.cpp" || goto :build_failed
test_lightburn_profile.exe || goto :build_failed

popd
popd
exit /b 0

:build_failed
popd
:failed
popd
exit /b 1
