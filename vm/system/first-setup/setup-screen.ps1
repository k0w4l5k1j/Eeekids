# Gives the EeePC-701 VM an 800x480 screen and a slower CPU, then checks the result. Safe to run again.
$ErrorActionPreference = 'Stop'
$Sys    = Split-Path $PSScriptRoot       # the folder "system"
$Name   = 'EeePC-701'
$CpuCap = 3              # measured: about the speed of the real Eee PC 701

# Runs inside Debian, as root
$Guest = @'
set -e
sed -i -e '/^GRUB_GFXMODE=/d' -e '/^GRUB_GFXPAYLOAD_LINUX=/d' -e 's/^GRUB_CMDLINE_LINUX_DEFAULT=.*/GRUB_CMDLINE_LINUX_DEFAULT="quiet video=800x480"/' /etc/default/grub
printf 'GRUB_GFXMODE=800x480,auto\nGRUB_GFXPAYLOAD_LINUX=keep\n' >> /etc/default/grub
update-grub
systemd-run --quiet --on-active=3 systemctl poweroff
echo 'Debian is ready. Shutting down the VM...'
'@
# Runs inside Debian, as the normal user
$Check = @'
echo "SCREEN $(cat /sys/class/graphics/fb0/virtual_size)"
s=$(date +%s%N); i=0; while [ $i -lt 200000 ]; do i=$((i+1)); done; e=$(date +%s%N)
echo "SPEED $(( (e-s)/1000000 ))"
'@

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
# The VM is only reachable from this PC, and its key changes with every reinstall, so the key is not remembered
$SshOpts = @('-p', '2222', '-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=NUL', '-o', 'LogLevel=ERROR')

try {
    $VBox = Find-VBox
    if (-not $VBox) { throw 'VirtualBox was not found.' }
    if (-not ((& $VBox list vms) -match "^`"$Name`"")) { throw "The VM $Name was not found." }
    $User = Read-Host 'Debian username (press Enter for eeeadmin)'
    if (-not $User) { $User = 'eeeadmin' }

    # 1. A private door from this PC to the VM
    $running = Test-State 'running'
    if (-not ((Get-Info) -match '^Forwarding.*="ssh,')) {
        if ($running) { Run-VBox controlvm $Name natpf1 'ssh,tcp,127.0.0.1,2222,,22' }
        else { Run-VBox modifyvm $Name '--nat-pf1=ssh,tcp,127.0.0.1,2222,,22' }
    }
    if (-not $running) { Run-VBox startvm $Name --type gui }
    Wait-Ssh

    # 2. Screen settings inside Debian
    Write-Host "`nType the Debian password when asked (twice: login, then admin). Nothing shows while you type."
    & ssh.exe -t @SshOpts "$User@127.0.0.1" (Get-Remote $Guest 'sudo bash')
    if ($LASTEXITCODE -ne 0) { throw 'The step inside Debian failed. The message above says why.' }

    # 3. VM settings, which need the VM to be off
    $end = (Get-Date).AddMinutes(2)
    while (-not (Test-State 'poweroff')) {
        if ((Get-Date) -gt $end) { throw 'The VM did not shut down. Shut it down, then run this again.' }
        Start-Sleep 2
    }
    Start-Sleep 3
    Run-VBox modifyvm $Name --graphicscontroller=vboxvga --vram=16 "--cpu-execution-cap=$CpuCap"
    Run-VBox setextradata $Name CustomVideoMode1 800x480x32
    Run-VBox startvm $Name --type gui
    Wait-Ssh

    # 4. Check
    Write-Host "`nType the Debian password once more for the final check."
    $out = & ssh.exe @SshOpts "$User@127.0.0.1" (Get-Remote $Check 'bash')
    if ($LASTEXITCODE -ne 0) { throw 'The final check could not run.' }
    $out | Set-Content (Join-Path $Sys 'vm-check.txt')
    $out | Write-Host
    if ($out -contains 'SCREEN 800,480') { Write-Host "`nDone. The screen is 800x480." -ForegroundColor Green }
    else { throw 'The screen is not 800x480 yet. The result is saved in vm-check.txt.' }
} catch {
    Write-Host "`nSTOPPED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
