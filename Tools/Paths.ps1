function Get-SoullikeBuildRoot {
    param([Parameter(Mandatory)][string]$ProjectRoot)
    $resolved = [IO.Path]::GetFullPath($ProjectRoot).TrimEnd('\','/')
    if ($resolved -notmatch '[^\x00-\x7F]') { return $resolved }
    $parent = Join-Path $env:USERPROFILE 'UnrealProjects'
    $aliasPath = Join-Path $parent 'SoullikeDev'
    if (Test-Path -LiteralPath $aliasPath) {
        $existing = Get-Item -LiteralPath $aliasPath
        if ($existing.LinkType -eq 'Junction' -and [IO.Path]::GetFullPath([string]$existing.Target).TrimEnd('\','/') -eq $resolved) { return $aliasPath }
        $hash = [Security.Cryptography.SHA256]::Create()
        try { $suffix = ([BitConverter]::ToString($hash.ComputeHash([Text.Encoding]::UTF8.GetBytes($resolved.ToLowerInvariant())))).Replace('-','').Substring(0,10).ToLowerInvariant() } finally { $hash.Dispose() }
        $aliasPath = Join-Path $parent ('SoullikeDev-' + $suffix)
    }
    if (-not (Test-Path -LiteralPath $aliasPath)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
        New-Item -ItemType Junction -Path $aliasPath -Target $resolved | Out-Null
    }
    $alias = Get-Item -LiteralPath $aliasPath
    if ($alias.LinkType -ne 'Junction' -or [IO.Path]::GetFullPath([string]$alias.Target).TrimEnd('\','/') -ne $resolved) { throw "Build alias points elsewhere: $aliasPath" }
    return $aliasPath
}

function Get-SoullikeEngineRoot {
    param([Parameter(Mandatory)][string]$ProjectRoot,[string]$Override=$env:SOULLIKE_UE_ROOT)
    $version = (Get-Content -LiteralPath (Join-Path $ProjectRoot 'soullike.uproject') -Raw | ConvertFrom-Json).EngineAssociation
    $candidates = @()
    if ($Override) { $candidates += $Override }
    $registry = Get-ItemProperty -LiteralPath "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -ErrorAction SilentlyContinue
    if ($registry.InstalledDirectory) { $candidates += $registry.InstalledDirectory }
    $manifest = Join-Path $env:ProgramData 'Epic/UnrealEngineLauncher/LauncherInstalled.dat'
    if (Test-Path -LiteralPath $manifest) {
        $candidates += @((Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).InstallationList | Where-Object {$_.AppName -eq "UE_$version"} | ForEach-Object {$_.InstallLocation})
    }
    $candidates += @( (Join-Path $env:USERPROFILE "Epic Games/UE_$version"), (Join-Path $env:ProgramFiles "Epic Games/UE_$version") )
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath (Join-Path $candidate 'Engine/Binaries/Win64/UnrealEditor.exe')) { return $candidate }
    }
    throw "Unreal Engine $version was not found. Install it with the C++ toolchain, or set SOULLIKE_UE_ROOT to its installation folder."
}

function Get-SoullikeProjectProcesses {
    param([Parameter(Mandatory)][string]$ProjectRoot)
    $paths = @((Join-Path $ProjectRoot 'soullike.uproject'))
    $item = Get-Item -LiteralPath $ProjectRoot
    if ($item.LinkType -eq 'Junction') { $paths += Join-Path ([string]$item.Target) 'soullike.uproject' }
    Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe' OR Name = 'UnrealEditor-Cmd.exe'" | Where-Object {
        $command = $_.CommandLine
        @($paths | Where-Object {$command -match [regex]::Escape($_) -or $command.Replace('/','\') -match [regex]::Escape($_.Replace('/','\'))}).Count -gt 0
    }
}
