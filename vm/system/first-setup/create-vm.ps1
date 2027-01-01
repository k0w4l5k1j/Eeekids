# Creates the "EeePC-701" test VM in VirtualBox. Never changes or deletes an existing VM or disk.
$ErrorActionPreference = 'Stop'
$Sys    = Split-Path $PSScriptRoot       # the folder "system"
$Name   = 'EeePC-701'
$DiskMB = 14800          # slightly under a real 16 GB SD card, so the final image will fit
$Iso    = 'debian-12.14.0-i386-netinst.iso'
$Url    = 'https://cdimage.debian.org/cdimage/archive/12.14.0/i386/iso-cd'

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
function Get-File($From, $To) {
    & curl.exe -fL --retry 3 -o $To $From
    if ($LASTEXITCODE -ne 0) { throw "Download failed: $From" }
}

try {
    # 1. VirtualBox
    $VBox = Find-VBox
    if (-not $VBox) {
        Write-Host 'VirtualBox is not installed on this PC.'
        if ((Read-Host 'Install it now with winget? (y/n)') -notmatch '^[ysYS]') {
            throw 'Install VirtualBox from https://www.virtualbox.org/wiki/Downloads, then run this again.'
        }
        & winget install --exact --id Oracle.VirtualBox --source winget
        $VBox = Find-VBox
        if (-not $VBox) { throw 'VirtualBox still not found. Restart the PC if asked, then run this again.' }
    }
    $ver = "$(& $VBox --version | Select-Object -Last 1)"
    Write-Host "VirtualBox $ver"
    if ($ver -notmatch '^(\d+\.\d+)' -or [version]$Matches[1] -lt [version]'7.1') {
        throw 'VirtualBox 7.1 or newer is needed. Please update it, then run this again.'
    }
    if ((& $VBox list vms) -match "^`"$Name`"") { throw "The VM $Name already exists. Nothing was changed." }

    # 2. Debian installer, checked against Debian's published SHA-256
    $isoDir = Join-Path $Sys 'iso'
    New-Item -ItemType Directory -Force $isoDir | Out-Null
    $isoPath = Join-Path $isoDir $Iso
    $sums = Join-Path $isoDir 'SHA256SUMS'
    Get-File "$Url/SHA256SUMS" $sums
    $line = Get-Content $sums | Where-Object { $_ -match "\s$([regex]::Escape($Iso))$" }
    if (-not $line) { throw 'The checksum for the Debian installer was not found.' }
    $want = ("$line" -split '\s+')[0]
    if (-not (Test-Path $isoPath) -or (Get-FileHash $isoPath -Algorithm SHA256).Hash -ne $want) {
        Write-Host 'Downloading the Debian 12 32-bit installer...'
        Get-File "$Url/$Iso" $isoPath
        if ((Get-FileHash $isoPath -Algorithm SHA256).Hash -ne $want) { throw 'The download is damaged. Run this again.' }
    }
    Write-Host 'Debian installer: checksum OK'

    # 3. The VM
    Run-VBox createvm "--name=$Name" --platform-architecture=x86 --ostype=Debian12 --register
    $cfg = & $VBox showvminfo $Name --machinereadable | Where-Object { $_ -match '^CfgFile=' }
    $vmDir = Split-Path (($cfg -replace '^CfgFile="(.*)"$', '$1') -replace '\\\\', '\')
    $disk = Join-Path $vmDir "$Name.vdi"

    # Like the Eee PC 701: one 32-bit CPU without PAE, 2 GB RAM, BIOS boot
    Run-VBox modifyvm $Name --cpus=1 --memory=2048 --x86-pae=off --x86-long-mode=off --ioapic=on --rtc-use-utc=on --firmware=bios
    Run-VBox modifyvm $Name --graphicscontroller=vmsvga --vram=16 --mouse=ps2
    Run-VBox modifyvm $Name --audio-enabled=on --audio-driver=default --audio-controller=hda --audio-out=on
    Run-VBox modifyvm $Name --nic1=nat --boot1=disk --boot2=dvd --boot3=none --boot4=none
    Run-VBox setextradata $Name CustomVideoMode1 800x480x32

    Run-VBox createmedium disk "--filename=$disk" "--size=$DiskMB" --format=VDI
    Run-VBox storagectl $Name --name=SATA --add=sata --controller=IntelAhci --portcount=2
    Run-VBox storageattach $Name --storagectl=SATA --port=0 --device=0 --type=hdd "--medium=$disk"
    Run-VBox storageattach $Name --storagectl=SATA --port=1 --device=0 --type=dvddrive "--medium=$isoPath"

    Write-Host "`nDone. Open VirtualBox and start $Name to reach the Debian installer." -ForegroundColor Green
} catch {
    Write-Host "`nSTOPPED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
