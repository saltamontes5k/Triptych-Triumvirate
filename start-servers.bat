@echo off
setlocal EnableExtensions
title NMS Server - START ALL
echo ==============================================
echo   NMS Server - Starting all server processes
echo ==============================================
echo.

set "BIN=%~dp0Release-NMS-Server\Build\bin\Release"

if not exist "%BIN%\loginserver.exe" (
    echo ERROR: Could not find %BIN%
    echo Make sure you ran the build first.
    pause
    exit /b 1
)
rem ---- Refuse to double-start. A second ucs.exe cannot fail on its own: the chat
rem ---- port is bound with SO_REUSEADDR, so it starts, and then it and the live UCS
rem ---- evict each other from world's single UCS slot roughly 18 times a second.
rem ---- That floods every zone with UCS status changes (each one forces every client
rem ---- to re-handshake) and takes chat down until world is restarted.
rem ---- zone.exe is included too: leftover zones mean a live inventory writer (and a
rem ---- respawning eqlaunch) are still around, so a start here is never safe.
for %%P in (loginserver.exe world.exe ucs.exe queryserv.exe eqlaunch.exe zone.exe) do (
    "%SystemRoot%\System32\tasklist.exe" /FI "IMAGENAME eq %%P" /NH | "%SystemRoot%\System32\findstr.exe" /I /C:"%%P" >nul
    if not errorlevel 1 (
        echo ERROR: %%P is already running.
        echo        Run stop-servers.bat first, then start-servers.bat.
        pause
        exit /b 1
    )
)

rem ---- Housing inventory gate: clear stale sessions/leases BEFORE opening the
rem ---- server. A forced restart can leave rows owned by a dead writer; login then
rem ---- waits on "durable inventory writer teardown" forever. Run the helper with
rem ---- cwd=%BIN% (it calls LoadConfig(".")) and --release-offline. That mode is
rem ---- idempotent: exit 0 when clean or stale rows are safely released. It refuses
rem ---- (nonzero) if world/eqlaunch/zone is alive or any blocker is pending or
rem ---- uncertain -- so a failure must abort the start, not open the server on a
rem ---- known-dirty inventory state. Evidence is appended to the audit log.
set "HOUSING_RECOVERY=%BIN%\housing_recovery.exe"
set "HOUSING_AUDIT_LOG=%BIN%\logs\housing_inventory_audit.log"
if not exist "%HOUSING_RECOVERY%" (
    echo ERROR: Housing recovery helper not found: %HOUSING_RECOVERY%
    echo        Offline inventory recovery did NOT run; refusing to start servers.
    echo        Rebuild the server binaries, then run start-servers.bat again.
    echo        Audit log: %HOUSING_AUDIT_LOG%
    pause
    exit /b 1
)
pushd "%BIN%"
if errorlevel 1 (
    echo ERROR: Could not enter %BIN%; offline recovery did NOT run.
    echo        Refusing to start servers with unresolved housing inventory state.
    echo        Audit log: %HOUSING_AUDIT_LOG%
    pause
    exit /b 1
)
echo Running offline housing inventory recovery ...
"%HOUSING_RECOVERY%" --release-offline
set "HOUSING_RC=%ERRORLEVEL%"
popd
if not "%HOUSING_RC%"=="0" (
    echo.
    echo ERROR: housing_recovery.exe --release-offline failed with exit code %HOUSING_RC%.
    echo        Inventory blockers are unresolved or recovery refused to proceed;
    echo        see the output above. Refusing to start loginserver/world on a
    echo        known-dirty housing inventory state. Resolve the blocker reported
    echo        in the audit log, or run stop-servers.bat so all writers are stopped
    echo        first, then run start-servers.bat again.
    echo        Audit log: %HOUSING_AUDIT_LOG%
    pause
    exit /b %HOUSING_RC%
)
echo Housing inventory offline check OK.
echo.

rem ---- Stagger the boot. Two traps here, both silent:
rem ----   * a Unix timeout from MSYS/Git earlier on PATH rejects '/t', so the
rem ----     whole line does nothing and all five processes come up at once;
rem ----   * Windows timeout.exe itself refuses to run when stdin is redirected
rem ----     ("Input redirection is not supported") -- which is every non-interactive
rem ----     start: a scheduled task, a CI step, or an agent harness. It exits
rem ----     immediately, so the stagger is skipped exactly the same way.
rem ---- ping -n 4 is the sleep that works under both, with no PATH dependency.

rem ---- Perl runtime for quest scripting (REQUIRED: without this, all quests fail to load) ----
set "PERL_DIR=%~dp0Release-NMS-Server\perl\x64\perl"
if exist "%PERL_DIR%\bin\perl.exe" (
    set "PERL5LIB=%PERL_DIR%\site\lib;%PERL_DIR%\vendor\lib;%PERL_DIR%\lib"
    set "PATH=%PERL_DIR%\bin;%PATH%"
    echo Perl quest runtime found at %PERL_DIR%
) else (
    echo WARNING: Perl runtime not found at %PERL_DIR%
)

rem ---- MariaDB client tools for the manifest auto-updater (needs mysql/mysqldump on PATH) ----
set "MYSQL_BIN="
rem ---- mysqldump.exe is the binary the migration updater actually spawns for its
rem ---- pre-migration backup; mysql.exe alone is not enough. Under a non-interactive
rem ---- launch (task scheduler / WMI) the WARNING below is never seen, so a miss also
rem ---- writes logs\mariadb_tools_missing.txt. A stuck backup here hung the whole boot
rem ---- on 2026-11-21; the world-side updater now bounds and skips, but resolving the
rem ---- binary here keeps the backup path working.
if exist "%ProgramFiles%\MariaDB 12.3\bin\mysqldump.exe" set "MYSQL_BIN=%ProgramFiles%\MariaDB 12.3\bin"
if not defined MYSQL_BIN if exist "%ProgramFiles%\MariaDB 11.4\bin\mysqldump.exe" set "MYSQL_BIN=%ProgramFiles%\MariaDB 11.4\bin"
if not defined MYSQL_BIN if exist "%ProgramFiles%\MariaDB\bin\mysqldump.exe" set "MYSQL_BIN=%ProgramFiles%\MariaDB\bin"
if not defined MYSQL_BIN for /d %%D in ("%ProgramFiles%\MariaDB*") do (
    if not defined MYSQL_BIN if exist "%%D\bin\mysqldump.exe" set "MYSQL_BIN=%%D\bin"
)
if defined MYSQL_BIN (
    set "PATH=%MYSQL_BIN%;%PATH%"
    echo MariaDB client tools found at %MYSQL_BIN%
) else (
    echo WARNING: MariaDB client tools ^(mysqldump.exe^) not found - the migration
    echo WARNING: updater may stall or skip its pre-migration backup.
    echo WARNING: See logs\mariadb_tools_missing.txt
    > "%~dp0Release-NMS-Server\Build\bin\Release\logs\mariadb_tools_missing.txt" echo MariaDB client tools ^(mysqldump.exe^) were not found when start-servers.bat ran at %DATE% %TIME%. The migration updater may hang or skip its pre-migration backup. Install the MariaDB client tools or fix the MYSQL_BIN block in start-servers.bat.
)

rem ---- Each service gets its own window so you can watch it, and nothing is
rem ---- redirected: you see the live output including the boot-time failures that
rem ---- happen *before* a process opens its own log file.
rem ----
rem ---- Optional: to ALSO keep a copy of a console, wrap that one command in
rem ---- PowerShell Tee-Object (it prints and writes at the same time), e.g.
rem ----   start "NMS World" /D "%BIN%" powershell -NoProfile -Command "& { .\world.exe 2>&1 | Tee-Object -FilePath logs\world_console.log -Append }"
rem ---- Redirecting with `>> file 2>&1` instead will make the window print nothing.
echo [1/5] LoginServer  (5999/udp client login)  ...
start "NMS LoginServer" /D "%BIN%" loginserver.exe

"%SystemRoot%\System32\ping.exe" -n 4 127.0.0.1 >nul 2>&1

echo [2/5] World        (9000/udp clients, 9001/tcp zones) ...
start "NMS World" /D "%BIN%" world.exe

"%SystemRoot%\System32\ping.exe" -n 4 127.0.0.1 >nul 2>&1

echo [3/5] UCS          (chat/mail) ...
start "NMS UCS" /D "%BIN%" ucs.exe

echo [4/5] QueryServ    (search/log queries) ...
start "NMS QueryServ" /D "%BIN%" queryserv.exe

echo [5/5] EQLaunch 'peq'  (dynamic zone pool, 7000-7300/udp; pool size set in DB launcher table) ...
start "NMS Zone Launcher (peq)" /D "%BIN%" eqlaunch.exe peq

echo.
echo ==============================================
echo   All servers launched. Watch the new windows.
echo   Each server has its own console window.
echo ==============================================
echo.
echo   To stop everything, run:  stop-servers.bat
echo.
endlocal & exit /b 0
