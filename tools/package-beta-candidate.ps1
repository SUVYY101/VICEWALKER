param(
    [Parameter(Mandatory=$true)][string]$BuildDirectory,
    [Parameter(Mandatory=$true)][string]$OutputDirectory
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$build=(Resolve-Path -LiteralPath $BuildDirectory).Path
$out=[IO.Path]::GetFullPath($OutputDirectory)
$name='ViceWalker-v0.2.0-alpha-dev-win64'
$stage=Join-Path $out $name
$zip=Join-Path $out "$name.zip"
if((Test-Path -LiteralPath $stage) -or (Test-Path -LiteralPath $zip)) {throw 'Choose a new output directory'}
$revision=(& git -C $root rev-parse HEAD).Trim()
if($LASTEXITCODE -ne 0) {throw 'Cannot read source revision'}
$dirty=& git -C $root status --porcelain
if($LASTEXITCODE -ne 0 -or $dirty) {throw 'Commit source before packaging'}
$cache=Get-Content -LiteralPath (Join-Path $build 'CMakeCache.txt')
$entry=@($cache | Where-Object {$_ -like 'CMAKE_HOME_DIRECTORY:INTERNAL=*'})
if($entry.Count -ne 1 -or [IO.Path]::GetFullPath($entry[0].Substring('CMAKE_HOME_DIRECTORY:INTERNAL='.Length)) -ne $root) {
    throw 'Build does not belong to this checkout'
}
& ctest --test-dir $build -C Release --output-on-failure --no-tests=error
if($LASTEXITCODE -ne 0) {throw 'Regression gate failed'}
[IO.Directory]::CreateDirectory($stage) | Out-Null
foreach($file in 'ViceWalker.exe','vicewalker-vehicle-native.exe') {
    Copy-Item -LiteralPath (Join-Path $build $file) -Destination $stage
}
foreach($file in 'unicorn.dll') {
    if(Test-Path -LiteralPath (Join-Path $build $file)) {Copy-Item -LiteralPath (Join-Path $build $file) -Destination $stage}
}
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination $stage
Copy-Item -LiteralPath (Join-Path $root 'data') -Destination $stage -Recurse
[IO.Directory]::CreateDirectory((Join-Path $stage 'tools')) | Out-Null
foreach($file in 'vehicle_porter_blender.py','vehicle_porter_bridge.py','vehicle_porter_bake.py') {
    Copy-Item -LiteralPath (Join-Path $root "tools/$file") -Destination (Join-Path $stage 'tools')
}
& (Join-Path $PSScriptRoot 'package-docs.ps1') -Destination $stage
& (Join-Path $PSScriptRoot 'package-licenses.ps1') -Destination (Join-Path $stage 'licences')
[IO.File]::WriteAllText((Join-Path $stage 'SOURCE_REVISION.txt'),$revision+[Environment]::NewLine)
# Reject binaries containing local user-profile paths, including UTF-16 strings.
foreach($file in 'ViceWalker.exe','vicewalker-vehicle-native.exe') {
    $bytes=[IO.File]::ReadAllBytes((Join-Path $stage $file))
    foreach($encoding in [Text.Encoding]::GetEncoding(28591),[Text.Encoding]::Unicode) {
        if($encoding.GetString($bytes) -match '(?i)[a-z]:[\\/]+Users[\\/]+') {
            throw "Local user-profile path embedded in $file. Rebuild with Rust path remapping."
        }
    }
}
& (Join-Path $PSScriptRoot 'check-release-layout.ps1') -PackageDirectory $stage
Compress-Archive -LiteralPath $stage -DestinationPath $zip -CompressionLevel Optimal
$hash=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText("$zip.sha256","$hash  $name.zip"+[Environment]::NewLine,[Text.Encoding]::ASCII)
Write-Output $zip