param(
    [ValidateSet('Build','Generate','Editor','Play','CreateMap','RoyalMap','RoyalTest','PauseTest','Test','Smoke')][string]$Task = 'Build',
    [string]$EngineRoot = $env:SOULLIKE_UE_ROOT
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Paths.ps1')
$projectRoot = Get-SoullikeBuildRoot (Split-Path $PSScriptRoot -Parent)
$project = Join-Path $projectRoot 'soullike.uproject'
$EngineRoot = Get-SoullikeEngineRoot -ProjectRoot $projectRoot -Override $EngineRoot
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$commandlet = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (-not (Test-Path -LiteralPath $editor)) { throw 'Set SOULLIKE_UE_ROOT to the Unreal Engine installation directory.' }
if ($Task -in @('Build','Play')) {
    $projectEditors = @(Get-SoullikeProjectProcesses -ProjectRoot $projectRoot)
    if ($Task -eq 'Play') {
        $runningGame = @($projectEditors | Where-Object { $_.CommandLine -match '(?:^|\s)-game(?:\s|$)' })
        if ($runningGame.Count -gt 0) {
            $game = Get-Process -Id $runningGame[0].ProcessId -ErrorAction Stop
            if ($game.MainWindowHandle -eq 0) { try { $null=$game.WaitForInputIdle(10000); $game.Refresh() } catch {} }
            Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class SoullikeLauncherWindow {
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr handle, int command);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr handle);
}
'@
            if ($game.MainWindowHandle -ne 0) {
                [SoullikeLauncherWindow]::ShowWindow($game.MainWindowHandle,9) | Out-Null
                [SoullikeLauncherWindow]::SetForegroundWindow($game.MainWindowHandle) | Out-Null
            }
            Write-Host "Game is already running (PID $($game.Id)). Reusing its window; no duplicate process or rebuild."
            exit 0
        }
    }
}
if ($Task -eq 'Build') {
    if ($projectEditors.Count -gt 0) {
        throw 'Close this project in Unreal Editor / the running game before a full C++ build, then launch again. No process was terminated.'
    }
}
switch ($Task) {
    'Build' { & (Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat') soullikeEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -NoUBA -NoUBALocal; exit $LASTEXITCODE }
    'Generate' { & (Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat') -ProjectFiles "-Project=$project" -Game -Engine; exit $LASTEXITCODE }
    'Editor' {
        $process = Start-Process -FilePath $editor -ArgumentList ('"' + $project + '"') -Wait -PassThru -WindowStyle Normal
        exit $process.ExitCode
    }
    'Play' {
        if ($projectEditors.Count -gt 0) {
            if (@($projectEditors | Where-Object { $_.Name -eq 'UnrealEditor-Cmd.exe' }).Count -gt 0) { throw 'An import or verification task is running for this project. Wait for it to finish, then launch again.' }
            $module = Join-Path $projectRoot 'Binaries/Win64/UnrealEditor-Soullike.dll'
            if (-not (Test-Path -LiteralPath $module)) { throw 'The editor is open and the native game module is missing. Save and close the editor, then launch again to build.' }
            $binaryTime = (Get-Item -LiteralPath $module).LastWriteTimeUtc
            $newCode = @(Get-ChildItem -LiteralPath (Join-Path $projectRoot 'Source') -Recurse -File | Where-Object { $_.Extension -in @('.h','.cpp','.cs') -and $_.LastWriteTimeUtc -gt $binaryTime })
            if ($newCode.Count) { throw 'C++ changes need a full build. Save and close the open editor, then launch again. Your editor work was left intact.' }
            Write-Host 'Editor remains open. Launching the compiled game with saved assets.'
        } else {
            Write-Host 'Building the native boss encounter before starting the game...'
            & (Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat') soullikeEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -NoUBA -NoUBALocal
            if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        }
        $playOutput = Join-Path $projectRoot 'Saved\CppSetup'
        New-Item -ItemType Directory -Path $playOutput -Force | Out-Null
        $playMap = if (Test-Path -LiteralPath (Join-Path $projectRoot 'Content/RoyalTomb/L_RoyalTomb.umap')) { '/Game/RoyalTomb/L_RoyalTomb' } else { '/Game/CppDemo/L_CPPDemo' }
        Write-Host "Build passed. Launching $playMap in a playable window."
        $arguments = @(('"' + $project + '"'), $playMap, '-game', '-nosplash', ('-abslog="' + (Join-Path $playOutput 'Play.log') + '"'))
        $preferencesPath = Join-Path $projectRoot 'Saved/Config/WindowsEditor/GameUserSettings.ini'
        $savedPreferences = if (Test-Path -LiteralPath $preferencesPath) { (Get-Content -LiteralPath $preferencesPath -Raw) -match 'bHasSavedPreferences=True' } else { $false }
        if (-not $savedPreferences) { $arguments += @('-windowed','-ResX=1600','-ResY=900') }
        $process = Start-Process -FilePath $editor -ArgumentList $arguments -WorkingDirectory $projectRoot -WindowStyle Normal -Wait -PassThru
        exit $process.ExitCode
    }
    'RoyalMap' {
        $stamp = Get-Date
        & $commandlet $project '-run=pythonscript' "-script=$projectRoot\Scripts\create_royal_tomb.py" -unattended -nosplash -AllowCommandletRendering -RenderOffscreen "-abslog=$projectRoot\Saved\RoyalTomb\Creation.log"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        $result = Join-Path $projectRoot 'Saved\RoyalTomb\Creation.json'
        if (-not (Test-Path -LiteralPath $result) -or (Get-Item -LiteralPath $result).LastWriteTime -lt $stamp) { throw 'A fresh royal tomb creation report was not produced.' }
        $report = Get-Content -LiteralPath $result -Raw | ConvertFrom-Json
        if (-not $report.original_maps_preserved -or $report.pines -lt 100 -or $report.stone_instances -lt 100) { throw 'Royal tomb authoring did not satisfy the environment checks.' }
        Write-Host "Royal tomb map authored: $($report.pines) pines, $($report.stone_instances) stone instances."
    }
    'PauseTest' {
        $stamp = Get-Date
        & $commandlet $project -unattended -nosplash -RenderOffscreen -windowed -ResX=1600 -ResY=900 "-ExecutePythonScript=$projectRoot\Scripts\verify_pause_menu.py" "-abslog=$projectRoot\Saved\PauseMenu\Verification.log"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        $result = Join-Path $projectRoot 'Saved\PauseMenu\Verification.json'
        if (-not (Test-Path -LiteralPath $result) -or (Get-Item -LiteralPath $result).LastWriteTime -lt $stamp) { throw 'A fresh pause menu report was not produced.' }
        $report = Get-Content -LiteralPath $result -Raw | ConvertFrom-Json
        if (-not $report.ok) { throw $report.error }
        Write-Host "Pause menu checks passed: $($report.checks.Count)"
    }
    'RoyalTest' {
        $stamp = Get-Date
        & $commandlet $project -unattended -nosplash -RenderOffscreen -windowed -ResX=1600 -ResY=900 "-ExecutePythonScript=$projectRoot\Scripts\verify_royal_tomb.py" "-abslog=$projectRoot\Saved\RoyalTomb\Verification.log"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        $result = Join-Path $projectRoot 'Saved\RoyalTomb\Verification.json'
        if (-not (Test-Path -LiteralPath $result) -or (Get-Item -LiteralPath $result).LastWriteTime -lt $stamp) { throw 'A fresh royal tomb gameplay report was not produced.' }
        $report = Get-Content -LiteralPath $result -Raw | ConvertFrom-Json
        if (-not $report.ok) { throw $report.error }
        Write-Host "Royal tomb rendered gameplay checks passed: $($report.checks.Count)"
    }
    'CreateMap' {
        $stamp = Get-Date
        & $commandlet $project '-run=pythonscript' "-script=$projectRoot\Scripts\create_cpp_demo.py" -unattended -nosplash -NullRHI "-abslog=$projectRoot\Saved\CppSetup\CreateMap.log"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        $result = Join-Path $projectRoot 'Saved\CppSetup\MapVerification.json'
        if (-not (Test-Path -LiteralPath $result) -or (Get-Item -LiteralPath $result).LastWriteTime -lt $stamp) { throw 'Fresh map verification result was not produced.' }
        $report = Get-Content -LiteralPath $result -Raw | ConvertFrom-Json
        if ($report.game_mode -ne '/Script/Soullike.SoullikeDemoGameMode') { throw 'Map is not configured with the native game mode.' }
    }
    'Test' {
        $stamp = Get-Date
        & $commandlet $project /Game/CppDemo/L_CPPDemo -unattended -nosplash -NullRHI '-ExecCmds=Automation RunTests Soullike.Native' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$projectRoot\Saved\CppSetup\Automation" "-abslog=$projectRoot\Saved\CppSetup\Automation.log"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        $result = Join-Path $projectRoot 'Saved\CppSetup\Automation\index.json'
        if (-not (Test-Path -LiteralPath $result) -or (Get-Item -LiteralPath $result).LastWriteTime -lt $stamp) { throw 'Fresh native automation report was not produced.' }
        $report = Get-Content -LiteralPath $result -Raw | ConvertFrom-Json
        if ($report.failed -gt 0 -or $report.notRun -gt 0 -or $report.inProcess -gt 0 -or $report.succeeded -lt 13) { throw 'Native automation suite failed or did not complete.' }
        Write-Host "Native automation suites passed: $($report.succeeded)"
    }
    'Smoke' {
        $result = Join-Path $projectRoot 'Saved\CppSetup\PIEVerification.json'
        $stamp = Get-Date
        & $commandlet $project -unattended -nosplash -RenderOffscreen -windowed -ResX=1440 -ResY=900 "-ExecutePythonScript=$projectRoot\Scripts\verify_cpp_demo.py" "-abslog=$projectRoot\Saved\CppSetup\PIE.log"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        if (-not (Test-Path -LiteralPath $result) -or (Get-Item -LiteralPath $result).LastWriteTime -lt $stamp) { throw 'Fresh PIE verification result was not produced.' }
        $report = Get-Content -LiteralPath $result -Raw | ConvertFrom-Json
        if (-not $report.ok) { throw $report.error }
        Write-Host "Native PIE checks passed: $($report.checks.Count)"
    }
}
