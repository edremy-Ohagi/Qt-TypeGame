@echo off
setlocal EnableExtensions

for %%I in ("%~dp0..") do set "ROOT_DIR=%%~fI"
set "BUILD_DIR=%ROOT_DIR%\build\vs2019-x64"
set "CONFIG=Debug"
set "MIN_LINE_RATE=0.80"
set "WPS_THIRDPARTY_ROOT=C:\Users\Administrator\Documents\AllPrograms2\WPS\thirdparty_install"
set "QT5_PREFIX=%WPS_THIRDPARTY_ROOT%\vcpkg\installed\x64-windows"
set "QT5_DIR=%QT5_PREFIX%\share\cmake\Qt5"
set "OPENCPPCOVERAGE_EXE=OpenCppCoverage.exe"
set "PATH=%QT5_PREFIX%\bin;%PATH%"

if not "%~1"=="" set "BUILD_DIR=%~f1"
if not "%~2"=="" set "CONFIG=%~2"

set "COVERAGE_DIR=%BUILD_DIR%\coverage"
set "COVERAGE_XML=%COVERAGE_DIR%\non_ui_coverage.xml"
set "COVERAGE_HTML=%COVERAGE_DIR%\html"

if not exist "%QT5_DIR%\Qt5Config.cmake" (
	echo WPS Qt5 was not found at "%QT5_DIR%".
	exit /b 1
)

where cmake >nul 2>nul
if errorlevel 1 (
	echo CMake was not found in PATH.
	exit /b 1
)

where OpenCppCoverage.exe >nul 2>nul
if errorlevel 1 (
	where OpenCppCoverage >nul 2>nul
	if errorlevel 1 (
		if exist "C:\Program Files\OpenCppCoverage\OpenCppCoverage.exe" (
			set "OPENCPPCOVERAGE_EXE=C:\Program Files\OpenCppCoverage\OpenCppCoverage.exe"
		) else if exist "C:\Program Files (x86)\OpenCppCoverage\OpenCppCoverage.exe" (
			set "OPENCPPCOVERAGE_EXE=C:\Program Files (x86)\OpenCppCoverage\OpenCppCoverage.exe"
		) else (
			echo OpenCppCoverage was not found in PATH or the default install directories.
			echo Install it and rerun: scripts\run_coverage_win.bat [build_dir] [Debug^|Release]
			exit /b 1
		)
	)
)

if not exist "%BUILD_DIR%\CMakeCache.txt" (
	echo Configuring coverage build at "%BUILD_DIR%".
	cmake -S "%ROOT_DIR%" -B "%BUILD_DIR%" -G "Visual Studio 16 2019" -A x64 "-DTYPEGAME_WPS_THIRDPARTY_ROOT:PATH=%WPS_THIRDPARTY_ROOT%" "-DQt5_DIR:PATH=%QT5_DIR%"
	if errorlevel 1 exit /b 1
)

echo Building non-UI test targets for %CONFIG%.
cmake --build "%BUILD_DIR%" --config "%CONFIG%" --target common_core_test apple_model_test space_model_test
if errorlevel 1 exit /b 1

if not exist "%COVERAGE_DIR%" mkdir "%COVERAGE_DIR%"

echo Running OpenCppCoverage for CTest label non_ui.
"%OPENCPPCOVERAGE_EXE%" ^
	--cover_children ^
	--sources "%ROOT_DIR%\src\apple" ^
	--sources "%ROOT_DIR%\src\space" ^
	--sources "%ROOT_DIR%\src\common\core" ^
	--sources "%ROOT_DIR%\src\common\test" ^
	--excluded_sources "%ROOT_DIR%\src\apple\apple_controller.cc" ^
	--excluded_sources "%ROOT_DIR%\src\apple\apple_view.cc" ^
	--excluded_sources "%ROOT_DIR%\src\space\space_controller.cc" ^
	--excluded_sources "%ROOT_DIR%\src\space\space_view.cc" ^
	--modules "%BUILD_DIR%\%CONFIG%\common_core_test.exe" ^
	--modules "%BUILD_DIR%\%CONFIG%\apple_model_test.exe" ^
	--modules "%BUILD_DIR%\%CONFIG%\space_model_test.exe" ^
	--modules "%BUILD_DIR%\%CONFIG%\typegame.exe" ^
	--export_type cobertura:"%COVERAGE_XML%" ^
	--export_type html:"%COVERAGE_HTML%" ^
	-- ctest --test-dir "%BUILD_DIR%" -C "%CONFIG%" -L non_ui --output-on-failure
if errorlevel 1 exit /b 1

powershell -NoProfile -ExecutionPolicy Bypass -Command "if (!(Test-Path $env:COVERAGE_XML)) { Write-Error 'Coverage XML was not generated.'; exit 1 }; [xml]$doc = Get-Content -Raw $env:COVERAGE_XML; $valid = [int]$doc.coverage.'lines-valid'; $covered = [int]$doc.coverage.'lines-covered'; if ($valid -le 0) { Write-Error 'Coverage report is empty. Use a build with PDB debug symbols, normally Debug.'; exit 2 }; $rate = [double]$doc.coverage.'line-rate'; $percent = [math]::Round($rate * 100, 2); Write-Host ('Non-UI line coverage: {0}%% ({1}/{2} lines)' -f $percent, $covered, $valid); if ($rate -lt [double]$env:MIN_LINE_RATE) { Write-Error ('Coverage is below {0:P0}.' -f [double]$env:MIN_LINE_RATE); exit 2 }"
if errorlevel 1 exit /b %errorlevel%

echo Coverage XML: "%COVERAGE_XML%"
echo Coverage HTML: "%COVERAGE_HTML%\index.html"
endlocal
