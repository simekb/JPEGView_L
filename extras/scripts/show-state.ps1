# Prints why a process of JPEGView does not do what a test expects: the stack of the crash or the stacks of all threads.
# Windows writes the crash dumps (see .github/actions/crash-dumps).
param([Parameter(Mandatory)][Diagnostics.Process]$Process)
$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe"
$symbols = "$PSScriptRoot\..\..\src\JPEGView\bin\x64\Release"
if (-not (Test-Path $cdb)) { Write-Host 'cdb.exe not found'; return }
$Process.Refresh()
if ($Process.HasExited) {
	Write-Host "Process has exited with code 0x$($Process.ExitCode.ToString('X8'))"
	Start-Sleep -Seconds 3
	$dump = "$env:TEMP\jpv-dumps\JPEGView.exe.$($Process.Id).dmp"
	if (-not (Test-Path $dump)) { Write-Host 'No crash dump'; return }
	$out = & $cdb -z $dump -y $symbols -c '.lines; .exr -1; .ecxr; k 40; q' 2>&1
} else {
	Write-Host "Process is running, title '$($Process.MainWindowTitle)', processor time $($Process.TotalProcessorTime)"
	$out = & $cdb -p $Process.Id -pv -y $symbols -c '.lines; ~*kc 25; qd' 2>&1
}
$out | Where-Object { $_ -notmatch 'NatVis|Extension|Nuget|^\s*$' } | Select-Object -Last 220 | ForEach-Object { Write-Host "  $_" }
