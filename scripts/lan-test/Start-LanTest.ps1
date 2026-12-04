<#
.SYNOPSIS
  Starts every player prepared by Setup-LanTest.ps1, each from its own folder.
#>
param(
	[ValidateRange(2, 10)] [int] $Humans = 2,
	[string] $Base = (Join-Path $env:USERPROFILE 'Games\YR-10P')
)

$ErrorActionPreference = 'Stop'
$syringeArgs = '"gamemd-spawn.exe" "-SPAWN" "-i=Ares.dll" "-i=CnCNet-Spawner.dll" "-i=Phobos.dll" "--args=-SPAWN -LOG -CD"'

for ($k = 1; $k -le $Humans; $k++) {
	$dir = if ($k -eq 1) { $Base } else { "$Base-P$k" }
	if (-not (Test-Path (Join-Path $dir 'spawn.ini'))) { throw "Run Setup-LanTest.ps1 -Humans $Humans first ($dir)" }
	# CnCNet-Spawner.dll in the other folders is a hard link to the one in $Base, so copying a new
	# build over $Base\CnCNet-Spawner.dll (Copy-Item overwrites in place) updates every player.
	Start-Process -FilePath (Join-Path $dir 'Syringe.exe') -ArgumentList $syringeArgs -WorkingDirectory $dir
	Write-Host "Started P$k from $dir"
	Start-Sleep -Milliseconds 1500
}
