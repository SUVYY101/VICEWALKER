param(
    [Parameter(Mandatory=$true)][string]$BuildExe,
    [Parameter(Mandatory=$true)][string]$OutputDirectory
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
& (Join-Path $PSScriptRoot 'package-media-private.ps1') -BuildExe $BuildExe -OutputDirectory $OutputDirectory
foreach($name in @('MEDIA_CENTER_2_GUIDE.md','MEDIA_CENTER_2_VALIDATION.md')) {
    Copy-Item -LiteralPath (Join-Path $root "docs/$name") -Destination (Join-Path $OutputDirectory 'docs')
}
Copy-Item -LiteralPath (Join-Path $root 'docs/images/media-center-2') -Destination (Join-Path $OutputDirectory 'docs/images') -Recurse
@"
# ViceWalker Media Center 2.0 — private candidate

Extract the entire folder and run ViceWalker.exe. Keep the data folder beside the executable. Configure your own authorized game folder and archive reader as needed. Open Media to browse indexed resources or open local media.

See docs/MEDIA_CENTER_2_GUIDE.md for controls and format support, and docs/MEDIA_CENTER_2_VALIDATION.md for test results and limitations. Third-party licenses are in licenses. No game video, audio banks or keys are included. This candidate is private and has not replaced the stable executable.
"@ | Set-Content -Encoding UTF8 (Join-Path $OutputDirectory 'README.md')
$base=(Resolve-Path -LiteralPath $OutputDirectory).Path
$manifest=Join-Path $base 'manifest.json'
$entries=@(Get-ChildItem -LiteralPath $base -File -Recurse | Where-Object FullName -ne $manifest | ForEach-Object {
    [pscustomobject]@{path=$_.FullName.Substring($base.Length+1).Replace('\','/');sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()}
})
ConvertTo-Json -InputObject $entries -Depth 3 | Set-Content -Encoding UTF8 $manifest
