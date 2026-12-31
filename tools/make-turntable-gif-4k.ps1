param(
    [Parameter(Mandatory=$true)][string]$Ffmpeg,
    [Parameter(Mandatory=$true)][string]$FrameDirectory,
    [Parameter(Mandatory=$true)][string]$OutputFile
)
$ErrorActionPreference='Stop'
$frames=@(Get-ChildItem -LiteralPath $FrameDirectory -Filter 'toros_turn_*.png' -File)
if($frames.Count -ne 48) { throw "Expected 48 Toros frames." }
$palette=Join-Path ([IO.Path]::GetTempPath()) ("vicewalker-palette-"+[guid]::NewGuid()+".png")
$inputPattern=Join-Path $FrameDirectory 'toros_turn_%03d.png'
try {
    & $Ffmpeg -hide_banner -loglevel error -y -threads 2 -filter_threads 2 -framerate 12 -i $inputPattern -vf 'palettegen=stats_mode=diff' -frames:v 1 $palette
    if($LASTEXITCODE) { throw "Palette generation failed." }
    & $Ffmpeg -hide_banner -loglevel error -y -threads 2 -filter_complex_threads 2 -framerate 12 -i $inputPattern -i $palette -filter_complex 'paletteuse=dither=bayer:bayer_scale=3:diff_mode=rectangle' -gifflags '+offsetting+transdiff' -loop 0 $OutputFile
    if($LASTEXITCODE) { throw "GIF encoding failed." }
} finally {
    if(Test-Path -LiteralPath $palette) { Remove-Item -LiteralPath $palette }
}
