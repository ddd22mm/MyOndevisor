param([ValidateSet('Setup','Export','Import','Verify','All')][string]$Task = 'All')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Paths.ps1')
$projectRoot = Split-Path $PSScriptRoot -Parent
$settings = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'TreeGenPipeline.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$cache = Join-Path $projectRoot 'Saved/TreeGenImport'
$upstream = Join-Path $cache ('ProcThreeTree-' + $settings.commit)
$archive = Join-Path $cache ('ProcThreeTree-' + $settings.commit.Substring(0,8) + '.zip')
$plugin = Join-Path $projectRoot 'Plugins/TreeGen'
function Assert-EditorClosed {
    $active = @(Get-SoullikeProjectProcesses -ProjectRoot (Get-SoullikeBuildRoot $projectRoot))
    if ($active.Count) { throw 'Save and close the soullike editor/game before importing trees. No process was terminated.' }
}
function Setup-TreeGen {
    New-Item -ItemType Directory -Path $cache -Force | Out-Null
    if (-not (Test-Path -LiteralPath $upstream)) {
        if (-not (Test-Path -LiteralPath $archive)) {
            Invoke-WebRequest -Uri ("https://codeload.github.com/SamG-Coder/ProcThreeTree/zip/" + $settings.commit) -OutFile $archive
        }
        if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne $settings.archiveSha256) { throw 'Pinned TreeGen source archive hash mismatch.' }
        Expand-Archive -LiteralPath $archive -DestinationPath $cache -Force
    }
    if (-not (Test-Path -LiteralPath $plugin)) {
        New-Item -ItemType Directory -Path (Split-Path $plugin -Parent) -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $upstream 'plugins/unreal/TreeGen') -Destination $plugin -Recurse
        Copy-Item -LiteralPath (Join-Path $upstream 'LICENSE') -Destination (Join-Path $plugin 'LICENSE')
    }
    $pin = Join-Path $plugin 'source-pin.json'
    if (Test-Path -LiteralPath $pin) {
        if ((Get-Content -LiteralPath $pin -Raw | ConvertFrom-Json).commit -ne $settings.commit) { throw 'Installed TreeGen plugin uses another source pin. Review migration first.' }
    } else {
        # Existing files must match the chosen upstream before taking ownership.
        $original = Join-Path $upstream 'plugins/unreal/TreeGen'
        Get-ChildItem -LiteralPath $original -Recurse -File | ForEach-Object {
            $relative = $_.FullName.Substring($original.Length + 1)
            $installed = Join-Path $plugin $relative
            if (-not (Test-Path -LiteralPath $installed) -or (Get-FileHash -LiteralPath $installed).Hash -ne (Get-FileHash -LiteralPath $_.FullName).Hash) { throw "Existing plugin differs from upstream: $relative" }
        }
        @{commit=$settings.commit;archiveSha256=$settings.archiveSha256} | ConvertTo-Json | Set-Content -LiteralPath $pin -Encoding UTF8
    }
    $packages = @()
    foreach ($dependency in $settings.dependencies.PSObject.Properties) {
        $installed = Join-Path $cache ("node_modules/" + $dependency.Name + '/package.json')
        if (-not (Test-Path -LiteralPath $installed) -or (Get-Content -LiteralPath $installed -Raw | ConvertFrom-Json).version -ne $dependency.Value) { $packages += ($dependency.Name + '@' + $dependency.Value) }
    }
    if ($packages.Count) {
        & npm.cmd install --prefix $cache --ignore-scripts --no-audit --no-fund --save-exact @packages
        if ($LASTEXITCODE -ne 0) { throw 'TreeGen dependency installation failed.' }
    }
}
if ($Task -in @('Setup','All')) { Assert-EditorClosed; Setup-TreeGen }
if ($Task -in @('Export','All')) {
    & node.exe (Join-Path $PSScriptRoot 'export_treegen.mjs')
    if ($LASTEXITCODE -ne 0) { throw 'TreeGen recipe export failed.' }
}
if ($Task -eq 'All') {
    & (Join-Path $PSScriptRoot 'Unreal.ps1') -Task Build
    if ($LASTEXITCODE -ne 0) { throw 'TreeGen native plugin build failed.' }
}
if ($Task -in @('Import','Verify','All')) {
    Assert-EditorClosed
    $projectAlias = Get-SoullikeBuildRoot $projectRoot
    if (-not (Test-Path -LiteralPath (Join-Path $projectAlias 'soullike.uproject'))) { throw 'Run the native Build task first to create the ASCII project alias.' }
    $engine = Get-SoullikeEngineRoot $projectRoot
    $stamp = Get-Date
    $mode = if ($Task -eq 'Verify') { 'verify' } else { 'import' }
    & (Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $projectAlias 'soullike.uproject') -unattended -nosplash -NullRHI "-ExecutePythonScript=$projectAlias/Scripts/import_treegen.py $mode" "-abslog=$projectAlias/Saved/TreeGenImport/Import.log"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $reportFile = Join-Path $cache 'ImportVerification.json'
    if (-not (Test-Path -LiteralPath $reportFile) -or (Get-Item -LiteralPath $reportFile).LastWriteTime -lt $stamp) { throw 'Fresh TreeGen import verification was not produced.' }
    $report = Get-Content -LiteralPath $reportFile -Raw | ConvertFrom-Json
    if (-not $report.ok) { throw $report.error }
    Write-Host "TreeGen pipeline passed: $($report.items.Count) species. Imported $($report.imported), reused $($report.reused)."
}
if ($Task -eq 'All') {
    & (Join-Path $PSScriptRoot 'Unreal.ps1') -Task Test
    if ($LASTEXITCODE -ne 0) { throw 'Native regression suite failed after vegetation import.' }
}
