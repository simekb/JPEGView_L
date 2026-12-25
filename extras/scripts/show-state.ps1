# Prints why a process of JPEGView does not do what a test expects: crash entries of Windows or the stacks of all threads
# If it has ended and its arguments are given, it is started again in the debugger.
param([Parameter(Mandatory)][Diagnostics.Process]$Process, [string]$Exe, [string]$Arguments)
$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe"
$Process.Refresh()
if ($Process.HasExited) {
	Write-Host "Process has exited with code 0x$($Process.ExitCode.ToString('X8'))"
	Start-Sleep -Seconds 2
	Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error', 'Windows Error Reporting'; StartTime = $Process.StartTime } -ErrorAction SilentlyContinue |
		ForEach-Object { Write-Host ($_.Message -replace '\s*\r?\n\s*', ' | ') }
	if ($Exe -and (Test-Path $cdb)) {
		$log = [IO.Path]::GetTempFileName()
		$debugger = Start-Process $cdb -ArgumentList "-g -G -xd av -y `"$(Split-Path $Exe)`" -logo $log -c `".exr -1; kc 40; q`" `"$Exe`" $Arguments" -PassThru
		if (-not $debugger.WaitForExit(20000)) { $debugger.Kill($true) }
		Get-Content $log | Where-Object { $_ -notmatch 'NatVis|ModLoad|Extension' } | Select-Object -Last 70 | Out-Host
	}
	return
}
Write-Host "Process is running, title '$($Process.MainWindowTitle)', processor time $($Process.TotalProcessorTime)"
if (Test-Path $cdb) {
	& $cdb -p $Process.Id -pv -y (Split-Path $Process.Path) -c '.lines; ~*kc 25; qd' 2>&1 | Select-Object -Last 220 | Out-Host
} else {
	Write-Host 'cdb.exe not found'
}
