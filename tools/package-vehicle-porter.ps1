param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [Parameter(Mandatory=$true)][string]$OutputDirectory
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$exe=(Resolve-Path -LiteralPath $Executable).Path
$out=[IO.Path]::GetFullPath($OutputDirectory)
$name='ViceWalker-VehiclePorter-Phase4-private-win64'
$stage=Join-Path $out $name
$zip=Join-Path $out "$name.zip"
if((Test-Path -LiteralPath $stage) -or (Test-Path -LiteralPath $zip)) {throw 'Choose a new output directory'}
[IO.Directory]::CreateDirectory($stage) | Out-Null
foreach($d in 'data','docs','tools','licenses') {[IO.Directory]::CreateDirectory((Join-Path $stage $d)) | Out-Null}
Copy-Item -LiteralPath $exe -Destination (Join-Path $stage 'ViceWalker.exe')
$nativeHelper=Join-Path (Split-Path $exe) 'vicewalker-vehicle-native.exe'
if(!(Test-Path -LiteralPath $nativeHelper -PathType Leaf)) {throw 'Native vehicle helper missing'}
Copy-Item -LiteralPath $nativeHelper -Destination $stage
foreach($file in 'bone_names.tsv','hair.bin','places.bin','plants.bin','pso_names.json','ptfx_behaviour_members.tsv','rpf9_names.tsv','weathermaps.bin') {
    Copy-Item -LiteralPath (Join-Path $root "data/$file") -Destination (Join-Path $stage "data/$file")
}
foreach($file in 'VEHICLE_PORTER_PHASE4_RESEARCH.md','VEHICLE_PORTER_PHASE4_VALIDATION.md','VEHICLE_PORTER_PHASE4_BENCHMARK.md','VEHICLE_PORTER_NATIVE_GUIDE.md','VEHICLE_PORTER_NATIVE_RESEARCH.md','VEHICLE_PORTER_NATIVE_VALIDATION.md','VEHICLE_PORTER_PHASE2_RESEARCH.md','VEHICLE_PORTER_PHASE2_VALIDATION.md','PED_PORTER_PLAN.md','VEHICLE_PORTER_GUIDE.md','VEHICLE_PORTER_RESEARCH.md','VEHICLE_PORTER_VALIDATION.md','VEHICLE_PORTER_PROGRESS.md','CHANGELOG.md','ROADMAP.md','project/LIMITATIONS.md') {
    Copy-Item -LiteralPath (Join-Path $root "docs/$file") -Destination (Join-Path $stage "docs/$file")
}
foreach($file in 'vehicle_porter_blender.py','vehicle_porter_bridge.py','vehicle_porter_bake.py') {
    Copy-Item -LiteralPath (Join-Path $root "tools/$file") -Destination (Join-Path $stage "tools/$file")
}
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination $stage
& (Join-Path $root 'tools/package-licenses.ps1') -Destination (Join-Path $stage 'licenses')
$cgltf=Get-Content -Raw (Join-Path $root 'third_party/cgltf/cgltf.h')
$match=[regex]::Match($cgltf,'(?s)/\* cgltf is distributed under MIT license:.*?\*/')
if(!$match.Success) {throw 'cgltf notice missing'}
[IO.File]::WriteAllText((Join-Path $stage 'licenses/cgltf.txt'),$match.Value)
Copy-Item -LiteralPath (Join-Path $root 'docs/NOTICES.md') -Destination (Join-Path $stage 'licenses')
Copy-Item -LiteralPath (Join-Path $root 'third_party/miniz/LICENSE') -Destination (Join-Path $stage 'licenses/miniz-MIT.txt')
Copy-Item -LiteralPath (Join-Path $root 'third_party/miniz/UPSTREAM.txt') -Destination (Join-Path $stage 'licenses/miniz-UPSTREAM.txt')
$readme = "# ViceWalker Vehicle Porter - private Windows candidate`r`n`r`nExtract the entire folder and run ViceWalker.exe. Open Tools > Vehicle Porter Studio or use the button in Vehicles. See docs/VEHICLE_PORTER_NATIVE_GUIDE.md for direct YFT/YTD import and docs/VEHICLE_PORTER_GUIDE.md for other formats. FBX/BLEND import requires separately installed Blender. Native game export is disabled. Use only authorized assets. This candidate is experimental."
[IO.File]::WriteAllText((Join-Path $stage 'README.md'),$readme)
Compress-Archive -LiteralPath $stage -DestinationPath $zip -CompressionLevel Optimal
$hash=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText("$zip.sha256","$hash  $name.zip"+[Environment]::NewLine,[Text.Encoding]::ASCII)
Write-Output $zip
