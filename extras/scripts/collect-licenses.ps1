# Writes the licenses of all libraries built by vcpkg into one file, as they require when distributing binaries.
param([Parameter(Mandatory)][string]$Installed, [Parameter(Mandatory)][string]$OutFile)
$ErrorActionPreference = 'Stop'
$files = Get-ChildItem "$Installed\share\*\copyright" | Where-Object { $_.Directory.Name -notlike 'vcpkg-*' } | Sort-Object FullName
if (-not $files) { throw "No licenses found in $Installed" }
$text = foreach ($f in $files) {
	'=' * 80
	$f.Directory.Name
	'=' * 80
	[IO.File]::ReadAllText($f.FullName)
}
[IO.File]::WriteAllLines($OutFile, [string[]]$text)
