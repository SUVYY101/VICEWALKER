param([Parameter(Mandatory=$true)][string]$Executable)
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ('vice80-smoke-' + [guid]::NewGuid().ToString('N'))
function Put-Bytes([byte[]]$Buffer, [int]$Offset, [byte[]]$Value) {
    [Array]::Copy($Value, 0, $Buffer, $Offset, $Value.Length)
}
function Get-ContentDigest([string]$Path) {
    $sha=[Security.Cryptography.SHA256]::Create()
    try { return [Convert]::ToBase64String($sha.ComputeHash([IO.File]::ReadAllBytes($Path))) }
    finally { $sha.Dispose() }
}
function Run-Check([string[]]$Arguments, [int]$Expected) {
    $quoted = ($Arguments | ForEach-Object { '"' + $_ + '"' }) -join ' '
    $process = Start-Process -FilePath $Executable -ArgumentList $quoted -Wait -PassThru
    if ($process.ExitCode -ne $Expected) { throw "Unexpected exit code $($process.ExitCode), expected $Expected" }
}
try {
    $game = Join-Path $root 'game'
    $toc = Join-Path $root 'toc'
    $folder = Join-Path $toc 'sample'
    [IO.Directory]::CreateDirectory($game) | Out-Null
    [IO.Directory]::CreateDirectory($folder) | Out-Null
    $full = New-Object byte[] 320
    Put-Bytes $full 0 ([Text.Encoding]::ASCII.GetBytes('9FPR'))
    Put-Bytes $full 32 ([BitConverter]::GetBytes([uint16]3))
    Put-Bytes $full 36 ([BitConverter]::GetBytes([uint32]3))
    $full[44] = 1
    $hashes = @([uint64]0x73BCB72DCE74F11F, [Convert]::ToUInt64('B7076B6245D35FB5',16), [Convert]::ToUInt64('BA180AFB232D1B4B',16))
    for ($c=0; $c -lt 3; $c++) {
        $at=64+24*$c
        Put-Bytes $full $at ([BitConverter]::GetBytes($hashes[$c]))
        Put-Bytes $full ($at+8) ([BitConverter]::GetBytes([uint32]3))
        Put-Bytes $full ($at+12) ([BitConverter]::GetBytes([uint32](@(0,24,40)[$c])))
        Put-Bytes $full ($at+16) ([BitConverter]::GetBytes([uint16](@(8,4,32)[$c])))
    }
    $cache = New-Object byte[] (72+34*3)
    Put-Bytes $cache 0 $full[0..63]
    Put-Bytes $cache 64 ([Text.Encoding]::ASCII.GetBytes('LWT1'))
    Put-Bytes $cache 68 ([BitConverter]::GetBytes([uint32]3))
    for ($r=0; $r -lt 3; $r++) {
        $full[136+3*$r]=[byte]$r
        $full[137+3*$r]=if ($r -eq 2) { [byte]255 } else { [byte]$r }
        $full[138+3*$r]=[byte]$r
        Put-Bytes $full (152+8*$r) ([BitConverter]::GetBytes([uint64](100+$r)))
        Put-Bytes $full (176+4*$r) ([BitConverter]::GetBytes([uint32]77))
        $at=192+32*$r
        Put-Bytes $full $at ([BitConverter]::GetBytes([uint32]256))
        Put-Bytes $full ($at+4) ([BitConverter]::GetBytes([uint32]256))
        Put-Bytes $full ($at+8) ([BitConverter]::GetBytes([uint32]32))
        Put-Bytes $full ($at+12) ([BitConverter]::GetBytes([uint32](100+10*$r)))
        $full[$at+16]=11
        $p=72+34*$r
        Put-Bytes $cache $p ([BitConverter]::GetBytes([uint64](100+$r)))
        Put-Bytes $cache ($p+8) ([BitConverter]::GetBytes([uint64](16*(100+10*$r))))
        Put-Bytes $cache ($p+16) ([BitConverter]::GetBytes([uint64]512))
        Put-Bytes $cache ($p+24) ([BitConverter]::GetBytes([uint32]32))
        Put-Bytes $cache ($p+28) ([BitConverter]::GetBytes([uint32]16))
        $cache[$p+32]=11
        $cache[$p+33]=1
    }
    [IO.File]::WriteAllBytes((Join-Path $game 'sample.rpf'), $full[0..63])
    [IO.File]::WriteAllBytes((Join-Path $folder '000000000000.toc.bin'), $cache)
    $source=Join-Path $root 'decoded.bin'
    $report=Join-Path $root 'report.txt'
    [IO.File]::WriteAllBytes($source,$full)
    $previous=$env:RPF9_TOC_DIR
    $env:RPF9_TOC_DIR=$toc
    try {
        Run-Check @('--import-decoded-toc',$game,'sample','0',$source,$report) 0
        $result=Get-Content -Raw $report
        if ($result -notmatch 'entries=3 names64=3 joaat32=2 ambiguousNames=0 ambiguousJoaats=1') { throw $result }
        $side=Join-Path $folder '000000000000.columns.bin'
        $before=(Get-ContentDigest $side)
        Run-Check @('--check-decoded-toc',$game,'sample','0',$report) 0
        if ((Get-Content -Raw $report) -notmatch 'joaat32=2.*ambiguousJoaats=1') { throw 'Restart lost auxiliary hashes' }
        $full[152]=42
        [IO.File]::WriteAllBytes($source,$full)
        Run-Check @('--import-decoded-toc',$game,'sample','0',$source,$report) 1
        if ((Get-ContentDigest $side) -ne $before) { throw 'Rejected import changed sidecar' }
        $changed=$full[0..63]
        $changed[50]=1
        [IO.File]::WriteAllBytes((Join-Path $game 'sample.rpf'),$changed)
        Run-Check @('--check-decoded-toc',$game,'sample','0',$report) 1
        Write-Output 'Decoded TOC import, restart, ambiguity and rejection passed'
    } finally { $env:RPF9_TOC_DIR=$previous }
} finally {
    $resolved=[IO.Path]::GetFullPath($root)
    $temp=[IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolved.StartsWith($temp,[StringComparison]::OrdinalIgnoreCase) -and (Split-Path $resolved -Leaf).StartsWith('vice80-smoke-') -and (Test-Path -LiteralPath $resolved)) {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}

