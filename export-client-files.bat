@echo off
REM export-client-files.bat — generates the 4 DB-derived client data files
REM and copies them into <client>\ and <client>\Resources\
REM Usage: export-client-files.bat [^<EQ-client-folder^>]
REM   The folder can also live in export-client-files.ini next to this script:
REM       CLIENT_DIR=<client-root>
REM   A command-line argument always wins over the ini value.

setlocal enabledelayedexpansion

set "INIFILE=%~dp0export-client-files.ini"
set "CLIENT="

REM 1) command-line argument
if not "%~1"=="" set "CLIENT=%~1"

REM 2) ini fallback
if not defined CLIENT if exist "%INIFILE%" (
    for /f "usebackq tokens=1,* delims==" %%A in ("%INIFILE%") do (
        if /i "%%A"=="CLIENT_DIR" if not "%%B"=="" set "CLIENT=%%B"
    )
)

REM strip surrounding quotes and up to four trailing spaces from the ini value
if defined CLIENT set "CLIENT=%CLIENT:"=%"
for /l %%I in (1,1,4) do if defined CLIENT if "!CLIENT:~-1!"==" " set "CLIENT=!CLIENT:~0,-1!"

if not defined CLIENT (
    echo Usage: export-client-files.bat ^<EQ-client-folder^>
    echo    or set CLIENT_DIR in "%INIFILE%"
    exit /b 1
)

if not exist "%CLIENT%\" (
    echo ERROR: client folder [%CLIENT%] does not exist.
    exit /b 1
)
set "EXEDIR=%~dp0Release-NMS-Server\Build\bin\Release"
set "EXPORT=%EXEDIR%\export"

if not exist "%EXEDIR%\export_client_files.exe" (
    echo ERROR: %EXEDIR%\export_client_files.exe not found. Build the server first.
    exit /b 1
)

echo Running export_client_files.exe...
rem The exporter must run with its CWD set to the bin directory (it loads eqemu_config.json from there).
pushd "%EXEDIR%"
export_client_files.exe
set "EXERR=%ERRORLEVEL%"
popd
if not "%EXERR%"=="0" (
    echo ERROR: export_client_files.exe failed with code %EXERR% - NOT copying stale exports.
    exit /b 1
)

if not exist "%EXPORT%" (
    echo ERROR: export folder not created.
    exit /b 1
)

for %%F in (spells_us.txt dbstr_us.txt SkillCaps.txt BaseData.txt) do (
    if exist "!EXPORT!\%%F" (
        copy /Y "!EXPORT!\%%F" "!CLIENT!\%%F" >nul
        if exist "!CLIENT!\Resources\%%F" (
            copy /Y "!EXPORT!\%%F" "!CLIENT!\Resources\%%F" >nul
        ) else (
            mkdir "!CLIENT!\Resources" 2>nul
            copy /Y "!EXPORT!\%%F" "!CLIENT!\Resources\%%F" >nul
        )
        echo Copied %%F
    ) else (
        echo WARNING: !EXPORT!\%%F not found
    )
)

echo Done.
endlocal
