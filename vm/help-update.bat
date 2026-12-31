@echo off
cd /d "%~dp0"
set VB="%ProgramFiles%\Oracle\VirtualBox\VBoxManage.exe"
set SSH=ssh.exe -p 2222 -i vm-key -o StrictHostKeyChecking=no -o UserKnownHostsFile=NUL -o LogLevel=ERROR -o BatchMode=yes -o IdentitiesOnly=yes -o ConnectTimeout=60 -o ServerAliveInterval=5 -o ServerAliveCountMax=6 root@127.0.0.1
echo Giving the VM the full speed for a moment, so that it can answer the other window...
%VB% controlvm EeePC-701 cpuexecutioncap 100
echo Asking the VM what it says about the update (up to a minute)...
%SSH% "date; uptime; readlink /usr/local/lib/eee; cat /var/lib/eee-update/result /var/lib/eee-update/trial; tail -n 25 /var/lib/eee-update/log" > check\update-help.txt 2>&1
type check\update-help.txt
echo.
echo Leave this window open until the other one shows a green or a red line. Then
pause
%VB% controlvm EeePC-701 cpuexecutioncap 3
