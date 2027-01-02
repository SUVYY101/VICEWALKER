param([Parameter(Mandatory=$true)][string]$BuildDirectory)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$build=[IO.Path]::GetFullPath($BuildDirectory)
if(Test-Path -LiteralPath $build) {throw 'Use a new build directory for a remapped candidate'}
$fso=New-Object -ComObject Scripting.FileSystemObject
$homePath=[Environment]::GetFolderPath('UserProfile')
$homeShort=$fso.GetFolder($homePath).ShortPath
$rootShort=$fso.GetFolder($root).ShortPath
$prefixes=@(
    "--remap-path-prefix=$homePath=home",
    "--remap-path-prefix=$homeShort=home",
    "--remap-path-prefix=$root=src",
    "--remap-path-prefix=$rootShort=src"
)
$oldFlags=$env:CARGO_ENCODED_RUSTFLAGS
$oldBuild=$env:BUILD_DIR
$oldCopy=$env:VICEWALKER_NO_COPY
try {
    $env:CARGO_ENCODED_RUSTFLAGS=$prefixes -join [char]31
    $env:BUILD_DIR=$build
    $env:VICEWALKER_NO_COPY='1'
    & (Join-Path $root 'build.bat')
    if($LASTEXITCODE -ne 0) {throw 'Release build failed'}
} finally {
    $env:CARGO_ENCODED_RUSTFLAGS=$oldFlags
    $env:BUILD_DIR=$oldBuild
    $env:VICEWALKER_NO_COPY=$oldCopy
}