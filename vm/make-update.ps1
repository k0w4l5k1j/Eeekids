# Makes an update package from the base folder, signs it on this PC and tries it in the VM. Nothing is uploaded.
$ErrorActionPreference = 'Stop'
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
$Key     = Join-Path $PSScriptRoot 'vm-key'
$SshOpts = @('-o', 'StrictHostKeyChecking=no', '-o', 'ConnectTimeout=10', '-o', 'ServerAliveInterval=5', '-o', 'ServerAliveCountMax=6', '-o', 'UserKnownHostsFile=NUL', '-o', 'LogLevel=ERROR')
$KeyOpts = $SshOpts + @('-o', 'BatchMode=yes', '-o', 'IdentitiesOnly=yes', '-i', $Key)
function Run-Root($Command) { & ssh.exe -p 2222 @KeyOpts root@127.0.0.1 $Command }

$SignKey = Join-Path $env:USERPROFILE '.ssh\eeekids-update'
$VBox = $null
$fast = $false
try {
    if (-not (Test-Path "$Key.pub")) { throw 'Run install-base.bat first.' }
    if (-not (Test-Path $SignKey)) { throw 'The signing key is missing. Start this with make-update.bat.' }
    $VBox = Find-VBox
    if (-not $VBox) { throw 'VirtualBox was not found.' }
    $NameFile = Join-Path $PSScriptRoot 'base\VERSION'
    $Old = if (Test-Path $NameFile) { (Get-Content $NameFile -Raw).Trim() } else { '0.1.0' }
    if ($Old -notmatch '^\d{1,4}\.\d{1,4}\.\d{1,4}$') { throw "base\VERSION should hold a number like 0.1.0, not '$Old'." }
    $o = [version]$Old
    $Small = "$($o.Major).$($o.Minor).$($o.Build + 1)"
    $Big = "$($o.Major).$($o.Minor + 1).0"
    Write-Host "The last version is $Old. Fixes make it $Small, something new makes it $Big."
    do {
        $New = (Read-Host "Number of this update (just Enter for $Small)").Trim()
        if (-not $New) { $New = $Small }
        $good = $New -match '^\d{1,4}\.\d{1,4}\.\d{1,4}$' -and [version]$New -gt $o
        if (-not $good) { Write-Host "Please write three numbers like $Big, higher than $Old." }
    } until ($good)
    $Notes = (Read-Host 'What is new in this update? (a few words, or just Enter)') -replace "['`"``$\\]", ' '
    if (-not (Test-State 'running')) { Run-VBox startvm $Name --type gui }
    Wait-Ssh
    Run-Root 'test -s /etc/eee/update-signers && test -L /usr/local/lib/eee'
    if ($LASTEXITCODE -ne 0) { throw 'The VM is not ready for updates yet. Run install-base.bat once, then this again.' }

    # 1. Build the package in the VM, at full speed
    Run-VBox controlvm $Name cpuexecutioncap 100
    $fast = $true
    Run-Root 'rm -rf /root/eee-base /root/eee-site'
    & scp.exe -r -P 2222 @KeyOpts (Join-Path $PSScriptRoot 'base') 'root@127.0.0.1:/root/eee-base'
    if ($LASTEXITCODE -ne 0) { throw 'Could not copy the files into the VM.' }
    $V = @(Run-Root "EEE_NAME=$New bash /root/eee-base/pack.sh /root/eee-site '$Notes'")[-1]
    if ($LASTEXITCODE -ne 0 -or $V -notmatch '^\d{12}$') { throw 'Making the package stopped. The lines above say why.' }

    # 2. Bring it here and sign it: the key never leaves this PC
    $Dir = Join-Path $PSScriptRoot "updates\$V"
    New-Item -ItemType Directory -Force $Dir | Out-Null
    & scp.exe -P 2222 @KeyOpts "root@127.0.0.1:/root/eee-site/*" $Dir
    if ($LASTEXITCODE -ne 0) { throw 'Could not copy the package to this PC.' }
    $Info = Get-Content (Join-Path $Dir 'latest.json') -Raw | ConvertFrom-Json
    if ((Get-FileHash (Join-Path $Dir $Info.file) -Algorithm SHA256).Hash -ne $Info.sha256) { throw 'The copied package is damaged. Run this again.' }
    & ssh-keygen.exe -Y sign -f $SignKey -n eeekids-update (Join-Path $Dir 'latest.json')
    if ($LASTEXITCODE -ne 0) { throw 'Could not sign the package.' }

    # 3. The VM takes it the same way as the Eee PC, only from its own disk
    & scp.exe -P 2222 @KeyOpts (Join-Path $Dir 'latest.json.sig') 'root@127.0.0.1:/root/eee-site/'
    if ($LASTEXITCODE -ne 0) { throw 'Could not copy the signature into the VM.' }
    $Said = "$(Run-Root 'echo file:///root/eee-site > /etc/eee/update-url; /usr/local/lib/eee/eee-update now')"
    if ($Said -notmatch '^ready') { throw "The VM did not accept the update: $Said" }
    Run-VBox controlvm $Name cpuexecutioncap $CpuCap
    $fast = $false
    Write-Host 'Restarting the VM with the update...'
    Run-Root 'rm -f /var/lib/eee-update/result; systemd-run --quiet --on-active=2 systemctl reboot'
    Start-Sleep 20
    $end = (Get-Date).AddMinutes(12)
    do {
        if ((Get-Date) -gt $end) { throw 'The VM did not say if the update works. Look at its screen.' }
        Start-Sleep 5
        $R = "$(Run-Root 'cat /var/lib/eee-update/result 2>/dev/null')"
    } while (-not $R)
    if ($R -ne "done $V") {
        Run-Root 'tail -n 20 /var/lib/eee-update/log'
        throw 'The update did not work, and the VM went back to the version before. Do not publish it.'
    }
    Set-Content (Join-Path $Dir 'works-in-vm.txt') (Get-Date -Format s)
    [IO.File]::WriteAllText($NameFile, "$New`n")          # the next update and the next image count from here
    Write-Host "`nDone. Version $New works in the VM. To send it to the Eee PC, run publish-update.bat." -ForegroundColor Green
} catch {
    Write-Host "`nSTOPPED: $($_.Exception.Message)" -ForegroundColor Red
    $failed = $true
} finally {
    if ($VBox -and $fast) { & $VBox controlvm $Name cpuexecutioncap $CpuCap }     # always put the slow CPU back
}
if ($failed) { exit 1 }
