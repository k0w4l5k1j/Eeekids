# Compiles EeeKids.cs (about 2 seconds) and opens its window. Started by EeeKids.bat.
$ErrorActionPreference = 'Stop'
$Root = Split-Path (Split-Path $PSScriptRoot)
try {
    Add-Type -AssemblyName System.Windows.Forms
    Add-Type -Path (Join-Path $PSScriptRoot 'EeeKids.cs') -ReferencedAssemblies System, System.Core, System.Drawing, System.Windows.Forms, System.Web.Extensions -IgnoreWarnings
    [EeeKids.Program]::Start($Root)
} catch {
    $logs = Join-Path $Root 'logs'
    New-Item -ItemType Directory -Force $logs | Out-Null
    "$(Get-Date -Format s)`r`n$($_ | Out-String)`r`n$($_.Exception | Out-String)" | Add-Content (Join-Path $logs 'start-error.txt')
    [void][Windows.Forms.MessageBox]::Show("EeeKids could not start. The reason is in logs\start-error.txt.`n`n$($_.Exception.Message)", 'EeeKids')
}
