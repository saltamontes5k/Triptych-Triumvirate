@echo off
setlocal EnableExtensions
title NMS Server - STOP ALL
echo ==============================================
echo   NMS Server - Stopping all server processes
echo ==============================================
echo.

rem ---- Safety: housing inventory sessions/leases are owned by live writers.
rem ---- --release-offline only runs after world.exe, eqlaunch.exe and every
rem ---- zone.exe have exited. eqlaunch.exe MUST die before zone.exe: while the
rem ---- zone supervisor is alive it respawns zone.exe as fast as we kill it.
set "BIN=%~dp0Release-NMS-Server\Build\bin\Release"
set "RECOVERY_EXE=%BIN%\housing_recovery.exe"
set "AUDIT_LOG=%BIN%\logs\housing_inventory_audit.log"
set "RC=0"

echo  [1/6] Stopping zone launcher eqlaunch.exe (first, so it cannot respawn zones) ...
call :stop_image eqlaunch.exe
call :wait_absent eqlaunch.exe 10
if errorlevel 1 echo        WARNING: eqlaunch.exe is still present after 10 seconds; continuing.

echo  [2/6] Stopping zone processes zone.exe ...
call :stop_image zone.exe

echo  [3/6] Stopping queryserv.exe ...
call :stop_image queryserv.exe

echo  [4/6] Stopping ucs.exe ...
call :stop_image ucs.exe

echo  [5/6] Stopping world.exe ...
call :stop_image world.exe

echo  [6/6] Stopping loginserver.exe ...
call :stop_image loginserver.exe

echo.
echo  Waiting for server processes to exit ...
call :wait_all_gone
if not errorlevel 1 goto :all_gone

echo.
echo ERROR: Server processes are STILL RUNNING after the stop attempt:
call :list_running
echo.
echo        Offline housing inventory recovery was NOT run. Releasing stale
echo        inventory rows requires world.exe, eqlaunch.exe and zone.exe to be
echo        completely gone. Fix the process error above, for example run this
echo        script as Administrator, then run stop-servers.bat again.
echo        Audit log: %AUDIT_LOG%
set "RC=1"
goto :cleanup

:all_gone
echo   Verified: world.exe, eqlaunch.exe and zone.exe are gone.
echo.
echo  Running offline housing inventory recovery ...
echo    working directory: %BIN%
echo    audit log        : %AUDIT_LOG%
if exist "%RECOVERY_EXE%" goto :run_recovery
echo.
echo ERROR: Housing recovery helper not found: %RECOVERY_EXE%
echo        Offline recovery did NOT run; stale inventory sessions/leases may
echo        still block logins. Rebuild the server binaries so housing_recovery.exe
echo        exists, then run stop-servers.bat again.
echo        Audit log: %AUDIT_LOG%
set "RC=1"
goto :cleanup

:run_recovery
pushd "%BIN%"
if errorlevel 1 (
    echo ERROR: Could not enter %BIN%; offline recovery did NOT run.
    echo        Audit log: %AUDIT_LOG%
    set "RC=1"
    goto :cleanup
)
"%RECOVERY_EXE%" --release-offline
set "RC=%ERRORLEVEL%"
popd
if "%RC%"=="0" goto :recovery_ok

echo.
echo ERROR: housing_recovery.exe --release-offline failed with exit code %RC%.
echo        Cleanup was refused or did not complete, so stale housing inventory
echo        state may still block logins. Do not start the server until this
echo        check succeeds; resolve the blocker shown above or in the audit log,
echo        then run stop-servers.bat again.
echo        Audit log: %AUDIT_LOG%
goto :cleanup

:recovery_ok
echo.
echo   Housing inventory offline recovery OK: clean, or stale rows released.
goto :cleanup

:cleanup
echo.
if not "%RC%"=="0" goto :failed
echo ==============================================
echo   Server processes stopped; housing inventory clean.
echo ==============================================
echo   Audit log: %AUDIT_LOG%
echo.
endlocal & exit /b 0

:failed
echo ==============================================
echo   STOP FAILED - see messages above.
echo ==============================================
echo   Do not start the server until stop-servers.bat succeeds.
echo   Audit log: %AUDIT_LOG%
echo.
endlocal & exit /b %RC%

rem ======================================================================
rem  Subroutines
rem ======================================================================

:image_running
rem Return 0 when the image is running, 1 when it is not.
"%SystemRoot%\System32\tasklist.exe" /FI "IMAGENAME eq %~1" /NH | "%SystemRoot%\System32\findstr.exe" /I /B /C:"%~1" >nul
exit /b %ERRORLEVEL%

:stop_image
rem Stop every process with this image name. Check first so a benign "not found"
rem is not reported as an error; taskkill output, including access-denied errors,
rem is deliberately left visible. The wait/verify step decides success.
set "IMG=%~1"
call :image_running "%IMG%"
if errorlevel 1 (
    echo        %IMG% is not running.
    exit /b 0
)
echo        taskkill /F /IM %IMG%
"%SystemRoot%\System32\taskkill.exe" /F /IM "%IMG%"
if errorlevel 1 echo        WARNING: taskkill reported an error for %IMG%; verifying below.
exit /b 0

:wait_absent
set "WAIT_IMG=%~1"
set "WAIT_MAX=%~2"
set /a WAIT_COUNT=0
:wait_absent_loop
call :image_running "%WAIT_IMG%"
if errorlevel 1 exit /b 0
if %WAIT_COUNT% GEQ %WAIT_MAX% exit /b 1
set /a WAIT_COUNT+=1
"%SystemRoot%\System32\ping.exe" -n 2 127.0.0.1 >nul
goto :wait_absent_loop

:any_running
rem Return 0 if any server image is still running, 1 if all are gone.
set "STILL="
for %%P in (world.exe eqlaunch.exe zone.exe loginserver.exe ucs.exe queryserv.exe) do (
    call :image_running "%%P"
    if not errorlevel 1 set "STILL=%%P"
)
if defined STILL exit /b 0
exit /b 1

:wait_all_gone
rem Bounded poll: at most ~40 seconds, 40 x a one-second ping sleep.
set /a WAIT_COUNT=0
:wait_all_loop
call :any_running
if errorlevel 1 exit /b 0
if %WAIT_COUNT% GEQ 40 exit /b 1
set /a WAIT_COUNT+=1
"%SystemRoot%\System32\ping.exe" -n 2 127.0.0.1 >nul
goto :wait_all_loop

:list_running
for %%P in (world.exe eqlaunch.exe zone.exe loginserver.exe ucs.exe queryserv.exe) do (
    call :image_running "%%P"
    if not errorlevel 1 echo        STILL RUNNING: %%P
)
exit /b 0
