# Makes a bootable test image (eeekids-test.img.gz) from the EeePC-701 VM. Safe to run again.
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

    Run-Root 'true'
    if ($LASTEXITCODE -ne 0) { throw 'The VM does not accept the key. Run install-base.bat first.' }

    Run-VBox controlvm $Name cpuexecutioncap 100
    $fast = $true
    Run-Root 'rm -rf /root/eee-base'
    & scp.exe -r -P 2222 @KeyOpts (Join-Path $PSScriptRoot 'base') 'root@127.0.0.1:/root/eee-base'
    if ($LASTEXITCODE -ne 0) { throw 'Could not copy the files into the VM.' }
    Run-Root 'bash /root/eee-base/image.sh /var/tmp/eee.img'
    if ($LASTEXITCODE -ne 0) { throw 'Making the image stopped. The lines above say why.' }
    Write-Host 'Compressing...'
    $want = "$(Run-Root 'gzip -1 -f /var/tmp/eee.img && sha256sum /var/tmp/eee.img.gz')".Split(' ')[0]
    if ($LASTEXITCODE -ne 0) { throw 'Compressing the image failed.' }
    Write-Host 'Copying the image to this PC...'
    $img = Join-Path $PSScriptRoot 'eeekids-test.img.gz'
    & scp.exe -P 2222 @KeyOpts 'root@127.0.0.1:/var/tmp/eee.img.gz' $img
    if ($LASTEXITCODE -ne 0) { throw 'Could not copy the image to this PC.' }
    if ((Get-FileHash $img -Algorithm SHA256).Hash -ne $want) { throw 'The copied image is damaged. Run this again.' }
    Run-Root 'rm -f /var/tmp/eee.img.gz'
    Write-Host "`nDone. The image is eeekids-test.img.gz in this folder." -ForegroundColor Green
} catch {
    Write-Host "`
STOPPED: $($_.Exception.Message)" -ForegroundColor Red
    $failed = $true
} finally {
    # Always put the slow CPU back
    if ($VBox) {
        if ($fast) { & $VBox controlvm $Name cpuexecutioncap $CpuCap }
    }
}
if ($failed) { exit 1 }
