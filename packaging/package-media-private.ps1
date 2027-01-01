param(
    [Parameter(Mandatory=$true)][string]$BuildExe,
    [Parameter(Mandatory=$true)][string]$OutputDirectory
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(Test-Path -LiteralPath $OutputDirectory) {throw 'Output directory already exists. Choose a new directory.'}
New-Item -ItemType Directory -Path $OutputDirectory | Out-Null
Copy-Item -LiteralPath $BuildExe -Destination (Join-Path $OutputDirectory 'ViceWalker.exe')
Copy-Item -LiteralPath (Join-Path $root 'data') -Destination $OutputDirectory -Recurse
New-Item -ItemType Directory -Path (Join-Path $OutputDirectory 'docs'),(Join-Path $OutputDirectory 'licenses') | Out-Null
foreach($name in @('CHANGELOG.md','LIMITATIONS.md','NOTICES.md','MEDIA_FORMAT_RESEARCH.md')) {
    Copy-Item -LiteralPath (Join-Path $root "docs/$name") -Destination (Join-Path $OutputDirectory 'docs')
}
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination (Join-Path $OutputDirectory 'licenses/ViceWalker-LICENSE.txt')
Copy-Item -LiteralPath (Join-Path $root 'third_party/bink2_decoder/LICENSE') -Destination (Join-Path $OutputDirectory 'licenses/Bink2-Apache-2.0.txt')
Copy-Item -LiteralPath (Join-Path $root 'third_party/bink2_decoder/VENDOR.txt') -Destination (Join-Path $OutputDirectory 'licenses/Bink2-provenance.txt')
Copy-Item -LiteralPath (Join-Path $root 'third_party/imgui/LICENSE.txt') -Destination (Join-Path $OutputDirectory 'licenses/ImGui-LICENSE.txt')
foreach($name in @('LICENSE-APACHE','LICENSE-MIT','LICENSE-bcdec','LICENSE-gta6x','THIRD_PARTY_NOTICES.md')) {
    Copy-Item -LiteralPath (Join-Path $root "third_party/bcpack-rs/$name") -Destination (Join-Path $OutputDirectory "licenses/BCPack-$name")
}
Copy-Item -LiteralPath (Join-Path $root 'third_party/cgltf/cgltf.h') -Destination (Join-Path $OutputDirectory 'licenses/cgltf-license-and-header.txt')
Copy-Item -LiteralPath (Join-Path $root 'third_party/rusty-opus-LICENSE.txt') -Destination (Join-Path $OutputDirectory 'licenses/rusty-opus-LICENSE.txt')
New-Item -ItemType Directory -Path (Join-Path $OutputDirectory 'docs/images') | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'docs/images/media') -Destination (Join-Path $OutputDirectory 'docs/images') -Recurse
@"
# ViceWalker Media private candidate

Extract this entire folder and run ViceWalker.exe. Keep the data folder beside the executable. Choose your own authorized game folder when prompted. The candidate uses the cached-table archive configuration. Full archive access requires the separately supplied authorized reader.

Open Media from the workspace bar. Game archives automatically indexes named media members using the configured read-only archive access. Select a result to play it. Use Local files for loose media, or Game settings to configure the game folder and reader. Embedded banks without recognized filenames are not automatically discovered.

Read docs/MEDIA_FORMAT_RESEARCH.md for supported formats, test results and limitations. License notices are in licenses and docs/NOTICES.md. No game media or keys are included. This private candidate has not been validated against real BK2 or AWC samples.
"@ | Set-Content -Encoding UTF8 (Join-Path $OutputDirectory 'README.md')
$base=(Resolve-Path $OutputDirectory).Path
Get-ChildItem -LiteralPath $base -File -Recurse | ForEach-Object {
    [pscustomobject]@{path=$_.FullName.Substring($base.Length+1).Replace('\','/');sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()}
} | ConvertTo-Json | Set-Content -Encoding UTF8 (Join-Path $base 'manifest.json')
