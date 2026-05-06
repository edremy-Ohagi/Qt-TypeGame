@echo off
setlocal EnableExtensions EnableDelayedExpansion

set "RESOLVED_QT5_DIR="
set "RESOLVED_QT_PREFIX="
set "RESOLVED_QT_BIN="
set "RESOLVED_WINDEPLOYQT="

if defined Qt5_DIR (
	set "CANDIDATE_QT5_DIR=!Qt5_DIR!"
	call :UseQt5Dir
)

if not defined RESOLVED_QT5_DIR if defined QTDIR (
	call :TryPrefix "!QTDIR!"
)

if not defined RESOLVED_QT5_DIR if defined CMAKE_PREFIX_PATH (
	for %%P in ("!CMAKE_PREFIX_PATH:;=" "!") do (
		if not defined RESOLVED_QT5_DIR (
			call :TryPrefix "%%~P"
		)
	)
)

if not defined RESOLVED_QT5_DIR (
	for /f "delims=" %%Q in ('where qmake 2^>nul') do (
		if not defined RESOLVED_QT5_DIR (
			set "QMAKE_EXE=%%~fQ"
			set "QMAKE_VERSION="
			for /f "delims=" %%V in ('"!QMAKE_EXE!" -query QT_VERSION 2^>nul') do set "QMAKE_VERSION=%%V"
			if "!QMAKE_VERSION:~0,2!"=="5." (
				set "QMAKE_PREFIX="
				for /f "delims=" %%P in ('"!QMAKE_EXE!" -query QT_INSTALL_PREFIX 2^>nul') do set "QMAKE_PREFIX=%%P"
				if defined QMAKE_PREFIX (
					call :TryPrefix "!QMAKE_PREFIX!"
				)
			)
		)
	)
)

if not defined RESOLVED_QT5_DIR (
	echo Qt5 was not found.
echo Set Qt5_DIR to the directory containing Qt5Config.cmake, for example:
echo   set Qt5_DIR=C:\Qt\5.15.2\msvc2019_64\lib\cmake\Qt5
echo Or set QTDIR to a Qt5 installation root, for example:
echo   set QTDIR=C:\Qt\5.15.2\msvc2019_64
echo CMAKE_PREFIX_PATH pointing at a Qt5 root is also accepted.
echo This project requires Qt5; Qt6 on PATH is not compatible.
endlocal & exit /b 1
)

if not defined RESOLVED_QT_PREFIX (
	for %%I in ("!RESOLVED_QT5_DIR!\..\..\..") do set "RESOLVED_QT_PREFIX=%%~fI"
)

if exist "!RESOLVED_QT_PREFIX!\bin" (
	set "RESOLVED_QT_BIN=!RESOLVED_QT_PREFIX!\bin"
)

if exist "!RESOLVED_QT_PREFIX!\bin\windeployqt.exe" (
	set "RESOLVED_WINDEPLOYQT=!RESOLVED_QT_PREFIX!\bin\windeployqt.exe"
) else if exist "!RESOLVED_QT_PREFIX!\tools\qt5\bin\windeployqt.exe" (
	set "RESOLVED_WINDEPLOYQT=!RESOLVED_QT_PREFIX!\tools\qt5\bin\windeployqt.exe"
)

endlocal ^
	& set "TYPEGAME_QT5_DIR=%RESOLVED_QT5_DIR%" ^
	& set "TYPEGAME_QT_PREFIX=%RESOLVED_QT_PREFIX%" ^
	& set "TYPEGAME_QT_BIN=%RESOLVED_QT_BIN%" ^
	& set "TYPEGAME_WINDEPLOYQT=%RESOLVED_WINDEPLOYQT%" ^
	& exit /b 0

:UseQt5Dir
for %%I in ("!CANDIDATE_QT5_DIR!") do set "CANDIDATE_QT5_DIR=%%~fI"
if exist "!CANDIDATE_QT5_DIR!\Qt5Config.cmake" (
	set "RESOLVED_QT5_DIR=!CANDIDATE_QT5_DIR!"
	for %%I in ("!RESOLVED_QT5_DIR!\..\..\..") do set "RESOLVED_QT_PREFIX=%%~fI"
)
exit /b 0

:TryPrefix
set "CANDIDATE_PREFIX=%~1"
if not defined CANDIDATE_PREFIX exit /b 0
for %%I in ("!CANDIDATE_PREFIX!") do set "CANDIDATE_PREFIX=%%~fI"
if exist "!CANDIDATE_PREFIX!\lib\cmake\Qt5\Qt5Config.cmake" (
	set "RESOLVED_QT_PREFIX=!CANDIDATE_PREFIX!"
	set "RESOLVED_QT5_DIR=!CANDIDATE_PREFIX!\lib\cmake\Qt5"
	exit /b 0
)
if exist "!CANDIDATE_PREFIX!\share\cmake\Qt5\Qt5Config.cmake" (
	set "RESOLVED_QT_PREFIX=!CANDIDATE_PREFIX!"
	set "RESOLVED_QT5_DIR=!CANDIDATE_PREFIX!\share\cmake\Qt5"
	exit /b 0
)
exit /b 0
