param([Parameter(Mandatory=$true)][string]$SdkPath, [string]$LocalTtpf)
$ErrorActionPreference = 'Stop'
$sdk = (Resolve-Path -LiteralPath $SdkPath).Path
$revision = (& git -C $sdk rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $revision -ne 'f571147f7f90977562c957bdf98c7cee4bccdb3e') {
    throw 'Use the pinned bcpack-gpu-sdk revision documented in the audit.'
}
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$work = Join-Path ([IO.Path]::GetTempPath()) 'vicewalker-texture-audit'
[IO.Directory]::CreateDirectory($work) | Out-Null
$sdkPathUnix = $sdk.Replace('\','/')
$cpuPathUnix = (Join-Path $root 'third_party/bcpack-rs').Replace('\','/')
$source = (Join-Path $PSScriptRoot 'main.rs').Replace('\','/')
$manifest = @"
[package]
name = "vicewalker-texture-audit"
version = "0.1.0"
edition = "2021"

[[bin]]
name = "texture-audit"
path = "$source"

[dependencies]
vice-bcpack = { package = "bcpack-rs", path = "$cpuPathUnix", default-features = false, features = ["ttpf"] }
bcpack-gpu = { package = "bcpack-gpu-sdk", path = "$sdkPathUnix" }
sdk-bcpack = { package = "bcpack-rs", git = "https://github.com/Ahmet-Dedeler/bcpack-rs", rev = "7b2b42122c6b05787506f212e9a2570999d3f143", default-features = false, features = ["ttpf"] }
windows = { version = "0.58", features = ["Win32_Graphics_Dxgi", "Win32_Graphics_Dxgi_Common", "Win32_Foundation"] }

[profile.release]
opt-level = 3
"@
[IO.File]::WriteAllText((Join-Path $work 'Cargo.toml'), $manifest)
if ($LocalTtpf) {
    $local = (Resolve-Path -LiteralPath $LocalTtpf).Path
    & cargo run --release --manifest-path (Join-Path $work 'Cargo.toml') -- $local
} else {
    & cargo run --release --manifest-path (Join-Path $work 'Cargo.toml')
}
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

