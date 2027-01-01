param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [Parameter(Mandatory=$true)][string]$OutputDirectory,
    [int]$StartupSeconds = 420,
    [int]$MaximumPrivateGiB = 20,
    [int]$MaximumTemperatureC = 90
)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath $Executable).Path
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$out = (Resolve-Path -LiteralPath $OutputDirectory).Path
$report = Join-Path $out 'world-soak.csv'
$watch = Join-Path $out 'watchdog.csv'
if(Test-Path -LiteralPath $report) { throw 'Use a new output directory for each run.' }
$previous = $env:VICEWALKER_WORLD_SOAK
$env:VICEWALKER_WORLD_SOAK = $report
try {
    $process = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -WindowStyle Hidden -PassThru -ArgumentList @('--world-tile','all','--world-cam','-1100,-1130,960,46,-31','--size','1280x800')
} finally { $env:VICEWALKER_WORLD_SOAK = $previous }
$start = Get-Date
$lastProgress = $start
$lastLength = 0
$reason = 'process exited'
'seconds,private_bytes,working_set_bytes,handles,cpu_seconds,max_sensor_c,thermal_sensor_available' | Set-Content $watch
try {
    while(!$process.HasExited) {
        Start-Sleep -Seconds 10
        $process.Refresh()
        if($process.HasExited) { break }
        $now = Get-Date
        $elapsed = ($now-$start).TotalSeconds
        $length = if(Test-Path -LiteralPath $report) { (Get-Item -LiteralPath $report).Length } else { 0 }
        if($length -gt $lastLength) { $lastLength=$length; $lastProgress=$now }
        $temperatures = @()
        try {
            $sensors = Get-CimInstance -Namespace root/LibreHardwareMonitor -ClassName Sensor -OperationTimeoutSec 3 -ErrorAction Stop
            $temperatures = @($sensors | Where-Object { $_.SensorType -eq 'Temperature' -and $_.Name -match 'CPU|GPU|Core|Package|Hot Spot' } | ForEach-Object { [double]$_.Value })
        } catch {}
        $maxTemp = if($temperatures.Count) { ($temperatures | Measure-Object -Maximum).Maximum } else { '' }
        '{0:F1},{1},{2},{3},{4:F1},{5},{6}' -f $elapsed,$process.PrivateMemorySize64,$process.WorkingSet64,$process.HandleCount,$process.CPU,$maxTemp,([int]($temperatures.Count -gt 0)) | Add-Content $watch
        if($temperatures.Count -and $maxTemp -ge $MaximumTemperatureC) { $reason='temperature limit'; break }
        if($process.PrivateMemorySize64 -gt $MaximumPrivateGiB*1GB) { $reason='memory limit'; break }
        if($length -eq 0 -and $elapsed -gt $StartupSeconds) { $reason='startup timeout'; break }
        if($length -gt 0 -and ($now-$lastProgress).TotalSeconds -gt 90) { $reason='heartbeat stalled'; break }
        if($elapsed -gt ($StartupSeconds+3900)) { $reason='duration watchdog'; break }
    }
} finally {
    $process.Refresh()
    if(!$process.HasExited) {
        $process.CloseMainWindow() | Out-Null
        if(!$process.WaitForExit(15000)) { $process.Kill(); $process.WaitForExit() }
    }
    "Reason: $reason; exit code: $($process.ExitCode); elapsed seconds: $([math]::Round(((Get-Date)-$start).TotalSeconds,1))" | Set-Content (Join-Path $out 'watchdog-result.txt')
}
