# Installs the kid's base system in the EeePC-701 VM, restarts it and checks it. Safe to run again.
$ErrorActionPreference = 'Stop'
$Sys    = Split-Path $PSScriptRoot       # the folder "system"
$Name   = 'EeePC-701'
$CpuCap = 3              # measured: about the speed of the real Eee PC 701

function Find-VBox {
    $dirs = @($env:VBOX_MSI_INSTALL_PATH)
    $reg = Get-ItemProperty 'HKLM:\SOFTWARE\Oracle\VirtualBox' -ErrorAction SilentlyContinue
    if ($reg) { $dirs += $reg.InstallDir }
    if ($env:ProgramFiles) { $dirs += "$env:ProgramFiles\Oracle\VirtualBox" }
    foreach ($d in $dirs) {
        if ($d) {
            $p = Join-Path $d 'VBoxManage.exe'
            if (Test-Path $p) { return $p }
        }
    }
}
function Run-VBox {
    & $script:VBox @args
    if ($LASTEXITCODE -ne 0) { throw "VBoxManage failed: $($args -join ' ')" }
}
function Get-Info { & $script:VBox showvminfo $Name --machinereadable }
function Test-State($State) { [bool]((Get-Info) -match "^VMState=`"$State`"") }
function Wait-Ssh {
    Write-Host 'Waiting for Debian...'
    $end = (Get-Date).AddMinutes(5)
    while ((Get-Date) -lt $end) {
        $c = New-Object Net.Sockets.TcpClient
        try {
            $c.Connect('127.0.0.1', 2222)
            $s = $c.GetStream(); $s.ReadTimeout = 5000
            $b = New-Object byte[] 4
            if ($s.Read($b, 0, 4) -gt 0 -and [Text.Encoding]::ASCII.GetString($b).StartsWith('SSH')) { return }
        } catch { } finally { $c.Close() }
        Start-Sleep 2
    }
    throw 'Debian did not answer over SSH. In the VM, run: sudo apt install openssh-server   and then run this again.'
}
function Get-Remote($Script, $Shell) {
    $b64 = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes(($Script -replace "`r", '') + "`n"))
    "echo $b64 | base64 -d > /tmp/eee.sh && $Shell /tmp/eee.sh"
}
$Key     = Join-Path $Sys 'vm-key'
$Out     = Join-Path (Split-Path $Sys) 'logs\install-base'
$SshOpts = @('-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=NUL', '-o', 'LogLevel=ERROR')
$KeyOpts = $SshOpts + @('-o', 'BatchMode=yes', '-o', 'IdentitiesOnly=yes', '-i', $Key)
function Run-Root($Command) { & ssh.exe -p 2222 @KeyOpts root@127.0.0.1 $Command }

$VBox = $null
$fast = $false
try {
    if (-not (Test-Path "$Key.pub")) { throw 'The key file is missing. Start this with install-base.bat.' }
    $VBox = Find-VBox
    if (-not $VBox) { throw 'VirtualBox was not found.' }
    if (-not (Test-State 'running')) { Run-VBox startvm $Name --type gui }
    Wait-Ssh

    # 1. A key for this test VM, so the password is needed only the first time
    Run-Root 'true'
    if ($LASTEXITCODE -ne 0) {
        $User = Read-Host 'Debian username (press Enter for eeeadmin)'
        if (-not $User) { $User = 'eeeadmin' }
        $pub = (Get-Content "$Key.pub" -Raw).Trim()
        $add = "set -e`nmkdir -p -m 700 /root/.ssh`necho '$pub' > /root/.ssh/authorized_keys`nchmod 600 /root/.ssh/authorized_keys"
        Write-Host "`nType the Debian password when asked (twice). Nothing shows while you type."
        & ssh.exe -t -p 2222 @SshOpts "$User@127.0.0.1" (Get-Remote $add 'sudo bash')
        if ($LASTEXITCODE -ne 0) { throw 'Could not set up the key.' }
        Run-Root 'true'
        if ($LASTEXITCODE -ne 0) { throw 'The VM does not accept the key.' }
    }

    # 2. Install at full speed
    Run-VBox controlvm $Name cpuexecutioncap 100
    $fast = $true
    Run-Root 'rm -rf /root/eee-base'
    & scp.exe -r -P 2222 @KeyOpts (Join-Path $Sys 'base') 'root@127.0.0.1:/root/eee-base'
    if ($LASTEXITCODE -ne 0) { throw 'Could not copy the files into the VM.' }
    Run-Root 'bash /root/eee-base/install.sh'
    if ($LASTEXITCODE -ne 0) { throw 'The installation stopped. The lines above say why.' }

    # 3. Restart at Eee PC speed
    $boot = "$(Run-Root 'cat /proc/sys/kernel/random/boot_id')"
    Run-VBox controlvm $Name cpuexecutioncap $CpuCap
    $fast = $false
    Write-Host "`
Restarting the VM..."
    Run-Root 'systemd-run --quiet --on-active=2 systemctl poweroff'
    $end = (Get-Date).AddMinutes(3)
    while (-not (Test-State 'poweroff')) {
        if ((Get-Date) -gt $end) { throw 'The VM did not shut down.' }
        Start-Sleep 2
    }
    Start-Sleep 3
    Run-VBox modifyvm $Name --usb-xhci=on "--cpu-execution-cap=$CpuCap"      # USB, to try a stick in the VM
    # the parents' page, on this PC at http://localhost:8701 (8080 is often taken by other programs)
    $info = Get-Info
    if (-not ($info -match '"parents,tcp,127.0.0.1,8701,')) {
        if ($info -match '"parents,tcp,') { Run-VBox modifyvm $Name --natpf1 delete parents }
        Run-VBox modifyvm $Name --natpf1 'parents,tcp,127.0.0.1,8701,,80'
    }
    Run-VBox startvm $Name --type gui
    Wait-Ssh
    $end = (Get-Date).AddMinutes(5)
    do {
        if ((Get-Date) -gt $end) { throw 'The launcher did not start.' }
        Start-Sleep 5
        $now = "$(Run-Root 'pgrep -x launcher >/dev/null && cat /proc/sys/kernel/random/boot_id')"
    } while (-not $now -or $now -eq $boot)
    Start-Sleep 5
    Write-Host "`
Done. The launcher is on the VM's screen." -ForegroundColor Green
} catch {
    Write-Host "`
STOPPED: $($_.Exception.Message)" -ForegroundColor Red
    $failed = $true
} finally {
    # Always put the slow CPU back, and save what is needed to check the result
    if ($VBox) {
        if ($fast) { & $VBox controlvm $Name cpuexecutioncap $CpuCap }
        New-Item -ItemType Directory -Force $Out | Out-Null
        & $VBox controlvm $Name screenshotpng (Join-Path $Out 'screen.png')
        Run-Root 'tail -n 80 /var/lib/eee/session.log /var/lib/eee/x.log /var/lib/eee-parents/log; systemd-analyze; free -m; df -h /; ps -eo rss,comm --sort=-rss | head -15; amixer; journalctl -b -p warning --no-pager | tail -n 40' |
            Set-Content (Join-Path $Out 'log.txt')
    }
}
if ($failed) { exit 1 }
