@echo off
call "%~dp0Release-NMS-Server\build-windows.bat" --build --no-pause
exit /b %ERRORLEVEL%
