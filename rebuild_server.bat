@echo off
REM Incremental build of the existing Build\ tree. --build-only skips the
REM configure step; the helper copies patch_RoF2.conf after a successful build.
call "%~dp0Release-NMS-Server\build-windows.bat" --build-only --no-pause
exit /b %ERRORLEVEL%
