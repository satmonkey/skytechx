@echo off
setlocal

set "ROOT=%~dp0"
set "BUILD_FILE=%ROOT%build.txt"
set "HEADER_FILE=%ROOT%build_inc.h"

if not exist "%BUILD_FILE%" (
	echo Build number file not found: "%BUILD_FILE%"
	exit /b 1
)

set /p var=<"%BUILD_FILE%"
set /a var=var+1 >nul 2>&1
if errorlevel 1 (
	echo Invalid build number in "%BUILD_FILE%"
	exit /b 1
)

>"%BUILD_FILE%" echo %var%
>"%HEADER_FILE%" echo #ifndef BUILD_INC_H
>>"%HEADER_FILE%" echo #define BUILD_INC_H
>>"%HEADER_FILE%" echo.
>>"%HEADER_FILE%" echo #define DEF_BUILD_NO %var%
>>"%HEADER_FILE%" echo.
>>"%HEADER_FILE%" echo #endif

echo %var%

call "%ROOT%.vscode\build-release.bat" %*
exit /b %errorlevel%
