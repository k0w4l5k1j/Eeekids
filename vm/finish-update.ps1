# Finishes an update when make-update.bat stopped waiting: asks the VM if the newest package works there, and only then marks it as good.
$ErrorActionPreference = 'Stop'
$SshArgs = @('-p', '2222', '-i', (Join-Path $PSScriptRoot 'vm-key'), '-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=NUL', '-o', 'LogLevel=ERROR',
    '-o', 'BatchMode=yes', '-o', 'IdentitiesOnly=yes', '-o', 'ConnectTimeout=60', '-o', 'ServerAliveInterval=5', '-o', 'ServerAliveCountMax=6', 'root@127.0.0.1')
try {
    $Dir = Get-ChildItem (Join-Path $PSScriptRoot 'updates') -Directory | Where-Object { $_.Name -match '^\d{12}$' } | Sort-Object Name | Select-Object -Last 1
    if (-not $Dir) { throw 'There is no package. Run make-update.bat first.' }
    $V = $Dir.Name
    $Info = Get-Content (Join-Path $Dir.FullName 'latest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($Info.name -notmatch '^\d{1,4}\.\d{1,4}\.\d{1,4}$' -or "$($Info.version)" -ne $V) { throw 'latest.json does not fit this package.' }
    if (-not (Test-Path (Join-Path $Dir.FullName 'latest.json.sig'))) { throw 'The package is not signed. Run make-update.bat again.' }
    if ((Get-FileHash (Join-Path $Dir.FullName $Info.file) -Algorithm SHA256).Hash -ne $Info.sha256) { throw 'The package is damaged. Run make-update.bat again.' }
    Write-Host "Asking the VM about version $($Info.name) ($V), up to a minute..."
    $R = @(& ssh.exe @SshArgs 'cat /var/lib/eee-update/result; readlink /usr/local/lib/eee')
    if ($R.Count -ne 2 -or $R[0] -ne "done $V" -or $R[1] -ne "eee-versions/$V") { throw "The VM does not say that this version works. It said: $($R -join ' / ')" }
    Set-Content (Join-Path $Dir.FullName 'works-in-vm.txt') (Get-Date -Format s)
    [IO.File]::WriteAllText((Join-Path $PSScriptRoot 'base\VERSION'), "$($Info.name)`n")
    Write-Host "`nDone. Version $($Info.name) works in the VM. To send it to the Eee PC, run publish-update.bat." -ForegroundColor Green
} catch {
    Write-Host "`nSTOPPED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
