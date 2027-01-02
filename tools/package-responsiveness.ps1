param(
    [Parameter(Mandatory=$true)][string]$BuildDirectory,
    [Parameter(Mandatory=$true)][string]$OutputDirectory,
    [string]$CTestExecutable = 'ctest'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$out = [IO.Path]::GetFullPath($OutputDirectory)
$name = 'ViceWalker-responsiveness-dev-win64'
$stage = Join-Path $out $name
$zip = Join-Path $out "$name.zip"
if ((Test-Path -LiteralPath $stage) -or (Test-Path -LiteralPath $zip)) {
    throw 'Choose a new output directory; existing packages are not replaced.'
}
$revision = (& git -C $root rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { throw 'Cannot determine checkpoint revision.' }
$dirty = & git -C $root status --porcelain
if ($LASTEXITCODE -ne 0 -or $dirty) { throw 'Commit the checkpoint source before packaging.' }
$cache = Get-Content -LiteralPath (Join-Path $build 'CMakeCache.txt')
$sourceEntry = @($cache | Where-Object { $_ -like 'CMAKE_HOME_DIRECTORY:INTERNAL=*' })
if ($sourceEntry.Count -ne 1 -or
    [IO.Path]::GetFullPath($sourceEntry[0].Substring('CMAKE_HOME_DIRECTORY:INTERNAL='.Length)) -ne $root) {
    throw 'Build directory does not belong to this checkout.'
}
& $CTestExecutable --test-dir $build -C Release --output-on-failure --no-tests=error
if ($LASTEXITCODE -ne 0) { throw 'Required regression suite failed; refusing package.' }
[IO.Directory]::CreateDirectory($stage) | Out-Null
foreach ($f in 'ViceWalker.exe','vicewalker-vehicle-native.exe') {
    Copy-Item -LiteralPath (Join-Path $build $f) -Destination $stage
}
$unicorn = Join-Path $build 'unicorn.dll'
if (Test-Path -LiteralPath $unicorn -PathType Leaf) { Copy-Item -LiteralPath $unicorn -Destination $stage }
Copy-Item -LiteralPath (Join-Path $root 'LICENSE'),(Join-Path $root 'docs/history/V1_PRODUCTION_TRACKER.md') -Destination $stage
Copy-Item -LiteralPath (Join-Path $root 'data') -Destination $stage -Recurse
[IO.Directory]::CreateDirectory((Join-Path $stage 'tools')) | Out-Null
foreach ($f in 'vehicle_porter_blender.py','vehicle_porter_bridge.py','vehicle_porter_bake.py') {
    Copy-Item -LiteralPath (Join-Path $root "tools/$f") -Destination (Join-Path $stage 'tools')
}
& (Join-Path $PSScriptRoot 'package-docs.ps1') -Destination $stage
& (Join-Path $PSScriptRoot 'package-licenses.ps1') -Destination (Join-Path $stage 'licences')
$reportDir=Join-Path $stage 'docs/responsiveness'
[IO.Directory]::CreateDirectory($reportDir) | Out-Null
foreach($f in 'RESPONSIVENESS_TRACKER.md','CORE_INFRASTRUCTURE_REVIEW.md','PERFORMANCE_COMPARISON.md','LIVE_STRESS_REPORT.md','SECURITY_OUTPUT_VALIDATION.md','FINAL_MERGE_READINESS.md') {
    Copy-Item -LiteralPath (Join-Path $root "docs/history/$f") -Destination $reportDir
}
$evidenceParent=Join-Path $reportDir 'review-evidence'
[IO.Directory]::CreateDirectory($evidenceParent) | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'review-evidence/responsiveness') -Destination $evidenceParent -Recurse
$readme = @"
# ViceWalker — private responsiveness candidate

Source revision: $revision

Extract the complete archive and run ViceWalker.exe. This is a private development candidate. See docs/responsiveness/FINAL_MERGE_READINESS.md for the verdict and remaining limitations.

Vehicle import and preview preparation use background jobs. Open Tools > Jobs to inspect progress and cancel supported work. Native GTA VI export remains disabled. Game resources and private credentials are not included.

See docs/NOTICES.md and licences for third-party notices.
"@
[IO.File]::WriteAllText((Join-Path $stage 'README.md'), $readme, [Text.UTF8Encoding]::new($false))
& (Join-Path $PSScriptRoot 'check-release-layout.ps1') -PackageDirectory $stage
Compress-Archive -LiteralPath $stage -DestinationPath $zip -CompressionLevel Optimal
$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText("$zip.sha256","$hash  $name.zip"+[Environment]::NewLine,[Text.Encoding]::ASCII)
Write-Output $zip
