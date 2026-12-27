@echo off
setlocal
pushd "%~dp0..\addons\taper-warp-tools" || exit /b 1
call build.cmd || goto :failed
if not exist "dist\" mkdir "dist" || goto :failed
set "TAPER_WARP_ARCHIVE=dist/TaperWarpTools-0.7.30-win-x64.zip"
tar.exe -a -cf "%TAPER_WARP_ARCHIVE%" -C "%~dp0.." INSTALL.md LICENSE -C "%CD%\build" TaperWarpTools.exe native_bridge_v0730.dll viewer/vessel-viewer.html viewer/vessel-viewer.js viewer/vessel-studio.js viewer/vessel-studio-radiance.js || goto :failed
certutil.exe -hashfile "%TAPER_WARP_ARCHIVE%" SHA256 > "%TAPER_WARP_ARCHIVE%.sha256.txt" || goto :failed
echo %TAPER_WARP_ARCHIVE%
popd
exit /b 0

:failed
popd
exit /b 1
