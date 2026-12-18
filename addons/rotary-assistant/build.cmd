@echo off
setlocal
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
  echo Open the x64 Native Tools Command Prompt for VS and run build.cmd.
  exit /b 1
)
pushd "%~dp0" || exit /b 1
if not exist "build\" mkdir "build" || goto :failed
pushd "build" || goto :failed
if /i "%~1"=="shape-check" goto :shape_check
cl /nologo /std:c++17 /utf-8 /EHsc /MT "..\tests\test_settle_wait.cpp"
if errorlevel 1 goto :build_failed
test_settle_wait.exe
if errorlevel 1 goto :build_failed
if /i "%~1"=="settle" goto :done
:shape_check
cl /nologo /std:c++17 /utf-8 /EHsc /MT "..\tests\test_shape_size.cpp" || goto :build_failed
test_shape_size.exe || goto :build_failed
:done
popd
popd
exit /b 0

:build_failed
popd
:failed
popd
exit /b 1
