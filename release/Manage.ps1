[CmdletBinding()]
param([string]$GameFolder,[switch]$Uninstall)
$ErrorActionPreference='Stop'
function Get-ContentHash([string]$path) {
    $stream=[IO.File]::OpenRead($path)
    $hash=[Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-','') }
    finally { $stream.Dispose(); $hash.Dispose() }
}

if (!$GameFolder) {
    $steam=(Get-ItemProperty 'HKCU:\Software\Valve\Steam' -Name SteamPath -ErrorAction SilentlyContinue).SteamPath
    if ($steam) {
        $libraries=@($steam)
        $list=Join-Path $steam 'steamapps\libraryfolders.vdf'
        if (Test-Path -LiteralPath $list) {
            foreach ($line in Get-Content -LiteralPath $list -Encoding UTF8) {
                if ($line -match '^\s*"path"\s+"([^"]+)"') { $libraries+=$Matches[1].Replace('\\','\') }
            }
        }
        foreach ($lib in ($libraries|Select-Object -Unique)) {
            $candidate=Join-Path $lib 'steamapps\common\TEKKEN 7'
            if (Test-Path -LiteralPath (Join-Path $candidate 'TEKKEN 7.exe') -PathType Leaf) {
                $GameFolder=$candidate
                break
            }
        }
    }
    if ($GameFolder) { Write-Host "Steam found Tekken 7 in $GameFolder" }
    else { $GameFolder=(Read-Host 'Enter the folder containing TEKKEN 7.exe').Trim().Trim('"') }
}
if (!$GameFolder) { throw 'No game folder provided.' }
$root=(Get-Item -LiteralPath $GameFolder).FullName
$marker=Join-Path $root 'Tekken7Access\DevilsResonance-standalone.json'
$items=@(& (Join-Path $PSScriptRoot 'files\Prepare.ps1') -gameFolder $root -modFolder $PSScriptRoot -Standalone -Uninstall:$Uninstall)
if ($items.Count -ne 43) { throw 'Unexpected payload.' }
if ($Uninstall) {
    if (!(Test-Path -LiteralPath $marker -PathType Leaf)) { throw 'No standalone installation recorded. For an Amethyst install use the manager to uninstall.' }
    $receipt=Get-Content -LiteralPath $marker -Raw -Encoding UTF8|ConvertFrom-Json
    if ($receipt.version -ne '0.4.5' -or !$receipt.files) { throw 'Use the uninstaller for your installed version.' }
    $owned=@($items | Where-Object { $receipt.files -contains $_.Name })
    if ($owned.Count -ne @($receipt.files).Count) { throw 'Installation record does not match this package.' }
    foreach ($item in $owned) {
        if ($item.Existing -and $item.Existing -ne $item.Hash) { throw "File changed since installation. Preserving $($item.Name)." }
    }
    foreach ($item in ($owned|Sort-Object { $_.Name -notlike '*/dinput8.dll' })) {
        if ($item.Existing -and (Get-ContentHash $item.Destination) -eq $item.Hash) {
            Remove-Item -LiteralPath $item.Destination
        }
    }
    Remove-Item -LiteralPath $marker
    Write-Host "Devil's Resonance removed. Settings and saves were preserved."
    return
}
if (Test-Path -LiteralPath $marker) {
    if ($items.Where({!$_.Existing}).Count) { throw 'Installation incomplete. Run Uninstall.cmd before reinstalling.' }
    Write-Host "Devil's Resonance 0.4.5 is already installed."
    return
}
if ($items.Where({$_.Existing}).Count) {
    throw 'A manual or manager installation already exists. Remove it using the original installation method before switching.'
}
$written=[Collections.Generic.List[object]]::new()
try {
    foreach ($item in ($items|Sort-Object { $_.Name -like '*/dinput8.dll' })) {
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($item.Destination))
        [IO.File]::Copy($item.Source,$item.Destination,$false)
        $written.Add($item)
        if ((Get-ContentHash $item.Destination) -ne $item.Hash) { throw "Verification failed at $($item.Name)" }
    }
    [ordered]@{version='0.4.5';files=@($written|ForEach-Object Name)} | ConvertTo-Json | Out-File -LiteralPath $marker -Encoding UTF8 -NoClobber
} catch {
    foreach ($item in $written) {
        if ([IO.File]::Exists($item.Destination) -and (Get-ContentHash $item.Destination) -eq $item.Hash) {
            Remove-Item -LiteralPath $item.Destination
        }
    }
    throw
}
Write-Host "Devil's Resonance 0.4.5 Beta installed. Start your screen reader and launch Tekken 7 through Steam."
