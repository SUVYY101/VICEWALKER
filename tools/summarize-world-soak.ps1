param([Parameter(Mandatory=$true)][string]$Directory)
$ErrorActionPreference = 'Stop'
$lines = Get-Content (Join-Path $Directory 'world-soak.csv')
$rows = @($lines | Where-Object { $_ -notlike '#*' } | ConvertFrom-Csv)
$watch = @(Import-Csv (Join-Path $Directory 'watchdog.csv'))
if (!$rows.Count) { throw 'No world samples found.' }
function Get-RangeSummary([string]$Name) {
    $values = @($rows | ForEach-Object { [double]$_.$Name })
    $range = $values | Measure-Object -Minimum -Maximum -Average
    [pscustomobject]@{ metric=$Name; first=$values[0]; last=$values[-1]; minimum=$range.Minimum; maximum=$range.Maximum; average=[math]::Round($range.Average,2) }
}
[pscustomobject]@{
    samples=$rows.Count
    duration_seconds=[double]$rows[-1].seconds
    maximum_stage=[int](($rows | ForEach-Object { [int]$_.stage } | Measure-Object -Maximum).Maximum)
    watchdog_samples=$watch.Count
    thermal_samples=@($watch | Where-Object thermal_sensor_available -eq '1').Count
    completion=@($lines | Where-Object { $_ -like '#*' })
    watchdog=(Get-Content (Join-Path $Directory 'watchdog-result.txt') -Raw -ErrorAction SilentlyContinue)
    metrics=@('private_bytes','working_set_bytes','handles','local_vram_bytes','world_cpu_ms','waiting','failed' | ForEach-Object { Get-RangeSummary $_ })
} | ConvertTo-Json -Depth 5
