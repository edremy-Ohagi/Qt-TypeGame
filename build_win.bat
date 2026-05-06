@echo off
setlocal EnableExtensions

set "ROOT_DIR=%~dp0"
set "ROOT_DIR=%ROOT_DIR:~0,-1%"
set "BUILD_DIR=%ROOT_DIR%\build\vs2019-x64"

call "%ROOT_DIR%\scripts\resolve_qt5_env.bat"
if errorlevel 1 (
	exit /b 1
)

if defined TYPEGAME_QT_BIN (
	set "PATH=%TYPEGAME_QT_BIN%;%PATH%"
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

echo Configuring TypeGame with Qt5 from the local environment.
echo Qt5: "%TYPEGAME_QT5_DIR%"
echo Build architecture: x64

cmake -S "%ROOT_DIR%" -B "%BUILD_DIR%" -G "Visual Studio 16 2019" -A x64 "-DQt5_DIR:PATH=%TYPEGAME_QT5_DIR%" "-DCMAKE_PREFIX_PATH:PATH=%TYPEGAME_QT_PREFIX%"
if errorlevel 1 (
	exit /b 1
)

cmake --build "%BUILD_DIR%" --config Release --target typegame
if errorlevel 1 (
	exit /b 1
)

if defined TYPEGAME_WINDEPLOYQT (
	"%TYPEGAME_WINDEPLOYQT%" --release --no-angle --no-opengl-sw "%BUILD_DIR%\Release\typegame.exe"
	if errorlevel 1 (
		exit /b 1
	)
) else (
	echo Warning: windeployqt was not found; the exe may need Qt DLLs and plugins on PATH.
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
	if defined TYPEGAME_QT_BIN (
		if exist "%TYPEGAME_QT_BIN%\%%D" (
			copy /Y "%TYPEGAME_QT_BIN%\%%D" "%BUILD_DIR%\Release\" >nul
		)
	)
)

echo Built "%BUILD_DIR%\Release\typegame.exe".
endlocal
