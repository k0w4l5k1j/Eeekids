# Uploads an update that already worked in the VM as a release on GitHub. The Eee PC finds it from there.
$ErrorActionPreference = 'Stop'
$Repo = 'k0w4l5k1j/eeekids'
try {
    $Gh = Get-Command gh.exe -ErrorAction SilentlyContinue
    if (-not $Gh) { throw 'GitHub''s program is missing. In a terminal run:  winget install GitHub.cli   then:  gh auth login   and start this again.' }
    & cmd.exe /c 'gh auth status >nul 2>&1'
    if ($LASTEXITCODE -ne 0) { throw 'You are not signed in to GitHub. In a terminal run:  gh auth login   and start this again.' }
    $Dir = Get-ChildItem (Join-Path $PSScriptRoot 'updates') -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^\d{12}$' -and (Test-Path (Join-Path $_.FullName 'works-in-vm.txt')) } | Sort-Object Name | Select-Object -Last 1
    if (-not $Dir) { throw 'There is no update that worked in the VM yet. Run make-update.bat first.' }
    $V = $Dir.Name
    $Info = Get-Content (Join-Path $Dir.FullName 'latest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $Files = @('latest.json', 'latest.json.sig', $Info.file) | ForEach-Object { Join-Path $Dir.FullName $_ }
    foreach ($f in $Files) { if (-not (Test-Path $f)) { throw "Missing file: $f" } }
    if ((Get-FileHash $Files[2] -Algorithm SHA256).Hash -ne $Info.sha256) { throw 'The package is damaged. Run make-update.bat again.' }
    Write-Host "Update $V, $([math]::Round($Info.size / 1MB, 1)) MB: $($Info.notes)"
    Write-Host "It becomes public at github.com/$Repo and the Eee PC installs it by itself."
    if ((Read-Host 'Type yes to publish it') -ne 'yes') { Write-Host 'Nothing was uploaded.'; exit 0 }
    $Notes = "$($Info.notes)"
    if (-not $Notes) { $Notes = 'Small changes.' }
    & gh.exe release create "v$V" @Files --repo $Repo --title "Update $V" --notes $Notes --latest
    if ($LASTEXITCODE -ne 0) { throw 'GitHub did not accept it. The lines above say why.' }
    Write-Host "`nDone. The Eee PC will find it within a day." -ForegroundColor Green
} catch {
    Write-Host "`nSTOPPED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
