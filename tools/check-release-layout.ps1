param([Parameter(Mandatory=$true)][string]$PackageDirectory)
$ErrorActionPreference = 'Stop'
$package = (Resolve-Path -LiteralPath $PackageDirectory).Path
$required = @(
    'ViceWalker.exe', 'vicewalker-vehicle-native.exe', 'LICENSE', 'README.md',
    'data/rpf9_names.tsv', 'data/places.bin', 'data/bone_names.tsv',
    'tools/vehicle_porter_blender.py', 'tools/vehicle_porter_bridge.py',
    'tools/vehicle_porter_bake.py',
    'docs/NOTICES.md', 'docs/VEHICLE_PORTER_GUIDE.md',
    'docs/VEHICLE_PORTER_NATIVE_GUIDE.md', 'docs/VEHICLE_PORTER_PHASE4_VALIDATION.md',
    'docs/project/SUPPORTED_FEATURES.md', 'docs/project/BUILD_INSTALL.md',
    'licences/Rust-dependencies.txt', 'licences/miniz-MIT.txt', 'licences/cgltf.txt'
)
foreach ($relative in $required) {
    $path = Join-Path $package $relative
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Required package file missing: $relative" }
    if ((Get-Item -LiteralPath $path).Length -eq 0) { throw "Required package file empty: $relative" }
}
# The helper's argument validation must run from its packaged location; it does
# not need (or read) game assets to do this. A missing dependency will not pass.
$helper = Start-Process -FilePath (Join-Path $package 'vicewalker-vehicle-native.exe') -WorkingDirectory $package -NoNewWindow -PassThru
if (!$helper.WaitForExit(10000)) { $helper.Kill(); throw 'Packaged vehicle helper did not exit' }
if ($helper.ExitCode -ne 2) { throw "Packaged vehicle helper usage check returned $($helper.ExitCode), expected 2" }
Write-Output 'Release layout and native helper usage check passed.'
