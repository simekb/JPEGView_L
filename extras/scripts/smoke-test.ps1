# Opens generated images in JPEGView, checks that it shows them and does not crash, and saves screenshots.
param([Parameter(Mandatory)][string]$Exe, [Parameter(Mandatory)][string]$OutDir)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing, System.Windows.Forms

$Exe = (Resolve-Path $Exe).Path
$OutDir = (New-Item -ItemType Directory -Force $OutDir).FullName
$images = (New-Item -ItemType Directory -Force (Join-Path ([IO.Path]::GetTempPath()) "jpv-smoke-$PID")).FullName

$bmp = [Drawing.Bitmap]::new(640, 480)
$g = [Drawing.Graphics]::FromImage($bmp)
$g.Clear([Drawing.Color]::SteelBlue)
$g.FillEllipse([Drawing.Brushes]::Gold, 170, 90, 300, 300)
$g.Dispose()
$bmp.Save("$images/test.png", [Drawing.Imaging.ImageFormat]::Png)
$bmp.Save("$images/test.jpg", [Drawing.Imaging.ImageFormat]::Jpeg)
$bmp.Dispose()

# PSB whose RLE byte count table size is a multiple of 4 GiB: 32768 rows x 32768 channels x 4 bytes. Must be refused.
[byte[]]$psd = 0x38,0x42,0x50,0x53, 0,2, 0,0,0,0,0,0, 0x80,0, 0,0,0x80,0, 0,0,0,1, 0,8, 0,3, 0,0,0,0, 0,0,0,0,
	0,0,0,0,0,0,0,10, 0,0,0,0,0,0,0,0,0,0, 0,1
[IO.File]::WriteAllBytes("$images/bad.psd", $psd + [byte[]]::new(64))

$failed = $false
foreach ($name in 'test.png', 'test.jpg', 'bad.psd') {
	$p = Start-Process $Exe -ArgumentList "`"$images\$name`"" -PassThru
	Start-Sleep -Seconds 5
	$p.Refresh()
	if ($p.HasExited) {
		Write-Host "FAIL $name - exited with code $($p.ExitCode)"
		$failed = $true
		continue
	}
	$title = $p.MainWindowTitle
	$b = [Windows.Forms.Screen]::PrimaryScreen.Bounds
	$shot = [Drawing.Bitmap]::new($b.Width, $b.Height)
	$g = [Drawing.Graphics]::FromImage($shot)
	$g.CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size)
	$g.Dispose()
	$shot.Save("$OutDir/$name.png", [Drawing.Imaging.ImageFormat]::Png)
	$center = $shot.GetPixel($b.Width / 2, $b.Height / 2)
	$shot.Dispose()
	# The title names the file only if it could be opened. Every good image has a gold disc in its center.
	$opened = $title -like "*$name*"
	$gold = $center.R -gt 180 -and $center.G -gt 140 -and $center.B -lt 100
	$good = if ($name -eq 'bad.psd') { $title -and -not $opened } else { $opened -and $gold }
	Write-Host "$(if ($good) { 'ok  ' } else { 'FAIL' }) $name - title '$title', center $($center.R),$($center.G),$($center.B)"
	if (-not $good) { $failed = $true }
	$p.Kill()
	$p.WaitForExit()
}
if ($failed) { exit 1 }
