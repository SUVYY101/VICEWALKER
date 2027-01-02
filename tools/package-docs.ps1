param(
    [Parameter(Mandatory=$true)][string]$Destination
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location $root
$destinationPath = [IO.Path]::GetFullPath($Destination)
$revision = (git rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { throw 'Cannot determine package revision' }

function Copy-PackageFile([string]$relative) {
    $source = Join-Path $root $relative
    if (!(Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing package file: $relative" }
    $target = Join-Path $destinationPath $relative
    [IO.Directory]::CreateDirectory((Split-Path $target)) | Out-Null
    Copy-Item -LiteralPath $source -Destination $target
}

# Include the release contract and operational guides in offline packages.
foreach ($file in 'docs/project/BETA_ACCEPTANCE_TRACKER.md','docs/project/SUPPORTED_FEATURES.md','docs/project/BETA_SECURITY.md',
    'docs/project/LIMITATIONS.md','docs/project/BUILD_INSTALL.md','CONTRIBUTING.md','CHANGELOG.md','ROADMAP.md',
    'docs/project/VALIDATION.md','docs/project/LIVE_STABILITY.md','docs/history/LIVE_STRESS_REPORT.md','docs/history/PERFORMANCE_COMPARISON.md',
    'docs/history/SECURITY_OUTPUT_VALIDATION.md','docs/history/FINAL_MERGE_READINESS.md',
    'docs/project/BETA_PERFORMANCE.md','docs/project/BETA_RELEASE_NOTES.md','docs/project/FLUXER_DRAFT.md') {
    Copy-PackageFile $file
}

# Ship the guides and the images displayed directly by the README.
$docs = @(git ls-files -- 'docs/*.md' 'docs/**/*.md')
if ($LASTEXITCODE -ne 0) { throw 'Cannot list documentation' }
foreach ($file in $docs) { Copy-PackageFile $file }
$readme = [IO.File]::ReadAllText((Join-Path $root 'README.md'))
$inline = @([regex]::Matches($readme, '<img\b[^>]*\bsrc="([^"]+)"') | ForEach-Object { $_.Groups[1].Value })
$inline += @([regex]::Matches($readme, '!\[[^\]]*\]\(([^)]+)\)') | ForEach-Object { $_.Groups[1].Value })
foreach ($file in ($inline | Sort-Object -Unique)) {
    if ($file -match '^(https?://|#)') { continue }
    Copy-PackageFile $file
}

# Keep local links for packaged files. Link large originals and other omitted
# assets to the exact source revision so the offline README has no broken images.
function Resolve-ReadmeLink([string]$link) {
    if ($link -match '^(https?://|mailto:|#)') { return $link }
    $parts = $link.Split('#', 2)
    $relative = $parts[0]
    if (!$relative -or (Test-Path -LiteralPath (Join-Path $destinationPath $relative))) { return $link }
    if (Test-Path -LiteralPath (Join-Path $root $relative)) {
        $suffix = if ($parts.Count -gt 1) { '#' + $parts[1] } else { '' }
        $kind = if (Test-Path -LiteralPath (Join-Path $root $relative) -PathType Container) { 'tree' } else { 'blob' }
        return "https://github.com/SUVYY101/VICEWALKER/$kind/$revision/$relative$suffix"
    }
    return $link
}
$readme = [regex]::Replace($readme, '(?<=[\s])(?<attr>href|src)="([^"]+)"', {
    param($match)
    $match.Groups['attr'].Value + '="' + (Resolve-ReadmeLink $match.Groups[2].Value) + '"'
})
$readme = [regex]::Replace($readme, '(\[[^\]]*\]\()([^)]+)(\))', {
    param($match)
    $match.Groups[1].Value + (Resolve-ReadmeLink $match.Groups[2].Value) + $match.Groups[3].Value
})
[IO.File]::WriteAllText((Join-Path $destinationPath 'README.md'), $readme, [Text.UTF8Encoding]::new($false))
