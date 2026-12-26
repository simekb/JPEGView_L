# For test machines: a new Windows 11 shows its welcome page, the start menu or notes on top of all windows, at any time in the
# first minutes. Closes what covers the center of the screen until this is the desktop or an ordinary window for 6 seconds.
param([int]$Seconds = 120)
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type -Namespace Desktop -Name Win32 -MemberDefinition @'
[DllImport("user32.dll")] public static extern IntPtr WindowFromPoint(long point);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
'@
$bounds = [Windows.Forms.Screen]::PrimaryScreen.Bounds
$center = ([long][int]($bounds.Height / 2) -shl 32) -bor [int]($bounds.Width / 2)
$end = (Get-Date).AddSeconds($Seconds)
$clear = 0
$last = ''
while ((Get-Date) -lt $end) {
	[uint32]$id = 0
	[void][Desktop.Win32]::GetWindowThreadProcessId([Desktop.Win32]::WindowFromPoint($center), [ref]$id)
	$process = Get-Process -Id $id -ErrorAction SilentlyContinue
	if ($process.Name -ne $last) { $last = $process.Name; Write-Host "Center of the screen: $last" }
	if ($process.Name -match 'WWAHost|ExperienceHost|OOBE|SearchHost|SearchApp|ApplicationFrameHost|SystemSettings|Widgets') {
		$clear = 0
		# The start menu and others close by themselves with Esc, the welcome page does not
		[Windows.Forms.SendKeys]::SendWait('{ESC}')
		Start-Sleep -Seconds 1
		if ($process.Name -match 'WWAHost|OOBE|ApplicationFrameHost|SystemSettings') { Stop-Process -InputObject $process -Force -ErrorAction Continue }
	} elseif (++$clear -ge 6) {
		Write-Host 'The desktop is free'
		return
	}
	Start-Sleep -Seconds 1
}
Write-Host "Still covered by $last"
