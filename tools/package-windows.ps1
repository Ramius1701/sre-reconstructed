# Builds sre.exe and packs a ready-to-set-up game for Windows:
#   powershell -ExecutionPolicy Bypass -File tools\package-windows.ps1 [-Name SRE-0.994b-windows-x64]
# The zip holds one folder, SRE: sre.exe, the original release's data files, DOORFILE.SR for the sysop, and
# README-WINDOWS.txt.
param([string]$Name = "SRE-0.994b-windows-x64")
$ErrorActionPreference = "Stop"
$root = Resolve-Path "$PSScriptRoot\.."
& cmd /c "`"$root\build-windows.cmd`""
if ($LASTEXITCODE -ne 0) { throw "the build failed" }

$staging = Join-Path ([IO.Path]::GetTempPath()) "sre-package-$([guid]::NewGuid().ToString('N'))"
$game = Join-Path $staging "SRE"
New-Item -ItemType Directory -Force $game | Out-Null
Copy-Item (Join-Path $root "game\*") $game -Recurse -Force
Remove-Item (Join-Path $game ".gitattributes") -ErrorAction SilentlyContinue
foreach ($dir in "DATA", "NEWS", "BACKUP") { New-Item -ItemType Directory -Force (Join-Path $game $dir) | Out-Null }
Copy-Item (Join-Path $root "sre.exe") $game
Copy-Item (Join-Path $root "tools\README-WINDOWS.txt") $game
# The door file for the sysop's local sessions: name, ANSI, IBM characters, page length, baud, port 0 (local),
# minutes, real name.
[IO.File]::WriteAllText((Join-Path $game "DOORFILE.SR"), "Sysop`r`n1`r`n1`r`n25`r`n38400`r`n0`r`n60`r`nSysop`r`n")

$out = Join-Path $root "build\$Name.zip"
New-Item -ItemType Directory -Force (Split-Path $out) | Out-Null
if (Test-Path $out) { Remove-Item $out -Force }
# Entries are written one by one with "/" in their paths (Windows PowerShell's zip tools write "\", which other
# systems' unzip tools don't take as folders), and the empty folders are kept.
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::Open($out, [IO.Compression.ZipArchiveMode]::Create)
try {
    $base = $staging.TrimEnd('\') + '\'
    foreach ($item in Get-ChildItem $game -Recurse -Force) {
        $rel = $item.FullName.Substring($base.Length).Replace('\', '/')
        if ($item.PSIsContainer) {
            if (-not (Get-ChildItem $item.FullName -Force)) { [void]$zip.CreateEntry("$rel/") }
        } else {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $item.FullName, $rel, [IO.Compression.CompressionLevel]::Optimal)
        }
    }
} finally { $zip.Dispose() }
Remove-Item $staging -Recurse -Force
Write-Output $out
