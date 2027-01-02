param([Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$dest = [IO.Path]::GetFullPath($Destination)
[IO.Directory]::CreateDirectory($dest) | Out-Null

function Copy-LicenseFile([string]$source, [string]$name) {
    if (!(Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing license: $source" }
    Copy-Item -LiteralPath $source -Destination (Join-Path $dest $name)
}
Copy-LicenseFile (Join-Path $root 'third_party/imgui/LICENSE.txt') 'DearImGui.txt'
Copy-LicenseFile (Join-Path $root 'third_party/rage9_anim/LICENSE-MIT') 'rage9-re-MIT.txt'
Copy-LicenseFile (Join-Path $root 'third_party/bink2_decoder/LICENSE') 'bink2-APACHE-2.0.txt'
Copy-LicenseFile (Join-Path $root 'third_party/miniz/LICENSE') 'miniz-MIT.txt'
Copy-LicenseFile (Join-Path $root 'third_party/miniz/UPSTREAM.txt') 'miniz-UPSTREAM.txt'
$cgltf = Get-Content -Raw -LiteralPath (Join-Path $root 'third_party/cgltf/cgltf.h')
$match = [regex]::Match($cgltf,'(?s)/\* cgltf is distributed under MIT license:.*?\*/')
if (!$match.Success) { throw 'cgltf license notice missing' }
[IO.File]::WriteAllText((Join-Path $dest 'cgltf.txt'), $match.Value)
Get-ChildItem (Join-Path $root 'third_party/bcpack-rs') -File |
    Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE|THIRD_PARTY)' } |
    ForEach-Object { Copy-LicenseFile $_.FullName ('bcpack-rs-' + $_.Name) }

# Collect resolved crates for the three linked Rust decoders and the native
# vehicle helper, including native-code notices distributed with the crates.
$seen = @{}
$manifest = @()
foreach ($component in 'bcpack_ffi','rage9_anim','media_bridge','vehicle-native') {
    $json = & cargo metadata --locked --format-version 1 --filter-platform x86_64-pc-windows-msvc --manifest-path ($(if($component -eq "vehicle-native") {Join-Path $root "tools/vehicle-native/Cargo.toml"} else {Join-Path $root "third_party/$component/Cargo.toml"}))
    if ($LASTEXITCODE -ne 0) { throw "cargo metadata failed for $component" }
    $metadata = $json | ConvertFrom-Json
    foreach ($package in $metadata.packages) {
        if (!$package.source) { continue }
        $key = "$($package.name)-$($package.version)"
        if ($seen.ContainsKey($key)) { continue }
        $seen[$key] = $true
        $directory = Split-Path $package.manifest_path
        $files = @(Get-ChildItem -LiteralPath $directory -File |
            Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE|THIRD_PARTY)' })
        if ($package.license_file) {
            $licenseFile = Get-Item -LiteralPath (Join-Path $directory $package.license_file)
            $files += $licenseFile
        }
        $files = @($files | Sort-Object FullName -Unique)
        if (!$files.Count) { throw "No license text found for $key; review redistribution notices" }
        foreach ($file in $files) { Copy-LicenseFile $file.FullName ("$key-" + $file.Name) }
        $manifest += "$key | $($package.license)"
    }
}
[IO.File]::WriteAllLines((Join-Path $dest 'Rust-dependencies.txt'), [string[]]($manifest | Sort-Object))
