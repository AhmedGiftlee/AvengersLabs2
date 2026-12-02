# Extracts Lab 4 template dependencies into third_party/ and the backpack smoke asset.
# Requires the university ZIP locally (gitignored):
#   _reference/DMET502 - Lab 4 Template - 3D models (Other).zip
#
# Usage (from repo root):
#   powershell -ExecutionPolicy Bypass -File scripts/setup_deps.ps1

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$zipName = 'DMET502 - Lab 4 Template - 3D models (Other).zip'
$zipPath = Join-Path $root "_reference\$zipName"
if (-not (Test-Path $zipPath)) {
    Write-Error "Missing: $zipPath`nPlace the university Lab 4 Template ZIP in _reference/ then re-run."
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [System.IO.Compression.ZipFile]::OpenRead($zipPath)

function Should-Extract([string]$name) {
    $n = $name.Replace('\', '/')
    if ($n.EndsWith('/')) { return $false }
    if ($n -match '/\.vs/|/ipch/|vcpkg_installed|/Template/x64/|/FileContentIndex/') { return $false }
    if ($n -match '^Template/include/(glad|glm|KHR)/') { return $true }
    if ($n -match '^Template/External/include/(assimp|GLFW)/') { return $true }
    if ($n -eq 'Template/lib/assimp-vc143-mt.lib') { return $true }
    if ($n -eq 'Template/lib/glfw3.lib') { return $true }
    if ($n -eq 'Template/lib/assimp-vc143-mt.exp') { return $true }
    if ($n -eq 'Template/src/glad.c') { return $true }
    if ($n -match '^Template/models/backpack/') { return $true }
    if ($n -eq 'Template/x64/Debug/assimp-vc143-mt.dll') { return $true }
    return $false
}

$copied = 0
foreach ($e in $zip.Entries) {
    $name = $e.FullName.Replace('\', '/')
    if (-not (Should-Extract $name)) { continue }
    $rel = $name.Substring('Template/'.Length)
    if ($rel.StartsWith('include/')) {
        $outRel = 'third_party/' + $rel
    } elseif ($rel.StartsWith('External/include/')) {
        $outRel = 'third_party/include/' + $rel.Substring('External/include/'.Length)
    } elseif ($rel.StartsWith('lib/')) {
        $outRel = 'third_party/lib/' + $rel.Substring('lib/'.Length)
    } elseif ($rel -eq 'src/glad.c') {
        $outRel = 'src/glad.c'
    } elseif ($rel.StartsWith('models/backpack/')) {
        $outRel = 'assets/' + $rel
    } elseif ($rel -eq 'x64/Debug/assimp-vc143-mt.dll') {
        $outRel = 'third_party/bin/assimp-vc143-mt.dll'
    } else {
        continue
    }
    $out = Join-Path $root $outRel
    $dir = Split-Path $out -Parent
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    [System.IO.Compression.ZipFileExtensions]::ExtractToFile($e, $out, $true)
    $copied++
}
$zip.Dispose()

Write-Host "Extracted $copied files."
Write-Host "Assimp DLL: $(Test-Path (Join-Path $root 'third_party\bin\assimp-vc143-mt.dll'))"
Write-Host "Backpack OBJ: $(Test-Path (Join-Path $root 'assets\models\backpack\backpack.obj'))"
Write-Host "Done. Open AvengersLabs2.sln and build Debug|x64 or Release|x64."
