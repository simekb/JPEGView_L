# Opens the sample images in JPEGView, checks that each one is really displayed, and saves screenshots.
# All samples show a gold disc in the center (see extras/test-images/generate.py).
# -LogScreenshots also writes the screenshots of the user interface to the output (JPEG, base64).
param([Parameter(Mandatory)][string]$Exe, [Parameter(Mandatory)][string]$OutDir, [switch]$LogScreenshots)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing, System.Windows.Forms

$Exe = (Resolve-Path $Exe).Path
$OutDir = (New-Item -ItemType Directory -Force $OutDir).FullName
$bounds = [Windows.Forms.Screen]::PrimaryScreen.Bounds

function Test-Image([string]$Path, [bool]$ExpectImage) {
	$name = Split-Path -Leaf $Path
	# A folder for each image, so that nothing else is loaded by the read-ahead
	$dir = (New-Item -ItemType Directory -Force (Join-Path ([IO.Path]::GetTempPath()) "jpv-smoke-$PID/$name")).FullName
	Copy-Item $Path $dir
	$p = Start-Process $Exe -ArgumentList "`"$dir\$name`"" -PassThru
	$good = $false
	$state = 'no window'
	# Poll: a good image is accepted as soon as it is visible, everything else is judged after 8 seconds
	foreach ($i in 1..16) {
		Start-Sleep -Milliseconds 500
		$p.Refresh()
		if ($p.HasExited) { $state = "exited with code $($p.ExitCode)"; $good = $false; & "$PSScriptRoot/show-state.ps1" $p; break }
		if (-not $p.MainWindowTitle) { continue }
		$shot = [Drawing.Bitmap]::new($bounds.Width, $bounds.Height)
		$g = [Drawing.Graphics]::FromImage($shot)
		$g.CopyFromScreen($bounds.Location, [Drawing.Point]::Empty, $bounds.Size)
		$g.Dispose()
		$c = $shot.GetPixel($bounds.Width / 2, $bounds.Height / 2)
		$shot.Save("$OutDir/$name.png", [Drawing.Imaging.ImageFormat]::Png)
		$shot.Dispose()
		$gold = $c.R -gt 180 -and $c.G -gt 140 -and $c.B -lt 100
		$state = "center $($c.R),$($c.G),$($c.B), title '$($p.MainWindowTitle)'"
		$good = $gold -eq $ExpectImage
		if ($gold) { break }
		if (-not $ExpectImage -and $i -ge 6) { break }
	}
	# A refused image must not keep a thread busy forever
	if ($good -and -not $ExpectImage) {
		$p.Refresh(); $before = $p.TotalProcessorTime
		Start-Sleep -Seconds 1
		$p.Refresh(); $busy = ($p.TotalProcessorTime - $before).TotalMilliseconds
		if ($busy -gt 500) { $good = $false; $state += ", still busy ($busy ms per second)" }
	}
	if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
	Write-Host "$(if ($good) { 'ok  ' } else { 'FAIL' }) $name - $state"
	return $good
}

# The first start on a new machine can take more than 10 seconds: virus scan, and Windows on ARM translates the program
$watch = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process $Exe -ArgumentList "`"$((Resolve-Path "$PSScriptRoot/../test-images/test.bmp").Path)`"" -PassThru
while ($watch.Elapsed.TotalSeconds -lt 60 -and -not $p.HasExited -and -not $p.MainWindowTitle) { Start-Sleep -Milliseconds 100; $p.Refresh() }
Write-Host "First start: $($watch.Elapsed.TotalSeconds.ToString('0.0')) s"
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }

$failed = 0
foreach ($f in Get-ChildItem "$PSScriptRoot/../test-images" | Where-Object Extension -ne '.py' | Sort-Object Name) {
	if (-not (Test-Image $f.FullName $true)) { $failed++ }
}

# PSB whose RLE byte count table size is a multiple of 4 GiB: 32768 rows x 32768 channels x 4 bytes. Must be refused.
[byte[]]$psd = 0x38,0x42,0x50,0x53, 0,2, 0,0,0,0,0,0, 0x80,0, 0,0,0x80,0, 0,0,0,1, 0,8, 0,3, 0,0,0,0, 0,0,0,0,
	0,0,0,0,0,0,0,10, 0,0,0,0,0,0,0,0,0,0, 0,1
$bad = Join-Path ([IO.Path]::GetTempPath()) 'bad.psd'
[IO.File]::WriteAllBytes($bad, $psd + [byte[]]::new(64))
if (-not (Test-Image $bad $false)) { $failed++ }

# PSD with a resource block whose size leads back to the start of the same block
[byte[]]$psd = 0x38,0x42,0x50,0x53, 0,1, 0,0,0,0,0,0, 0,3, 0,0,0,16, 0,0,0,16, 0,8, 0,3, 0,0,0,0, 0,0,0,64,
	0x38,0x42,0x49,0x4D, 0,1, 0,0, 0xFF,0xFF,0xFF,0xF4
$bad = Join-Path ([IO.Path]::GetTempPath()) 'endless.psd'
[IO.File]::WriteAllBytes($bad, $psd + [byte[]]::new(64))
if (-not (Test-Image $bad $false)) { $failed++ }

# JPEG with a block that ends far behind the end of the file
$bad = Join-Path ([IO.Path]::GetTempPath()) 'marker.jpg'
[IO.File]::WriteAllBytes($bad, [byte[]](0xFF,0xD8,0xFF,0xE0,0xFF,0xF0) + [byte[]]::new(194))
if (-not (Test-Image $bad $false)) { $failed++ }

# Other names of the same formats
foreach ($names in ('test.heic', 'same.hif'), ('test.jpg', 'same.jpe'), ('anim.png', 'same.apng'), ('test.bmp', 'same.dib'), ('test.dng', 'same.srw')) {
	$copy = Join-Path ([IO.Path]::GetTempPath()) $names[1]
	Copy-Item "$PSScriptRoot/../test-images/$($names[0])" $copy
	if (-not (Test-Image $copy $true)) { $failed++ }
}

# Files that make the decoders of PNG and JPEG give up at the start and in the middle
foreach ($part in 'text.png', 'cut.png', 'cut.jpg') {
	$bad = Join-Path ([IO.Path]::GetTempPath()) $part
	[byte[]]$bytes = switch ($part) {
		'text.png' { [Text.Encoding]::ASCII.GetBytes('This is not an image') }
		'cut.png' { [IO.File]::ReadAllBytes("$PSScriptRoot/../test-images/anim.png")[0..99] }
		'cut.jpg' { [IO.File]::ReadAllBytes("$PSScriptRoot/../test-images/test.jpg")[0..99] }
	}
	[IO.File]::WriteAllBytes($bad, $bytes)
	if (-not (Test-Image $bad $false)) { $failed++ }
}

# Archives in a path with characters that are not in the code page of Windows
foreach ($ext in 'cbz', 'cb7') {
	$archive = Join-Path ([IO.Path]::GetTempPath()) ([regex]::Unescape("\u6f2b\u753b \u7b2c\u4e00\u5377.$ext"))
	Copy-Item "$PSScriptRoot/../test-images/test.$ext" $archive
	if (-not (Test-Image $archive $true)) { $failed++ }
}

# Archives without images, damaged ones, and one whose first file is empty
$temp = [IO.Path]::GetTempPath()
foreach ($ext in 'cbz', 'cb7') {
	[IO.File]::WriteAllBytes("$temp\cut.$ext", [IO.File]::ReadAllBytes("$PSScriptRoot/../test-images/test.$ext")[0..99])
	if (-not (Test-Image "$temp\cut.$ext" $false)) { $failed++ }
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
foreach ($name in 'text.cbz', 'first-empty.cbz') {
	Remove-Item "$temp\$name" -ErrorAction SilentlyContinue
	$zip = [IO.Compression.ZipFile]::Open("$temp\$name", 'Create')
	if ($name -eq 'text.cbz') {
		[void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $PSCommandPath, 'readme.txt')
	} else {
		[void]$zip.CreateEntry('1.png')
		[void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, (Resolve-Path "$PSScriptRoot/../test-images/test.png"), '2.png')
	}
	$zip.Dispose()
	if (-not (Test-Image "$temp\$name" ($name -eq 'first-empty.cbz'))) { $failed++ }
}

# SVG files must not open other files, and must not crash because of their structure
$svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 120">{0}</svg>'
$png = (Resolve-Path "$PSScriptRoot/../test-images/test.png").Path
$badSvgs = @{
	'external.svg' = $svg -f "<image width='160' height='120' href='$png'/>"
	'deep.svg' = $svg -f (('<g>' * 100000) + ('</g>' * 100000))
}
foreach ($name in $badSvgs.Keys) {
	$bad = Join-Path ([IO.Path]::GetTempPath()) $name
	[IO.File]::WriteAllText($bad, $badSvgs[$name])
	if (-not (Test-Image $bad $false)) { $failed++ }
}

# ---- User interface: navigation panel, context menu, adjustment panel and command search, in Chinese
Add-Type -Namespace Smoke -Name Win32 -MemberDefinition @'
[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassName(IntPtr hWnd, System.Text.StringBuilder s, int n);
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr hWnd, int[] rect);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, int[] rect);
[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr hWnd, int[] point);
[DllImport("user32.dll")] public static extern void mouse_event(uint flags, int dx, int dy, uint data, IntPtr extra);
'@

function Get-Screen {
	$shot = [Drawing.Bitmap]::new($bounds.Width, $bounds.Height)
	$g = [Drawing.Graphics]::FromImage($shot)
	$g.CopyFromScreen($bounds.Location, [Drawing.Point]::Empty, $bounds.Size)
	$g.Dispose()
	return $shot
}

function Save-Screen([string]$Name) {
	$shot = Get-Screen
	$shot.Save("$OutDir/ui-$Name.png", [Drawing.Imaging.ImageFormat]::Png)
	if ($LogScreenshots) {
		$stream = [IO.MemoryStream]::new()
		$shot.Save($stream, [Drawing.Imaging.ImageFormat]::Jpeg)
		$text = [Convert]::ToBase64String($stream.ToArray())
		for ($i = 0; $i -lt $text.Length; $i += 4000) {
			Write-Host "SHOT $Name $($text.Substring($i, [Math]::Min(4000, $text.Length - $i)))"
		}
	}
	$shot.Dispose()
}

function Test-That([string]$What, [bool]$Good, [string]$Details = '') {
	Write-Host "$(if ($Good) { 'ok  ' } else { 'FAIL' }) ui: $What $Details"
	if (-not $Good) { $script:failed++ }
}

function Send-Keys([string]$Keys) { [Windows.Forms.SendKeys]::SendWait($Keys); Start-Sleep -Milliseconds 700 }

# Slow machines need more than the time in Send-Keys
function Wait-Menu {
	foreach ($i in 1..50) { if ([Smoke.Win32]::FindWindow('#32768', [NullString]::Value) -ne [IntPtr]::Zero) { break }; Start-Sleep -Milliseconds 100 }
	Start-Sleep -Milliseconds 500
}

# Other programs can take the focus on a new machine, and Windows often ignores SetForegroundWindow then. A click on the title bar always works.
function Set-Active([IntPtr]$Window) {
	foreach ($i in 1..5) {
		[void][Smoke.Win32]::SetForegroundWindow($Window)
		Start-Sleep -Milliseconds 1000
		if ([Smoke.Win32]::GetForegroundWindow() -eq $Window) { return }
		$origin = [int[]]::new(2); [void][Smoke.Win32]::ClientToScreen($Window, $origin)
		[Windows.Forms.Cursor]::Position = [Drawing.Point]::new($origin[0] + 150, $origin[1] - 12)
		[Smoke.Win32]::mouse_event(2, 0, 0, 0, [IntPtr]::Zero)
		[Smoke.Win32]::mouse_event(4, 0, 0, 0, [IntPtr]::Zero)
		Start-Sleep -Milliseconds 500
	}
	Write-Host 'The window can not be activated'
}

function Get-ForegroundClass {
	$s = [Text.StringBuilder]::new(100)
	[void][Smoke.Win32]::GetClassName([Smoke.Win32]::GetForegroundWindow(), $s, 100)
	return $s.ToString()
}

$settings = New-Item -ItemType Directory -Force "$env:APPDATA/JPEGView"
Set-Content "$settings/JPEGView.ini" "[JPEGView]`r`nLanguage=zh`r`nShowFullScreen=false"
$dir = (New-Item -ItemType Directory -Force (Join-Path ([IO.Path]::GetTempPath()) "jpv-smoke-$PID/ui")).FullName
Copy-Item "$PSScriptRoot/../test-images/*.jpg", "$PSScriptRoot/../test-images/*.png" $dir
$first = (Get-ChildItem $dir | Select-Object -First 1).FullName
$p = Start-Process $Exe -ArgumentList "`"$first`"" -PassThru
foreach ($i in 1..20) { Start-Sleep -Milliseconds 500; $p.Refresh(); if ($p.MainWindowTitle) { break } }
$main = $p.MainWindowHandle
Set-Active $main

# The navigation panel is centered above the bottom edge and appears when the mouse is moved
function Show-Panel {
	$script:client = [int[]]::new(4); [void][Smoke.Win32]::GetClientRect($main, $client)
	$origin = [int[]]::new(2); [void][Smoke.Win32]::ClientToScreen($main, $origin)
	$script:centerX = $origin[0] + [int]($client[2] / 2)
	$script:panelY = $origin[1] + $client[3] - 24 - 50
	foreach ($i in 0..12) {
		[Windows.Forms.Cursor]::Position = [Drawing.Point]::new($centerX - 60 + 5 * $i, $panelY - 60 + 7 * $i)
		Start-Sleep -Milliseconds 40
	}
	Start-Sleep -Milliseconds 500
}
Show-Panel
$shot = Get-Screen
$c = $shot.GetPixel($centerX + 5, $panelY + 3)
$shot.Dispose()
Save-Screen 'panel'
Test-That 'navigation panel is dark' ($c.R -lt 80 -and $c.G -lt 80 -and $c.B -lt 80) "$($c.R),$($c.G),$($c.B)"

Send-Keys '+{F10}'
Wait-Menu
Save-Screen 'menu'
$menuRect = [int[]]::new(4); [void][Smoke.Win32]::GetWindowRect([Smoke.Win32]::FindWindow('#32768', [NullString]::Value), $menuRect)
$shot = Get-Screen
$c = $shot.GetPixel($menuRect[0] + 5, [Math]::Max(0, $menuRect[1]) + 8)
$shot.Dispose()
Test-That 'context menu is dark' ($c.R -lt 80 -and $c.G -lt 80 -and $c.B -lt 80) "$($c.R),$($c.G),$($c.B)"
Test-That 'context menu opens' ([Smoke.Win32]::FindWindow('#32768', [NullString]::Value) -ne [IntPtr]::Zero)
Send-Keys '{ESC}'
Test-That 'Esc closes only the context menu' ([Smoke.Win32]::FindWindow('#32768', [NullString]::Value) -eq [IntPtr]::Zero -and -not $p.HasExited)

# Button 'More' at the right end of the navigation panel
Show-Panel
[Windows.Forms.Cursor]::Position = [Drawing.Point]::new($centerX + 195, $panelY + 25)
Start-Sleep -Milliseconds 300
[Smoke.Win32]::mouse_event(2, 0, 0, 0, [IntPtr]::Zero)
[Smoke.Win32]::mouse_event(4, 0, 0, 0, [IntPtr]::Zero)
Start-Sleep -Milliseconds 700
Test-That 'button opens the menu' ([Smoke.Win32]::FindWindow('#32768', [NullString]::Value) -ne [IntPtr]::Zero)
Send-Keys '{UP}{UP}{UP}{RIGHT}'
Wait-Menu
Save-Screen 'more'
Send-Keys '{ESC}{ESC}'

Send-Keys 'e'
Show-Panel
Save-Screen 'adjust'
Test-That 'window gets wide enough for the adjustment panel' ($client[2] -ge 880) "$($client[2])"
Send-Keys 'e'
Send-Keys '{F2}'
Show-Panel
Save-Screen 'info'
Send-Keys '{F2}'
Send-Keys '^k'
Send-Keys 'perspective'
Send-Keys '~'
Save-Screen 'perspective'
Send-Keys '{ESC}'

# Settings window: background color with the menu, file name with the switch
function Get-Ini { Get-Content "$settings/JPEGView.ini" -Raw }
Send-Keys '^,'
Save-Screen 'settings'
Test-That 'settings window opens' ((Get-ForegroundClass) -eq '#32770' -and [Smoke.Win32]::GetForegroundWindow() -ne $main)
Send-Keys '{TAB}{DOWN}{DOWN} '
Save-Screen 'settings-menu'
Send-Keys '{DOWN}{DOWN}{DOWN}~'
Test-That 'setting is saved' ((Get-Ini) -match 'BackgroundColor=128 128 128')
Send-Keys '{DOWN}{DOWN}{DOWN} '
Test-That 'switch is saved' ((Get-Ini) -match 'ShowFileName=true')
Save-Screen 'settings-live'
Send-Keys ' '
Test-That 'switch can be turned off' ((Get-Ini) -match 'ShowFileName=false')
Send-Keys '+{TAB}{DOWN}{DOWN}{TAB}'
Save-Screen 'settings-image'
# Decodes the image again and changes the zoom mode while the window is open
Send-Keys '{DOWN}{DOWN}{DOWN}{DOWN} '
Test-That 'color management is saved' ((Get-Ini) -match 'UseEmbeddedColorProfiles=false') "$([regex]::Match((Get-Ini), 'UseEmbedded.*'))"
Send-Keys '{HOME} '
Save-Screen 'settings-zoom'
Send-Keys '{UP}~' # last item of the menu
Test-That 'zoom mode is saved' ((Get-Ini) -match 'AutoZoomMode=None') "$([regex]::Match((Get-Ini), 'AutoZoomMode=.*'))"
Save-Screen 'settings-none'
Send-Keys '{ESC}'
$p.Refresh()
Test-That 'Esc closes only the settings window' (-not $p.HasExited -and [Smoke.Win32]::GetForegroundWindow() -eq $main)
Save-Screen 'settings-closed'

Send-Keys '^k'
Save-Screen 'search'
Test-That 'command search opens' ((Get-ForegroundClass) -eq '#32770' -and [Smoke.Win32]::GetForegroundWindow() -ne $main)
Send-Keys 'zoom'
Save-Screen 'search-zoom'
Send-Keys '{ESC}'
$p.Refresh()
Test-That 'Esc closes only the command search' (-not $p.HasExited -and [Smoke.Win32]::GetForegroundWindow() -eq $main)
Send-Keys '^k'
Send-Keys 'qqqq~'
Save-Screen 'search-none'
Test-That 'no match does not execute anything' (-not $p.HasExited)
Send-Keys '{ESC}'
# The English command name works in all languages
Send-Keys '^k'
Send-Keys 'exit'
Send-Keys '~'
Test-That 'found command is executed' ($p.WaitForExit(3000))
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }

# Transparent SVG with text in a font without Chinese characters
$text = "<circle cx='80' cy='75' r='35' fill='gold' fill-opacity='0.8'/><text x='12' y='28' font-family='Arial' font-size='20'>SVG \u4e2d\u6587 abc</text>"
[IO.File]::WriteAllText("$dir/text.svg", ($svg -f [regex]::Unescape($text)))
$p = Start-Process $Exe -ArgumentList "`"$dir\text.svg`"" -PassThru
$watch = [Diagnostics.Stopwatch]::StartNew()
while ($watch.Elapsed.TotalSeconds -lt 20 -and $p.MainWindowTitle -notlike '*text.svg*') { Start-Sleep -Milliseconds 100; $p.Refresh() }
$seconds = $watch.Elapsed.TotalSeconds.ToString('0.0')
Start-Sleep -Seconds 1
Save-Screen 'svg'
Test-That 'SVG with text is open' ($p.MainWindowTitle -like '*text.svg*') "after $seconds s, $($p.MainWindowTitle)"
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }

# ---- Saving: existing files are replaced completely or not at all
$dir = (New-Item -ItemType Directory -Force (Join-Path ([IO.Path]::GetTempPath()) "jpv-smoke-$PID/save")).FullName
$photo = "$dir\photo.jpg"
$target = "$dir\target.png"
$bmp = [Drawing.Bitmap]::new(320, 160)
$g = [Drawing.Graphics]::FromImage($bmp); $g.Clear([Drawing.Color]::Gold); $g.Dispose()
$bmp.Save($photo, [Drawing.Imaging.ImageFormat]::Jpeg)
$bmp.Dispose()
Set-Content $target 'old content'
function Get-Size([string]$Path) {
	try { $i = [Drawing.Image]::FromFile($Path); "$($i.Width)x$($i.Height)"; $i.Dispose() } catch { 'no image' }
}
function Test-NoTempFiles([string]$When) {
	$names = (Get-ChildItem $dir | Sort-Object Name).Name -join ' '
	Test-That "no temporary files $When" ($names -eq 'photo.jpg target.png') $names
}
function Save-As([string]$Path) {
	Send-Keys '^s'
	# The dialog of Windows needs some seconds the first time, keys sent before are lost
	foreach ($i in 1..60) { if ([Smoke.Win32]::GetForegroundWindow() -ne $p.MainWindowHandle) { break }; Start-Sleep -Milliseconds 250 }
	Start-Sleep -Milliseconds 2500
	Save-Screen 'save-dialog'
	Send-Keys "$Path~"
	Send-Keys '%y' # replace the existing file
	Start-Sleep -Milliseconds 1500
}
$p = Start-Process $Exe -ArgumentList "`"$photo`"" -PassThru
foreach ($i in 1..20) { Start-Sleep -Milliseconds 500; $p.Refresh(); if ($p.MainWindowTitle) { break } }
Set-Active $p.MainWindowHandle
Test-That 'photo is open' ([Smoke.Win32]::GetForegroundWindow() -eq $p.MainWindowHandle) $p.MainWindowTitle
if (-not $p.MainWindowTitle) { & "$PSScriptRoot/show-state.ps1" $p }

Send-Keys 'r'
Save-Screen 'save-rotate'
Send-Keys '~'
Start-Sleep -Milliseconds 1000
Test-That 'lossless rotation replaces the file' ((Get-Size $photo) -eq '160x320') (Get-Size $photo)
Save-As $target
Test-That 'saving replaces the file' ((Get-Size $target) -eq '160x320') (Get-Size $target)
Test-NoTempFiles 'after saving'

# Another program has the files open
$hashes = (Get-FileHash $photo, $target).Hash -join ' '
$locks = $photo, $target | ForEach-Object { [IO.File]::Open($_, 'Open', 'Read', 'Read') }
Send-Keys 'r'
Send-Keys '~'
Start-Sleep -Milliseconds 1000
Save-Screen 'save-failed'
Send-Keys '~' # error message
Save-As $target
Send-Keys '~'
$locks | ForEach-Object { $_.Dispose() }
Test-That 'files are unchanged when they can not be replaced' ($hashes -eq ((Get-FileHash $photo, $target).Hash -join ' '))
Test-NoTempFiles 'after errors'
if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }

if ($failed) { throw "$failed check(s) failed" }
