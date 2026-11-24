$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$vswhere = Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Microsoft Visual Studio/Installer/vswhere.exe'
$install = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vcvars = Join-Path $install 'VC/Auxiliary/Build/vcvars64.bat'
$out = Join-Path $root '.build'
New-Item -ItemType Directory -Force $out | Out-Null
$source = Join-Path $PSScriptRoot 'JsonReloadSignalFixture.cpp'
$exe = Join-Path $out 'JsonReloadSignalFixture.exe'
$obj = Join-Path $out 'JsonReloadSignalFixture.obj'
& cmd /d /c """$vcvars"" >nul && cl /nologo /std:c++20 /EHsc /W4 ""$source"" /Fo""$obj"" /Fe""$exe"" && ""$exe"""
if ($LASTEXITCODE -ne 0) { throw 'JSON reload tests failed.' }