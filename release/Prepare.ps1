# Amethyst invokes this read-only check before copying files. Also used by Manage.ps1.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$gameFolder, [Parameter(Mandatory)][string]$modFolder,
      [switch]$Standalone, [switch]$Uninstall)

$ErrorActionPreference='Stop'
if (Get-Process -Name 'TekkenGame-Win64-Shipping','TEKKEN 7' -ErrorAction SilentlyContinue) {
    throw 'Close Tekken 7 before installing or removing the mod.'
}
$root=(Get-Item -LiteralPath $gameFolder -Force).FullName
$files=(Get-Item -LiteralPath (Join-Path $modFolder 'files')).FullName
if ($root -eq $files -or $root.StartsWith($files+'\',[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Extract setup outside the Tekken 7 directory.'
}
function Get-SafeFile([string]$base,[string]$rel) {
    if ($rel -match '[:\\]|^/|//|(^|/)\.{1,2}(/|$)' -or !$rel) { throw "Invalid path $rel" }
    $path=$base
    foreach ($part in $rel.Split('/')) {
        $path=Join-Path $path $part
        if ((Test-Path -LiteralPath $path) -and
            ((Get-Item -LiteralPath $path -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Linked path in installation $path"
        }
    }
    if (Test-Path -LiteralPath $path -PathType Container) { throw "Folder where a file was expected $path" }
    return $path
}
function Get-ContentHash([string]$path) {
    if (![IO.File]::Exists($path)) { return '' }
    $stream=[IO.File]::OpenRead($path)
    $hash=[Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-','') }
    finally { $stream.Dispose(); $hash.Dispose() }
}
$marker=Get-SafeFile $root 'Tekken7Access/DevilsResonance-standalone.json'
if (!$Standalone -and [IO.File]::Exists($marker)) {
    throw 'Use Uninstall.cmd from the standalone download before switching to Amethyst.'
}
if (!$Uninstall) {
    $exe=Get-SafeFile $root 'TekkenGame/Binaries/Win64/TekkenGame-Win64-Shipping.exe'
    if (![IO.File]::Exists((Join-Path $root 'TEKKEN 7.exe')) -or
        (Get-ContentHash $exe) -ne '7f2b68727023ce9f4554b47f5442dad9dfb38c8a9b778f2aa758469e2c2d60ed') {
        throw 'Select the TEKKEN 7 installation root. This version supports Windows Steam build 10546199.'
    }
    $dotnet=Join-Path ([Environment]::GetFolderPath('ProgramFiles')) 'dotnet'
    foreach ($component in 'host\fxr','shared\Microsoft.WindowsDesktop.App','shared\Microsoft.NETCore.App') {
        $available=Get-ChildItem -LiteralPath (Join-Path $dotnet $component) -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -match '^9\.0\.[0-9]+$' -and [Version]$_.Name -ge [Version]'9.0.8' }
        if (!$available) { throw 'Install the Windows x64 .NET 9 Desktop Runtime, version 9.0.8 or later in 9.0, then try again. https://dotnet.microsoft.com/download/dotnet/9.0' }
    }
}
$manifest=Get-Content -LiteralPath (Join-Path $files 'Inventory.json') -Raw -Encoding UTF8 | ConvertFrom-Json
if (@($manifest.PSObject.Properties).Count -ne 43) { throw 'Invalid package inventory.' }
$items=foreach ($entry in $manifest.PSObject.Properties) {
    $relative=$entry.Name
    if (($relative -ne 'TekkenGame/Binaries/Win64/dinput8.dll' -and
         $relative -notlike 'Tekken7Access/Reloaded-II/*' -and $relative -ne 'Tekken7Access/Reloaded-II-LICENSE.txt') -or
         $relative -match '\.(ini|sav|log|on|exe)$' -or $entry.Value -notmatch '^[0-9A-Fa-f]{64}$') {
        throw "Unexpected inventory entry $relative"
    }
    $src=Get-SafeFile $files $relative
    $dest=Get-SafeFile $root $relative
    if ((Get-ContentHash $src) -ne $entry.Value) { throw "Missing or damaged package file $relative" }
    $prior=Get-ContentHash $dest
    if (!$Uninstall -and $prior -and $prior -ne $entry.Value) {
        throw "Another file already exists at $relative. Back it up and remove the conflicting installation before continuing."
    }
    [pscustomobject]@{Name=$relative; Source=$src; Destination=$dest; Hash=$entry.Value; Existing=$prior}
}
if ($Standalone) { return $items }
Write-Output "Devil's Resonance verified Tekken 7, the .NET runtime and the mod files."
