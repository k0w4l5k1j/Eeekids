@echo off
if not exist "%~dp0vm-key" ssh-keygen -q -t ed25519 -N "" -C eee-test-vm -f "%~dp0vm-key"
rem The key that signs updates stays in your Windows user folder. Only its public half goes into the Eee PC.
if not exist "%USERPROFILE%\.ssh" mkdir "%USERPROFILE%\.ssh"
if not exist "%USERPROFILE%\.ssh\eeekids-update" ssh-keygen -q -t ed25519 -N "" -C eeekids-update -f "%USERPROFILE%\.ssh\eeekids-update"
copy /y "%USERPROFILE%\.ssh\eeekids-update.pub" "%~dp0base\update-key.pub" >nul
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-base.ps1"
pause
