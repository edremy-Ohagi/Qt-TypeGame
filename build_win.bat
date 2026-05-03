@echo off
setlocal EnableExtensions

set "ROOT_DIR=%~dp0"
set "ROOT_DIR=%ROOT_DIR:~0,-1%"
set "BUILD_DIR=%ROOT_DIR%\build\vs2019-x64"
set "WPS_THIRDPARTY_ROOT=C:\Users\Administrator\Documents\AllPrograms2\WPS\thirdparty_install"
set "QT5_PREFIX=%WPS_THIRDPARTY_ROOT%\vcpkg\installed\x64-windows"
set "QT5_DIR=%QT5_PREFIX%\share\cmake\Qt5"
set "VCPKG_BIN=%QT5_PREFIX%\bin"
set "WINDEPLOYQT=%QT5_PREFIX%\tools\qt5\bin\windeployqt.exe"

if not exist "%QT5_DIR%\Qt5Config.cmake" (
	echo WPS Qt5 was not found at "%QT5_DIR%".
	exit /b 1
)

where cmake >nul 2>nul
if errorlevel 1 (
	echo CMake was not found in PATH.
	exit /b 1
)

where cl >nul 2>nul
if errorlevel 1 (
	echo MSVC cl.exe was not found. Run this script from the VS2019 x64_x86 Cross Tools Command Prompt.
	exit /b 1
)

echo Configuring TypeGame with WPS Qt5.
echo Qt5: "%QT5_DIR%"
echo Build architecture: x64

cmake -S "%ROOT_DIR%" -B "%BUILD_DIR%" -G "Visual Studio 16 2019" -A x64 "-DTYPEGAME_WPS_THIRDPARTY_ROOT:PATH=%WPS_THIRDPARTY_ROOT%" "-DQt5_DIR:PATH=%QT5_DIR%"
if errorlevel 1 (
	exit /b 1
)

cmake --build "%BUILD_DIR%" --config Release --target typegame
if errorlevel 1 (
	exit /b 1
)

if exist "%WINDEPLOYQT%" (
	"%WINDEPLOYQT%" --release --no-angle --no-opengl-sw "%BUILD_DIR%\Release\typegame.exe"
	if errorlevel 1 (
		exit /b 1
	)
) else (
	echo Warning: windeployqt was not found at "%WINDEPLOYQT%"; the exe may need Qt DLLs on PATH.
)

for %%D in (
	brotlicommon.dll
	brotlidec.dll
	bz2.dll
	double-conversion.dll
	freetype.dll
	harfbuzz.dll
	jpeg62.dll
	liblzma.dll
	libpng16.dll
	libsharpyuv.dll
	libwebp.dll
	libwebpdemux.dll
	libwebpmux.dll
	pcre2-16.dll
	tiff.dll
	zlib1.dll
	zstd.dll
) do (
	if exist "%VCPKG_BIN%\%%D" (
		copy /Y "%VCPKG_BIN%\%%D" "%BUILD_DIR%\Release\" >nul
	) else (
		echo Warning: runtime dependency %%D was not found in "%VCPKG_BIN%".
	)
)

echo Built "%BUILD_DIR%\Release\typegame.exe".
endlocal
