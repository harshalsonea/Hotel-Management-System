param([string]$MysqlHome = "C:\Program Files\MySQL\MySQL Server 8.4")
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
& gcc -std=c11 -O2 -Wall -Wextra tests/core_test.c -o build/core_test.exe "-I$MysqlHome\include" "-L$MysqlHome\lib" -lmysql
if ($LASTEXITCODE -ne 0) { throw "Test compilation failed." }
$env:PATH = "$MysqlHome\bin;$MysqlHome\lib;$env:PATH"
& ".\build\core_test.exe"
if ($LASTEXITCODE -ne 0) { throw "Core test failed." }
