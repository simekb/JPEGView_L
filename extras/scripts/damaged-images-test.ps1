# Shows damaged copies of the sample images as a slide show. JPEGView must be built with AddressSanitizer, which ends
# the program at the first memory error. The same seed creates the same files.
param([Parameter(Mandatory)][string]$Exe, [int]$Seed = 1, [int]$Seconds = 200, [int]$Processes = 3)
$ErrorActionPreference = 'Stop'
$Exe = (Resolve-Path $Exe).Path
$root = (New-Item -ItemType Directory -Force (Join-Path ([IO.Path]::GetTempPath()) "jpv-damaged-$PID")).FullName
$samples = Get-ChildItem "$PSScriptRoot/../test-images" | Where-Object Extension -ne '.py' | Sort-Object Name
$random = [Random]::new($Seed)
$special = 0, 1, 0x7F, 0x80, 0xFF
$env:ASAN_OPTIONS = "allocator_may_return_null=1:log_path='$root\asan'"
Write-Host "Seed $Seed"
# Inherited by the program: errors of the loader, such as a missing DLL, end it instead of showing a message
Add-Type -Namespace Damaged -Name Win32 -MemberDefinition '[DllImport("kernel32.dll")] public static extern uint SetErrorMode(uint mode);'
[void][Damaged.Win32]::SetErrorMode(1)

$shows = foreach ($n in 1..$Processes) {
	$dir = (New-Item -ItemType Directory "$root\$n").FullName
	foreach ($i in 1..$Seconds) {
		$sample = $samples[$i % $samples.Count]
		$bytes = [IO.File]::ReadAllBytes($sample.FullName)
		# Mostly in the first part, the headers have the most influence
		$range = [Math]::Min($bytes.Length, (64, 512, 4096, $bytes.Length)[$random.Next(4)])
		foreach ($k in 1..(1, 2, 4, 16)[$random.Next(4)]) {
			$bytes[$random.Next($range)] = if ($random.Next(2)) { $special[$random.Next($special.Count)] } else { $random.Next(256) }
		}
		if ($random.Next(8) -eq 0) { $bytes = $bytes[0..$random.Next(16, $bytes.Length)] }
		[IO.File]::WriteAllBytes("$dir\$($i.ToString('000'))$($sample.Extension)", $bytes)
	}
	$p = Start-Process $Exe -ArgumentList "`"$dir\001$($samples[1].Extension)`" /slideshow 1" -PassThru
	@{ Process = $p; Seen = @{}; Last = '' }
}

$end = (Get-Date).AddSeconds($Seconds + 15)
while ((Get-Date) -lt $end -and ($shows | Where-Object { -not $_.Process.HasExited })) {
	Start-Sleep -Milliseconds 400
	foreach ($show in $shows) {
		$show.Process.Refresh()
		if (-not $show.Process.HasExited -and $show.Process.MainWindowTitle -match '(\d{3}\.\w+)') {
			$show.Last = $Matches[1]
			$show.Seen[$Matches[1]] = $true
		}
	}
}

$failed = 0
foreach ($show in $shows) {
	$ended = $show.Process.HasExited
	# Files that are refused are not in the title, so the number of images says little. The show must get far, and not hang.
	$good = -not $ended -and $show.Process.Responding -and $show.Seen.Count -gt 20 -and [int]$show.Last.Substring(0, 3) -gt $Seconds / 2
	Write-Host "$(if ($good) { 'ok  ' } else { 'FAIL' }) $($show.Seen.Count) damaged images shown, last $($show.Last)$(if ($ended) { ", exit code $($show.Process.ExitCode)" })"
	if (-not $good) { $failed++; & "$PSScriptRoot/show-state.ps1" $show.Process }
	if (-not $ended) { $show.Process.Kill(); $show.Process.WaitForExit() }
}
foreach ($log in Get-ChildItem $root -Filter 'asan*' -File) {
	$failed++
	Get-Content $log.FullName | Select-Object -First 60 | Write-Host
}
if ($failed) { throw 'Memory errors or crashes, see above' }
