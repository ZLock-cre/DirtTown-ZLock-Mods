# my-loader: makes the download for players from build\version.dll (run build.bat first).
#   powershell -ExecutionPolicy Bypass -File tools\my_release.ps1 [-Out <folder>]
# Writes <Out>\ZLock Dirt Town Loader <version>\ and a .zip of it beside it. Players copy everything in
# "Copy into Dirt Town folder" into the folder that holds dirttown.exe. Only the loader goes in: other people's
# machine mods are not ours to share (docs/ZLOCK_RELEASE_README.txt names them for players to get from their makers).
param([string]$Out = (Join-Path $env:USERPROFILE "Downloads"))
$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $PSScriptRoot
$dll = Join-Path $repo "build\version.dll"
if (-not (Test-Path $dll)) { throw "build\version.dll is missing: run build.bat first" }

# the version the dll carries (DT-MOD-LOADER-VERSION=x.y.z;) and the ZLock mark
$bytes = [System.IO.File]::ReadAllBytes($dll)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)
$m = [regex]::Match($text, "DT-MOD-LOADER-VERSION=(\d+\.\d+\.\d+);")
if (-not $m.Success) { throw "no version mark in build\version.dll" }
if (-not $text.Contains("DT-ZLOCK-LOADER;")) { throw "build\version.dll is not a ZLock build" }
$ver = $m.Groups[1].Value

$name = "ZLock Dirt Town Loader $ver"
$root = Join-Path $Out $name
$game = Join-Path $root "Copy into Dirt Town folder"
if (Test-Path $root) { Remove-Item -Recurse -Force $root }
New-Item -ItemType Directory -Force (Join-Path $game "mods\ZLock_Loader\loader") | Out-Null

$readme = Join-Path $repo "docs\ZLOCK_RELEASE_README.txt"
Copy-Item $dll (Join-Path $game "version.dll")
Copy-Item $dll (Join-Path $game "mods\ZLock_Loader\loader\version.dll")   # the spare copy older loaders put back
Copy-Item $readme (Join-Path $root "READ ME FIRST.txt")
Copy-Item $readme (Join-Path $game "mods\ZLock_Loader\README.txt")
$lic = (Get-Content -Raw (Join-Path $repo "LICENSE")) + "`r`n`r`n---- Dear ImGui (compiled into version.dll) ----`r`n`r`n" +
       (Get-Content -Raw (Join-Path $repo "third_party\imgui-1.92.9-docking\LICENSE.txt"))
Set-Content -Path (Join-Path $root "LICENSE.txt") -Value $lic -Encoding ascii -NoNewline

$zip = Join-Path $Out "$name.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path $root -DestinationPath $zip
Write-Output "Made $root"
Write-Output "Made $zip ($([math]::Round((Get-Item $zip).Length / 1MB, 2)) MB)"
