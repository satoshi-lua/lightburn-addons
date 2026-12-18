@echo off
setlocal
call "%~dp0..\..\runtime\build.cmd" || exit /b 1
pushd "%~dp0" || exit /b 1
pushd "build" || goto :failed

cl /nologo /std:c++17 /utf-8 /EHsc /MT "..\tests\test_compensation.cpp" || goto :build_failed
test_compensation.exe || goto :build_failed
cl /nologo /std:c++17 /utf-8 /EHsc /MT "..\tests\test_preview_svg.cpp" || goto :build_failed
test_preview_svg.exe || goto :build_failed
cl /nologo /std:c++17 /utf-8 /EHsc /MT "..\tests\test_presets.cpp" || goto :build_failed
test_presets.exe || goto :build_failed
cl /nologo /std:c++17 /utf-8 /EHsc /MT "..\tests\test_warp_groups.cpp" || goto :build_failed
test_warp_groups.exe || goto :build_failed

popd
popd
exit /b 0

:build_failed
popd
:failed
popd
exit /b 1
