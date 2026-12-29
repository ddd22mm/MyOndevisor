param([ValidateSet('Build','Generate','Editor','Play','CreateMap','RoyalMap','RoyalTest','PauseTest','Test','Smoke','Trees','Codex')][string]$Task = 'Build')
$ErrorActionPreference = 'Stop'
$core = Join-Path $env:LOCALAPPDATA 'Programs\herdr-core\hc.exe'
if (-not (Test-Path -LiteralPath $core)) { throw 'Herdr Core (hc.exe) is not installed at the expected location.' }
$projectRoot = Split-Path $PSScriptRoot -Parent
$workspace = $projectRoot
$terminal = 'soullike-' + $Task.ToLowerInvariant() + '-' + (Get-Date -Format 'HHmmss')
if ($Task -eq 'Codex') {
    $codex = (Get-Command codex -ErrorAction Stop).Source
    $helpText = & $codex --help | Out-String
    if ($helpText -notmatch '--no-daemon') { throw 'Installed Codex does not advertise --no-daemon. Update Codex before launching an agent inside Herdr.' }
    & $core run --bg --no-notify --no-parent --keep --name $terminal --cwd $workspace --label project=soullike --label role=developer -- $codex --no-daemon
} elseif ($Task -eq 'Trees') {
    & $core run --bg --no-notify --no-parent --keep --name $terminal --cwd $workspace --label project=soullike --label task=Trees -- powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'Vegetation.ps1') -Task All
} else {
    & $core run --bg --no-notify --no-parent --keep --name $terminal --cwd $workspace --label project=soullike --label "task=$Task" -- powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'Unreal.ps1') -Task $Task
}
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Herdr terminal: $terminal"
Write-Host "Inspect: hc read $terminal --lines 80"
Write-Host "Wait:    hc wait $terminal --timeout 60"
