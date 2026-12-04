<#
.SYNOPSIS
  Prepares a one-PC LAN test of the 10-player spawner: N human players on 127.0.0.1
  plus (10 - N) AI, on spawnmap10.ini.

  Player 1 uses the test copy itself (YR-10P). Players 2..N get folders YR-10P-P2.. next
  to it, made of hard links (no extra disk space). Files each copy changes are real copies:
  spawn.ini, RA2MD.INI, ddraw.ini, and an empty debug folder.

  Never touches the Steam / CnCNet install.

.EXAMPLE
  .\Setup-LanTest.ps1 -Humans 2
  .\Start-LanTest.ps1 -Humans 2
#>
param(
	[ValidateRange(2, 10)] [int] $Humans = 2,
	[string] $Base = (Join-Path $env:USERPROFILE 'Games\YR-10P'),
	[int] $FirstPort = 48100,
	[int] $Seed = 4242,
	[int] $Width = 800,
	[int] $Height = 600,
	[int] $ConnTimeout = 12000,      # scenario load wait; long, because test copies start one after another
	[int] $ReconnectTimeout = 12000  # "waiting for players" dialog (game start and lag); same reason
)

$ErrorActionPreference = 'Stop'
$TotalPlayers = 10
$PerCopyFiles = @('spawn.ini', 'RA2MD.INI', 'ddraw.ini')

if (-not (Test-Path (Join-Path $Base 'gamemd-spawn.exe'))) { throw "Not a game folder: $Base" }
if ($Base -match 'steamapps') { throw 'Refusing to use the Steam folder.' }

if (-not ('HardLink.Native' -as [type])) {
	Add-Type -Namespace HardLink -Name Native -MemberDefinition @'
[DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
public static extern bool CreateHardLink(string lpFileName, string lpExistingFileName, IntPtr lpSecurityAttributes);
'@
}

function Get-PlayerFolder([int] $k) { if ($k -eq 1) { $Base } else { "$Base-P$k" } }

function Set-IniValue([string] $Path, [string] $Section, [string] $Key, [string] $Value) {
	$lines = [System.Collections.Generic.List[string]]::new()
	if (Test-Path $Path) { $lines.AddRange([string[]](Get-Content $Path)) }
	$inSection = $false; $sectionAt = -1; $insertAt = -1
	for ($i = 0; $i -lt $lines.Count; $i++) {
		$t = $lines[$i].Trim()
		if ($t -match '^\[(.+)\]$') {
			if ($inSection) { break }
			$inSection = ($Matches[1] -ieq $Section)
			if ($inSection) { $sectionAt = $i; $insertAt = $i + 1 }
			continue
		}
		if ($inSection) {
			if ($t -match "^$([regex]::Escape($Key))\s*=") { $lines[$i] = "$Key=$Value"; Set-Content $Path $lines -Encoding ASCII; return }
			if ($t -ne '') { $insertAt = $i + 1 }
		}
	}
	if ($sectionAt -lt 0) { $lines.Add(''); $lines.Add("[$Section]"); $lines.Add("$Key=$Value") }
	else { $lines.Insert($insertAt, "$Key=$Value") }
	Set-Content $Path $lines -Encoding ASCII
}

# ---- 1. Per-player folders (hard links) -------------------------------------------------
for ($k = 2; $k -le $Humans; $k++) {
	$dst = Get-PlayerFolder $k
	if (Test-Path (Join-Path $dst '.lan-ready')) { Write-Host "P$k folder exists: $dst"; continue }
	Write-Host "Creating P$k folder (hard links): $dst"
	$baseFull = (Resolve-Path $Base).Path
	Get-ChildItem $baseFull -Recurse -Force | ForEach-Object {
		$rel = $_.FullName.Substring($baseFull.Length).TrimStart('\')
		if ($rel -like 'debug*' -or $rel -like 'Saved Games\*') { return }
		$target = Join-Path $dst $rel
		if ($_.PSIsContainer) { [void][IO.Directory]::CreateDirectory($target) }
		elseif ($PerCopyFiles -contains $rel) { [IO.File]::Copy($_.FullName, $target, $true) }
		elseif (-not (Test-Path -LiteralPath $target)) {
			if (-not [HardLink.Native]::CreateHardLink($target, $_.FullName, [IntPtr]::Zero)) {
				throw "Hard link failed ($([Runtime.InteropServices.Marshal]::GetLastWin32Error())): $rel"
			}
		}
	}
	New-Item -ItemType Directory -Force (Join-Path $dst 'debug'), (Join-Path $dst 'Saved Games') | Out-Null
	Set-Content (Join-Path $dst '.lan-ready') 'hard-linked copy of the YR-10P test folder' -Encoding ASCII
}

# ---- 2. Per-player settings ---------------------------------------------------------------
$p1Spawn = Join-Path $Base 'spawn.ini'
$skirmishBackup = Join-Path $Base 'spawn.skirmish10.ini'
if ((Test-Path $p1Spawn) -and -not (Test-Path $skirmishBackup)) { Copy-Item $p1Spawn $skirmishBackup }
foreach ($f in 'RA2MD.INI', 'ddraw.ini') {   # player 1 is switched to a small window too
	$bak = Join-Path $Base ($f -replace '\.', '.before-lan.')
	if (-not (Test-Path $bak)) { Copy-Item (Join-Path $Base $f) $bak }
}

$sides  = 0, 1, 2, 3, 4, 5, 6, 7, 8, 9          # country index per global player
$colors = 0, 1, 2, 3, 4, 5, 6, 7, 0, 1          # only 8 MP colours exist
$starts = 0, 1, 2, 3, 4, 5, 6, 7, 8, 9          # waypoint per global player

for ($k = 1; $k -le $Humans; $k++) {
	$dir = Get-PlayerFolder $k
	$port = $FirstPort + $k

	# Windowed, small, several copies allowed.
	$ra2md = Join-Path $dir 'RA2MD.INI'
	Set-IniValue $ra2md 'Video' 'Video.Windowed' 'True'
	Set-IniValue $ra2md 'Video' 'ScreenWidth' $Width
	Set-IniValue $ra2md 'Video' 'ScreenHeight' $Height
	Set-IniValue $ra2md 'Debug' 'SkipCreateAppMutex' 'Yes'
	$ddraw = Join-Path $dir 'ddraw.ini'
	foreach ($kv in @(@('windowed', 'true'), @('fullscreen', 'false'), @('border', 'true'),
	                  @('width', $Width), @('height', $Height),
	                  @('posX', 40 + 60 * ($k - 1)), @('posY', 40 + 40 * ($k - 1)), @('savesettings', '0'))) {
		Set-IniValue $ddraw 'ddraw' $kv[0] $kv[1]
	}

	# Order seen by this player: itself first, then the other humans, then the AI.
	$order = @($k) + @(1..$Humans | Where-Object { $_ -ne $k }) + @(($Humans + 1)..$TotalPlayers | Where-Object { $_ -le $TotalPlayers -and $_ -gt $Humans })

	$ini = [System.Text.StringBuilder]::new()
	$null = $ini.AppendLine("; LAN test generated by Setup-LanTest.ps1: $Humans humans + $($TotalPlayers - $Humans) AI. This is player $k.")
	$null = $ini.AppendLine('[Settings]')
	$null = $ini.AppendLine("Name=P$k")
	$null = $ini.AppendLine('Scenario=spawnmap10.ini')
	$null = $ini.AppendLine('UIGameMode=Standard')
	$null = $ini.AppendLine('UIMapName=10-player LAN test')
	$null = $ini.AppendLine("Side=$($sides[$k-1])")
	$null = $ini.AppendLine("Color=$($colors[$k-1])")
	$null = $ini.AppendLine('IsSpectator=False')
	$null = $ini.AppendLine("AIPlayers=$($TotalPlayers - $Humans)")
	$null = $ini.AppendLine("Seed=$Seed")
	$null = $ini.AppendLine('GameMode=1')
	$null = $ini.AppendLine('GameID=1001')
	$null = $ini.AppendLine("Port=$port")
	$null = $ini.AppendLine('Protocol=0')
	$null = $ini.AppendLine('FrameSendRate=2')
	$null = $ini.AppendLine("ReconnectTimeout=$ReconnectTimeout")
	$null = $ini.AppendLine("ConnTimeout=$ConnTimeout")
	foreach ($line in 'ShortGame=True', 'MCVRedeploy=True', 'MultiEngineer=False', 'AlliesAllowed=False',
	                  'BridgeDestroy=True', 'BuildOffAlly=False', 'Ra2Mode=False', 'Crates=False',
	                  'Credits=10000', 'UnitCount=0', 'GameSpeed=0', 'Bases=Yes', 'FogOfWar=No',
	                  'Superweapons=False', 'AINamesByDifficulty=Yes', 'SpecialHouseIsAlly=No',
	                  'DefeatedBecomesObserver=Yes') { $null = $ini.AppendLine($line) }

	for ($slot = 1; $slot -lt $order.Count; $slot++) {
		$g = $order[$slot]
		if ($g -gt $Humans) { continue }
		$null = $ini.AppendLine('')
		$null = $ini.AppendLine("[Other$slot]")
		$null = $ini.AppendLine("Name=P$g")
		$null = $ini.AppendLine("Side=$($sides[$g-1])")
		$null = $ini.AppendLine("Color=$($colors[$g-1])")
		$null = $ini.AppendLine('IsSpectator=False')
		$null = $ini.AppendLine('Ip=127.0.0.1')
		$null = $ini.AppendLine("Port=$($FirstPort + $g)")
	}

	foreach ($sec in 'HouseCountries', 'HouseColors', 'HouseHandicaps') {
		$null = $ini.AppendLine(''); $null = $ini.AppendLine("[$sec]")
		for ($slot = $Humans; $slot -lt $TotalPlayers; $slot++) {
			$g = $order[$slot]
			$v = switch ($sec) { 'HouseCountries' { $sides[$g-1] } 'HouseColors' { $colors[$g-1] } 'HouseHandicaps' { 2 } }
			$null = $ini.AppendLine("Multi$($slot + 1)=$v")
		}
	}

	# [SpawnLocations] MultiN applies to engine house N-1, and the engine orders human houses by
	# colour (then AI houses), the same on every machine. Players 1..N have colours 0..N-1 here,
	# so the house order is simply the global player order.
	$null = $ini.AppendLine(''); $null = $ini.AppendLine('[SpawnLocations]')
	for ($g = 1; $g -le $TotalPlayers; $g++) { $null = $ini.AppendLine("Multi$g=$($starts[$g-1])") }

	Set-Content (Join-Path $dir 'spawn.ini') $ini.ToString() -Encoding ASCII
	Write-Host "P$k : $dir  (port $port)"
}

Write-Host "`nReady. Start with: .\Start-LanTest.ps1 -Humans $Humans"
