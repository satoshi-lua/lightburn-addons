@echo off
setlocal
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
  echo Open "x64 Native Tools Command Prompt for VS" and run build.cmd.
  exit /b 1
)
pushd "%~dp0" || exit /b 1
if not exist "build\" mkdir "build" || goto :failed
pushd "build" || goto :failed
cl /nologo /std:c++17 /utf-8 /EHsc /MT "..\tests\test_name_logo.cpp" || goto :build_failed
test_name_logo.exe || goto :build_failed
popd
popd
exit /b 0
:build_failed
popd
:failed
popd
exit /b 1
