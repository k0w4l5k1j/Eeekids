@echo off
if not exist "%USERPROFILE%\.ssh" mkdir "%USERPROFILE%\.ssh"
if not exist "%USERPROFILE%\.ssh\eeekids-update" ssh-keygen -q -t ed25519 -N "" -C eeekids-update -f "%USERPROFILE%\.ssh\eeekids-update"
copy /y "%USERPROFILE%\.ssh\eeekids-update.pub" "%~dp0base\update-key.pub" >nul
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0make-update.ps1"
pause
