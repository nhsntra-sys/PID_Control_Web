@echo off
rem Build + nap code cho ESP32. Huong dan: README.md muc 2
chcp 65001 >nul
title Nap code ESP32
cd /d "%~dp0"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not exist "%PY%" (
  echo Khong thay PlatformIO. Mo VS Code, cai PlatformIO IDE roi chay lai.
  pause
  exit /b 1
)
"%PY%" -X utf8 tools\nap_code.py %*
echo.
pause
