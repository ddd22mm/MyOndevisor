param([switch]$WithoutHerdr)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Paths.ps1')
$core = Join-Path $env:LOCALAPPDATA 'Programs/herdr-core/hc.exe'
$projectRoot = Get-SoullikeBuildRoot (Split-Path $PSScriptRoot -Parent)
$name = 'soullike-play-' + (Get-Date -Format 'HHmmssfff')
try {
    $useHerdr = -not $WithoutHerdr -and (Test-Path -LiteralPath $core)
    $runner = $null
    if ($useHerdr) {
        $reply = & $core run --bg --no-notify --no-parent --keep --name $name --cwd $projectRoot --label project=soullike --label task=Play -- powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'Unreal.ps1') -Task Play
        if ($LASTEXITCODE -ne 0) { throw 'Herdr could not start the game task.' }
        $job = $reply | Where-Object { $_ -match '^\{' } | Select-Object -Last 1 | ConvertFrom-Json
        if (-not $job.address) { throw "Herdr did not return a task address: $reply" }
        $progress = "Herdr $name ($($job.address))"
    } else {
        $logs = Join-Path $projectRoot 'Saved/Startup'
        New-Item -ItemType Directory -Path $logs -Force | Out-Null
        $arguments = '-NoProfile -ExecutionPolicy Bypass -File "' + (Join-Path $PSScriptRoot 'Unreal.ps1') + '" -Task Play'
        $runner = Start-Process powershell.exe -ArgumentList $arguments -WorkingDirectory $projectRoot -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $logs 'Startup.log') -RedirectStandardError (Join-Path $logs 'Startup-errors.log')
        $progress = $logs
    }
    Write-Host "Starting game. Build and engine logs: $progress."
    $deadline = (Get-Date).AddMinutes(15)
    while ((Get-Date) -lt $deadline) {
        $games = @(Get-SoullikeProjectProcesses $projectRoot | Where-Object { $_.Name -eq 'UnrealEditor.exe' -and $_.CommandLine -match '(?:^|\s)-game(?:\s|$)' })
        foreach ($entry in $games) {
            $game = Get-Process -Id $entry.ProcessId -ErrorAction SilentlyContinue
            if ($game -and $game.MainWindowHandle -ne 0 -and $game.Responding -and $game.MainWindowTitle -like 'soullike*') {
                Write-Host "Game window ready (PID $($game.Id)). Logs: $progress."
                exit 0
            }
        }
        $exitCode = $null
        if ($useHerdr) {
            $state = & $core get $job.address | ConvertFrom-Json
            $exitCode = $state.exit_code
        } else {
            $runner.Refresh()
            if ($runner.HasExited) { $exitCode = $runner.ExitCode }
        }
        if ($null -ne $exitCode) {
            if ($exitCode -ne 0) { throw "Game startup failed (exit $exitCode). Logs: $progress" }
            if ($games.Count -eq 0) { throw "The game closed before its window became ready. Logs: $progress" }
        }
        Start-Sleep -Milliseconds 1000
    }
    throw "Game startup is still pending. Logs: $progress. No process was terminated."
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
