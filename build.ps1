param([string]$MysqlHome = "C:\Program Files\MySQL\MySQL Server 8.4")
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
if (-not (Get-Command gcc -ErrorAction SilentlyContinue)) { throw "GCC not found. Add your 64-bit MinGW/TDM-GCC bin directory to PATH." }
$target = & gcc -dumpmachine
if ($target -notmatch "x86_64") { throw "Use an x64 compiler to match MySQL Server 8.4 (64-bit)." }
$include = Join-Path $MysqlHome "include"
$lib = Join-Path $MysqlHome "lib"
if (-not (Test-Path (Join-Path $include "mysql.h"))) { throw "mysql.h not found under $include. Set -MysqlHome to your actual MySQL installation." }
if (-not (Test-Path $lib)) { throw "MySQL library folder not found: $lib" }
New-Item -ItemType Directory -Force "build" | Out-Null
if (Get-Process -Name HotelVAJ -ErrorAction SilentlyContinue) { throw "HotelVAJ.exe is running. Close its window before rebuilding." }
& gcc -std=c11 -O2 -Wall -Wextra main_gui.c -o build/HotelVAJ.exe "-I$include" "-L$lib" -lmysql -luser32 -lgdi32 -lcomctl32 -mwindows
if ($LASTEXITCODE -ne 0) { throw "Build failed. Check the first compiler/linker error above." }
$dll = @((Join-Path $lib "libmysql.dll"),(Join-Path (Join-Path $MysqlHome "bin") "libmysql.dll")) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $dll) { throw "libmysql.dll missing. Install the matching MySQL C client (x64)." }
Copy-Item $dll build/ -Force
New-Item -ItemType Directory -Force build/assets | Out-Null
Copy-Item assets/* build/assets/ -Force
Write-Host "Built: build\HotelVAJ.exe"
