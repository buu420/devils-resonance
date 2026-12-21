# Restore the approved third-party DLLs and the 110 MB scene audio without copying any mod binaries.
param([string]$Zip)
$ErrorActionPreference='Stop'
$root=(Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$map=Get-Content -LiteralPath "$PSScriptRoot\assets.json" -Raw -Encoding UTF8 | ConvertFrom-Json
if (!$Zip) {
    $cache=Join-Path $root 'build'
    [void][IO.Directory]::CreateDirectory($cache)
    $Zip=Join-Path $cache 'DevilsResonance-v0.4.4-beta-windows.zip'
    if (!(Test-Path -LiteralPath $Zip)) {
        Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/buu420/devils-resonance/releases/download/v0.4.4/DevilsResonance-v0.4.4-beta-windows.zip' -OutFile $Zip
    }
}
if ((Get-FileHash -LiteralPath $Zip).Hash -ne $map.sha256) { throw 'Unexpected Windows release archive.' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Zip).Path)
try {
    foreach ($pair in $map.files.PSObject.Properties) {
        if ($pair.Name -notmatch '^(assets|loader/runtime/Loader/X64)/[a-zA-Z0-9_.-]+\.(dll|json|pcm)$') {
            throw "Invalid dependency path $($pair.Name)"
        }
        $item=$archive.GetEntry($pair.Value.path)
        if (!$item) { throw "Missing $($pair.Name)" }
        $path=Join-Path $root $pair.Name
        if (!(Test-Path -LiteralPath $path)) {
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
            [IO.Compression.ZipFileExtensions]::ExtractToFile($item,$path,$false)
        }
        if ((Get-FileHash -LiteralPath $path).Hash -ne $pair.Value.sha256) { throw "Unexpected $($pair.Name)" }
    }
} finally { $archive.Dispose() }
'Verified the recorded scene audio, Prism libraries and Reloaded-II dependencies.'
