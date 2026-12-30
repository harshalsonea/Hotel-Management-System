param([string]$MysqlHome = "C:\Program Files\MySQL\MySQL Server 8.4")
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
if (-not (Test-Path ".\build\HotelVAJ.exe")) { throw "Build first using build.ps1." }
$env:PATH = "$MysqlHome\bin;$MysqlHome\lib;$env:PATH"
& ".\build\HotelVAJ.exe"
