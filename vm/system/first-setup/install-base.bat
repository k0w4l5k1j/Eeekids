@echo off
if not exist "%~dp0..\vm-key" ssh-keygen -q -t ed25519 -N "" -C eee-test-vm -f "%~dp0..\vm-key"
rem The key that signs updates stays in your Windows user folder. Only its public half goes into the Eee PC.
if not exist "%USERPROFILE%\.ssh" mkdir "%USERPROFILE%\.ssh"
if not exist "%USERPROFILE%\.ssh\eeekids-update" if exist "%~dp0..\base\update-key.pub" (echo The key that signs updates is missing in your .ssh folder. Put your copy back: a new one would not work with the Eee PC.& pause & exit /b 1)
if not exist "%USERPROFILE%\.ssh\eeekids-update" ssh-keygen -q -t ed25519 -N "" -C eeekids-update -f "%USERPROFILE%\.ssh\eeekids-update"
copy /y "%USERPROFILE%\.ssh\eeekids-update.pub" "%~dp0..\base\update-key.pub" >nul
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-base.ps1"
pause
