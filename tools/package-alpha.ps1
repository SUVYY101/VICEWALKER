param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [Parameter(Mandatory=$true)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$exe = (Resolve-Path -LiteralPath $Executable).Path
$name = 'ViceWalker-v0.1.2-alpha-win64'
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$out = (Resolve-Path -LiteralPath $OutputDirectory).Path
$stage = Join-Path $out $name
$zip = Join-Path $out "$name.zip"
if ((Test-Path -LiteralPath $stage) -or (Test-Path -LiteralPath $zip)) {
    throw 'Output already exists. Choose a new output directory.'
}
New-Item -ItemType Directory -Path $stage, (Join-Path $stage 'licenses') | Out-Null
Copy-Item -LiteralPath $exe -Destination (Join-Path $stage 'ViceWalker.exe')
# Project lookup tables are required by KnownPlaces and preview metadata.
# Do not copy user caches, game archives, keys or settings.
$lookup = @('bone_names.tsv','hair.bin','places.bin','plants.bin','pso_names.json','ptfx_behaviour_members.tsv','rpf9_names.tsv','weathermaps.bin')
New-Item -ItemType Directory -Path (Join-Path $stage 'data') | Out-Null
foreach ($file in $lookup) {
    $source = Join-Path $root "data/$file"
    if (!(Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing required project lookup: $file" }
    Copy-Item -LiteralPath $source -Destination (Join-Path $stage "data/$file")
}
Copy-Item -Path (Join-Path $root 'packaging/alpha/*.md') -Destination $stage
New-Item -ItemType Directory -Path (Join-Path $stage 'docs') | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'packaging/alpha/SETUP.md') -Destination (Join-Path $stage 'README.md')
Copy-Item -LiteralPath (Join-Path $root 'packaging/alpha/CHANGELOG.md') -Destination (Join-Path $stage 'docs/CHANGELOG.md')
Copy-Item -LiteralPath (Join-Path $root 'packaging/alpha/KNOWN_ISSUES.md') -Destination (Join-Path $stage 'docs/LIMITATIONS.md')
Copy-Item -LiteralPath (Join-Path $root 'packaging/alpha/SHORTCUTS.md') -Destination (Join-Path $stage 'docs/WORLD_WORKSPACE.md')
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination $stage
Copy-Item -LiteralPath (Join-Path $root 'docs/NOTICES.md'), (Join-Path $root 'docs/CONTRIBUTORS.md') -Destination (Join-Path $stage 'licenses')
Copy-Item -LiteralPath (Join-Path $root 'third_party/imgui/LICENSE.txt') -Destination (Join-Path $stage 'licenses/DearImGui.txt')
Get-ChildItem (Join-Path $root 'third_party/bcpack-rs') -File | Where-Object { $_.Name -like 'LICENSE-*' -or $_.Name -eq 'THIRD_PARTY_NOTICES.md' } | ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $stage ("licenses/bcpack-" + $_.Name))
}
$cgltf = Get-Content -Raw (Join-Path $root 'third_party/cgltf/cgltf.h')
$match = [regex]::Match($cgltf, '(?s)/\* cgltf is distributed under MIT license:.*?\*/')
if (!$match.Success) { throw 'cgltf license not found' }
[IO.File]::WriteAllText((Join-Path $stage 'licenses/cgltf.txt'), $match.Value)
Push-Location (Join-Path $root 'third_party/bcpack_ffi')
try {
    $tree = @(cargo tree --locked --offline -e normal --target x86_64-pc-windows-msvc --prefix none)
    if ($LASTEXITCODE -ne 0) { throw 'Cargo dependency listing failed' }
} finally { Pop-Location }
foreach ($line in $tree) {
    if ($line -notmatch '^([A-Za-z0-9_-]+) v([0-9.]+)') { throw "Unexpected cargo tree line: $line" }
    $crate = $Matches[1]; $version = $Matches[2]
    if ($crate -in @('bcpack_ffi','bcpack-rs')) { continue }
    $dirs = @(Get-ChildItem (Join-Path $env:USERPROFILE '.cargo/registry/src') -Directory | ForEach-Object {
        $candidate = Join-Path $_.FullName "$crate-$version"
        if (Test-Path -LiteralPath $candidate) { $candidate }
    })
    if ($dirs.Count -ne 1) { throw "Cannot locate license for $crate $version" }
    $licenses = @(Get-ChildItem -LiteralPath $dirs[0] -File | Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE)(-|\.|$)' })
    if (!$licenses.Count) { throw "No license files for $crate $version" }
    foreach ($file in $licenses) {
        Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $stage "licenses/$crate-$version-$($file.Name)")
    }
}
Compress-Archive -LiteralPath $stage -DestinationPath $zip -CompressionLevel Optimal
$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText("$zip.sha256", "$hash  $name.zip" + [Environment]::NewLine, [Text.Encoding]::ASCII)
Write-Output $zip
