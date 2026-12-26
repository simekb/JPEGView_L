# Compares two versions of JPEGView: time from the start of the program until the image is visible, time for paging through
# ten images, and memory. The images come from speed-images.py. Other programs must not be in front of the window.
param([Parameter(Mandatory)][string]$Old, [Parameter(Mandatory)][string]$New, [Parameter(Mandatory)][string]$Images, [int]$Runs = 5)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -Namespace Speed -Name Win32 -MemberDefinition @'
[DllImport("user32.dll")] public static extern IntPtr GetDC(IntPtr hWnd);
[DllImport("gdi32.dll")] public static extern int GetPixel(IntPtr hdc, int x, int y);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);
public static bool IsGold(IntPtr hdc, int x, int y) {
	int c = GetPixel(hdc, x, y);
	return (c & 255) > 180 && (c >> 8 & 255) > 140 && (c >> 16 & 255) < 110;
}
// Returns the time in ms, -1 if nothing is visible after the given time
public static double WaitForGold(System.Diagnostics.Stopwatch watch, int x, int y, int max, bool gold = true) {
	IntPtr hdc = GetDC(IntPtr.Zero);
	while (watch.ElapsedMilliseconds < max) {
		if (IsGold(hdc, x, y) == gold) return watch.Elapsed.TotalMilliseconds;
		System.Threading.Thread.Sleep(2);
	}
	return -1;
}
'@
$screen = [Windows.Forms.Screen]::PrimaryScreen.Bounds
$x = [int]($screen.Width / 2); $y = [int]($screen.Height / 2)
$hdc = [Speed.Win32]::GetDC([IntPtr]::Zero)
$settings = New-Item -ItemType Directory -Force "$env:APPDATA/JPEGView"
Set-Content "$settings/JPEGView.ini" "[JPEGView]`r`nShowFullScreen=false`r`nSingleInstance=false"

function Stop-Viewer($p) {
	$p.Refresh(); $memory = $p.PeakWorkingSet64 / 1MB
	$p.Kill(); $p.WaitForExit()
	while ([Speed.Win32]::IsGold($hdc, $x, $y)) { Start-Sleep -Milliseconds 20 }
	Start-Sleep -Milliseconds 200
	return $memory
}
function Measure-Open([string]$Exe, [string]$File) {
	$watch = [Diagnostics.Stopwatch]::StartNew()
	$p = [Diagnostics.Process]::Start($Exe, "`"$File`"")
	$time = [Speed.Win32]::WaitForGold($watch, $x, $y, 15000)
	return $time, (Stop-Viewer $p)
}
# Shows nine more images, presses the key for the next one as soon as an image is visible. Returns the time per image.
function Measure-Paging([string]$Exe) {
	$p = [Diagnostics.Process]::Start($Exe, "`"$Images\pages\00.jpg`"")
	Start-Sleep -Seconds 4
	$p.Refresh()
	$watch = [Diagnostics.Stopwatch]::StartNew()
	foreach ($i in 1..9) {
		[void][Speed.Win32]::PostMessage($p.MainWindowHandle, 0x100, [IntPtr]0x22, [IntPtr]1) # Page down
		$time = [Speed.Win32]::WaitForGold($watch, $x, $y, 15000, ($i % 2 -eq 1))
		if ($time -lt 0) { break }
	}
	return ($time / 9), (Stop-Viewer $p)
}
function Get-Median($values) { $s = @($values | Sort-Object); return $s[[int][Math]::Floor($s.Count / 2)] }

Write-Host "$env:NUMBER_OF_PROCESSORS processors, screen $($screen.Width)x$($screen.Height)"
Write-Host ('{0,-26}{1,10}{2,10}{3,8}   {4,8}{5,8}   {6}' -f 'median of ' , 'old ms', 'new ms', 'new/old', 'old MB', 'new MB', 'first run: old / new')
# Alone in a folder, and one between others, which are loaded in advance
$names = @(Get-ChildItem $Images -File | Sort-Object Name | ForEach-Object {
	[void](New-Item -ItemType Directory -Force "$Images\alone\$($_.Name)")
	Copy-Item $_.FullName "$Images\alone\$($_.Name)"
	"alone\$($_.Name)\$($_.Name)"
}) + 'photo.jpg', 'small.jpg', 'pages\09.jpg', 'paging'
foreach ($name in $names) {
	$first = @{}
	$times = @{ old = @(); new = @() }; $memory = @{ old = @(); new = @() }
	# The first run only fills the caches of Windows, except for the time of the very first text
	foreach ($run in 0..$Runs) {
		foreach ($which in 'old', 'new') {
			if ($run -gt 0 -and $first[$which] -lt 0) { continue }
			$exe = if ($which -eq 'old') { $Old } else { $New }
			$r = if ($name -eq 'paging') { Measure-Paging $exe } else { Measure-Open $exe "$Images\$name" }
			if ($run -gt 0) { $times[$which] += $r[0]; $memory[$which] += $r[1] }
			else { $first[$which] = $r[0] }
		}
	}
	foreach ($which in 'old', 'new') { if ($first[$which] -lt 0) { $times[$which] = @([double]::NaN); $memory[$which] = @(0) } }
	$o = Get-Median $times.old; $n = Get-Median $times.new
	Write-Host ('{0,-26}{1,10:0}{2,10:0}{3,8:0.00}   {4,8:0}{5,8:0}   {6:0} / {7:0}' -f ($name -replace '^alone.*\\', ''), $o, $n, ($n / $o), (Get-Median $memory.old), (Get-Median $memory.new), $first.old, $first.new)
}
