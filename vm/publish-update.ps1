# Uploads an update that already worked in the VM as a release on GitHub. The Eee PC finds it from there.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Repo = 'k0w4l5k1j/eeekids'
try {
    # with GitHub's program when it works, otherwise through the browser
    $Gh = [bool](Get-Command gh.exe -ErrorAction SilentlyContinue)
    if ($Gh) { & cmd.exe /c 'gh auth status >nul 2>&1'; $Gh = $LASTEXITCODE -eq 0 }
    $Dir = Get-ChildItem (Join-Path $PSScriptRoot 'updates') -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^\d{12}$' -and (Test-Path (Join-Path $_.FullName 'works-in-vm.txt')) } | Sort-Object Name | Select-Object -Last 1
    if (-not $Dir) { throw 'There is no update that worked in the VM yet. Run make-update.bat first.' }
    $V = $Dir.Name
    $Info = Get-Content (Join-Path $Dir.FullName 'latest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $Label = if ($Info.name) { $Info.name } else { $V }       # older updates have only the date number
    $Files = @('latest.json', 'latest.json.sig', $Info.file) | ForEach-Object { Join-Path $Dir.FullName $_ }
    foreach ($f in $Files) { if (-not (Test-Path $f)) { throw "Missing file: $f" } }
    if ((Get-FileHash $Files[2] -Algorithm SHA256).Hash -ne $Info.sha256) { throw 'The package is damaged. Run make-update.bat again.' }
    Write-Host "Version $Label, $([math]::Round($Info.size / 1MB, 1)) MB: $($Info.notes)"
    Write-Host "It becomes public at github.com/$Repo and the Eee PC installs it by itself."
    if ((Read-Host 'Type yes to publish it') -ne 'yes') { Write-Host 'Nothing was uploaded.'; exit 0 }
    $Notes = "$($Info.notes)"
    if (-not $Notes) { $Notes = 'Small changes.' }
    if (-not $Gh) {
        $Up = Join-Path $Dir.FullName 'upload'
        New-Item -ItemType Directory -Force $Up | Out-Null
        Copy-Item $Files $Up -Force
        Start-Process explorer.exe "`"$Up`""
        Start-Process "https://github.com/$Repo/releases/new?tag=v$Label&title=EeeKids%20$Label&body=$([uri]::EscapeDataString($Notes))"
        Write-Host "`nGitHub's program is not signed in, so finish in the browser (sign in to GitHub if it asks):"
        Write-Host "1. Drag the 3 files from the folder that opened onto the box 'Attach binaries'."
        Write-Host "2. Wait until all 3 are listed. The tag must be v$Label. 'Set as the latest release' must be on, 'Set as a pre-release' off."
        Write-Host "3. Press the green button 'Publish release'."
    } else {
        & gh.exe release create "v$Label" @Files --repo $Repo --title "EeeKids $Label" --notes $Notes --latest
        if ($LASTEXITCODE -ne 0) { throw 'GitHub did not accept it. The lines above say why.' }
    }

    # Look with the eyes of the Eee PC: is this the update it would get?
    Write-Host "`nWaiting until the Eee PC can see version $Label (you can close this window if you stop here)..."
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    $end = (Get-Date).AddMinutes(20)
    $Seen = ''
    $Tmp = Join-Path ([IO.Path]::GetTempPath()) 'eeekids-check'
    $Good = 0
    do {
        Start-Sleep 5
        try {
            # all 3 files, 3 times in a row: right after publishing GitHub can still mix two releases
            $same = $true
            foreach ($f in $Files) {
                Invoke-WebRequest "https://github.com/$Repo/releases/latest/download/$(Split-Path $f -Leaf)" -UseBasicParsing -TimeoutSec 60 -OutFile $Tmp
                if ($f -eq $Files[0]) { $Seen = "$((Get-Content $Tmp -Raw | ConvertFrom-Json).version)" }
                if ((Get-FileHash $Tmp -Algorithm SHA256).Hash -ne (Get-FileHash $f -Algorithm SHA256).Hash) { $same = $false; break }
            }
            if ($same) { $Good++ } else { $Good = 0 }
        } catch { $Good = 0 }
    } while ($Good -lt 3 -and (Get-Date) -lt $end)
    Remove-Item $Tmp -ErrorAction SilentlyContinue
    if ($Good -lt 3) { throw "The Eee PC does not see the 3 files of this update yet (it sees $Seen). On the release page check that all 3 files are there and that it is marked 'Latest'." }
    Write-Host "`nDone. Version $Label is public, and the Eee PC will find it within a day.`nAll 3 files were downloaded again and are the same as here." -ForegroundColor Green
} catch {
    Write-Host "`nSTOPPED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
