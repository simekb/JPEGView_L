# Prints why a process of JPEGView does not do what a test expects: crash entries of Windows or the stacks of all threads
param([Parameter(Mandatory)][Diagnostics.Process]$Process)
$Process.Refresh()
if ($Process.HasExited) {
	Write-Host "Process has exited with code 0x$($Process.ExitCode.ToString('X8'))"
	Start-Sleep -Seconds 2
	Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error', 'Windows Error Reporting'; StartTime = $Process.StartTime } -ErrorAction SilentlyContinue |
		ForEach-Object { Write-Host ($_.Message -replace '\s*\r?\n\s*', ' | ') }
	return
}
Write-Host "Process is running, title '$($Process.MainWindowTitle)', processor time $($Process.TotalProcessorTime)"
$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe"
if (Test-Path $cdb) {
	& $cdb -p $Process.Id -pv -y (Split-Path $Process.Path) -c '.lines; ~*kc 25; qd' 2>&1 | Select-Object -Last 220 | Out-Host
} else {
	Write-Host 'cdb.exe not found'
}
