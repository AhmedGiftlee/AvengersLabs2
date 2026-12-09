$ErrorActionPreference = "Stop"

$inputPath = "assets/local_downloads/scene2_dr_room/Opration_Theater.glb"
$outputDirectory = "assets/local_downloads/scene2_dr_room/importable"

if (-not (Test-Path -LiteralPath $inputPath -PathType Leaf)) {
    throw "Place Opration_Theater.glb at $inputPath first."
}

$glb = [System.IO.File]::ReadAllBytes($inputPath)
if ($glb.Length -lt 20 -or [System.Text.Encoding]::ASCII.GetString($glb, 0, 4) -ne "glTF") {
    throw "The input file is not a valid GLB file."
}

$version = [System.BitConverter]::ToUInt32($glb, 4)
$totalLength = [System.BitConverter]::ToUInt32($glb, 8)
$jsonLength = [System.BitConverter]::ToUInt32($glb, 12)
$jsonType = [System.BitConverter]::ToUInt32($glb, 16)
if ($version -ne 2 -or $totalLength -ne $glb.Length -or $jsonType -ne 0x4E4F534A) {
    throw "The GLB header or JSON chunk is not supported."
}

$jsonText = [System.Text.Encoding]::UTF8.GetString($glb, 20, $jsonLength).Trim()
$document = ConvertFrom-Json -InputObject $jsonText
$binaryHeaderOffset = 20 + $jsonLength
if ($binaryHeaderOffset + 8 -gt $glb.Length) {
    throw "The GLB file has no binary chunk."
}

$binaryLength = [System.BitConverter]::ToUInt32($glb, $binaryHeaderOffset)
$binaryType = [System.BitConverter]::ToUInt32($glb, $binaryHeaderOffset + 4)
$binaryOffset = $binaryHeaderOffset + 8
if ($binaryType -ne 0x004E4942 -or $binaryOffset + $binaryLength -gt $glb.Length) {
    throw "The GLB binary chunk is invalid."
}

[System.IO.Directory]::CreateDirectory($outputDirectory) | Out-Null
$textureDirectory = Join-Path $outputDirectory "textures"
[System.IO.Directory]::CreateDirectory($textureDirectory) | Out-Null
$binaryData = New-Object byte[] $binaryLength
[System.Array]::Copy($glb, $binaryOffset, $binaryData, 0, $binaryLength)
[System.IO.File]::WriteAllBytes((Join-Path $outputDirectory "scene.bin"), $binaryData)

if ($null -eq $document.buffers[0].PSObject.Properties["uri"]) {
    $document.buffers[0] | Add-Member -NotePropertyName uri -NotePropertyValue "scene.bin"
} else {
    $document.buffers[0].uri = "scene.bin"
}

for ($i = 0; $i -lt $document.images.Count; $i++) {
    $image = $document.images[$i]
    if ($null -eq $image.bufferView) {
        continue
    }

    $view = $document.bufferViews[[int]$image.bufferView]
    if ([int]$view.buffer -ne 0) {
        throw "The GLB image uses an unsupported buffer index."
    }

    $imageOffset = 0
    if ($null -ne $view.byteOffset) {
        $imageOffset = [int]$view.byteOffset
    }
    $imageLength = [int]$view.byteLength
    if ($imageOffset -lt 0 -or $imageLength -lt 1 -or $imageOffset + $imageLength -gt $binaryData.Length) {
        throw "An embedded image points outside the GLB binary data."
    }

    switch ($image.mimeType) {
        "image/png" { $extension = ".png" }
        "image/jpeg" { $extension = ".jpg" }
        default { throw "Unsupported embedded image type: $($image.mimeType)" }
    }

    $fileName = "image_$i$extension"
    $imageData = New-Object byte[] $imageLength
    [System.Array]::Copy($binaryData, $imageOffset, $imageData, 0, $imageLength)
    [System.IO.File]::WriteAllBytes((Join-Path $textureDirectory $fileName), $imageData)

    $image | Add-Member -NotePropertyName uri -NotePropertyValue "textures/$fileName" -Force
    $image.PSObject.Properties.Remove("bufferView")
    $image.PSObject.Properties.Remove("mimeType")
}

# Scale only the room shell so the furniture keeps its original size.
$roomShellNode = $document.nodes | Where-Object {
    $null -ne $_.mesh -and [int]$_.mesh -eq 0
} | Select-Object -First 1
if ($null -eq $roomShellNode -or $null -eq $roomShellNode.translation) {
    throw "The Dr Room GLB does not contain the expected separate room shell mesh."
}

$roomShellMesh = $document.meshes[[int]$roomShellNode.mesh]
$shellAccessors = @($roomShellMesh.primitives | ForEach-Object {
    $document.accessors[[int]$_.attributes.POSITION]
})
$shellMinX = ($shellAccessors | ForEach-Object { $_.min[0] } | Measure-Object -Minimum).Minimum
$shellMaxX = ($shellAccessors | ForEach-Object { $_.max[0] } | Measure-Object -Maximum).Maximum
$shellMinZ = ($shellAccessors | ForEach-Object { $_.min[2] } | Measure-Object -Minimum).Minimum
$shellMaxZ = ($shellAccessors | ForEach-Object { $_.max[2] } | Measure-Object -Maximum).Maximum
$shellCenterX = ($shellMinX + $shellMaxX) / 2.0
$shellCenterZ = ($shellMinZ + $shellMaxZ) / 2.0
$roomCenterX = [double]$roomShellNode.translation[0] + $shellCenterX
$roomCenterZ = [double]$roomShellNode.translation[2] + $shellCenterZ
$roomScaleX = 2.60
$roomScaleZ = 2.60
$roomTranslation = @($roomShellNode.translation)
$roomTranslation[0] = $roomCenterX - $roomScaleX * $shellCenterX
$roomTranslation[2] = $roomCenterZ - $roomScaleZ * $shellCenterZ
$roomShellNode.translation = $roomTranslation
$roomShellNode | Add-Member -NotePropertyName scale -NotePropertyValue @($roomScaleX, 1.0, $roomScaleZ) -Force

foreach ($node in $document.nodes) {
    if (($null -ne $node.mesh -and [int]$node.mesh -eq [int]$roomShellNode.mesh) -or
        $null -eq $node.translation) {
        continue
    }

    $objectTranslation = @($node.translation)
    $objectTranslation[0] = $roomCenterX + $roomScaleX * ([double]$objectTranslation[0] - $roomCenterX)
    $objectTranslation[2] = $roomCenterZ + $roomScaleZ * ([double]$objectTranslation[2] - $roomCenterZ)
    $node.translation = $objectTranslation
}

$preparedJson = ConvertTo-Json -InputObject $document -Depth 100 -Compress
$utf8WithoutBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText((Join-Path $outputDirectory "scene.gltf"), $preparedJson, $utf8WithoutBom)
Write-Host "Prepared a 2.60x room shell and repositioned built-in objects under $outputDirectory"
