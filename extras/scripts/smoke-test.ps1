# Opens the sample images in JPEGView, checks that each one is really displayed, and saves screenshots.
# All samples show a gold disc in the center (see extras/test-images/generate.py).
param([Parameter(Mandatory)][string]$Exe, [Parameter(Mandatory)][string]$OutDir)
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
		if ($p.HasExited) { $state = "exited with code $($p.ExitCode)"; $good = $false; break }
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
	if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
	Write-Host "$(if ($good) { 'ok  ' } else { 'FAIL' }) $name - $state"
	return $good
}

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

if ($failed) { throw "$failed image(s) failed" }
