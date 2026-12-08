$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
$taskSource = Get-Content -Raw -Encoding UTF8 (Join-Path $taskRoot 'Common/Collider/NarrowPhase.cpp')
$taskStart = $taskSource.IndexOf('CollisionInfo NarrowPhase::IsColliding(BoxCollider& box, SphereCollider& sphere)')
$taskEnd = $taskSource.IndexOf('CollisionInfo NarrowPhase::IsColliding(SphereCollider& a, SphereCollider& b)', $taskStart)
$taskFunction = $taskSource.Substring($taskStart, $taskEnd - $taskStart)
$taskReverse = [regex]::Match($taskSource, 'CollisionInfo NarrowPhase::ReverseCollisionInfo\(CollisionInfo info\)\s*\{[^}]+\}').Value
$taskFixture = Get-Content -Raw -Encoding UTF8 (Join-Path $PSScriptRoot 'BoxSphereFixture.cpp')
$taskOutput = Join-Path ([System.IO.Path]::GetTempPath()) ('boxsphere-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $taskOutput | Out-Null
$taskCpp = Join-Path $taskOutput 'BoxSphereTests.cpp'
[System.IO.File]::WriteAllText($taskCpp, $taskFixture.Replace('// PRODUCTION_FUNCTIONS', $taskFunction + "`n" + $taskReverse))
$taskVs = & 'C:/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe' -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$taskDev = Join-Path $taskVs 'Common7/Tools/VsDevCmd.bat'
$taskBuild = "@echo off`r`ncall `"$taskDev`" -arch=x64 >nul`r`ncl /nologo /std:c++20 /EHsc /utf-8 BoxSphereTests.cpp /Fe:BoxSphereTests.exe`r`nif errorlevel 1 exit /b 1`r`nBoxSphereTests.exe`r`n"
[System.IO.File]::WriteAllText((Join-Path $taskOutput 'run.cmd'), $taskBuild)
Push-Location $taskOutput
try {
    & cmd.exe /d /c run.cmd
    if ($LASTEXITCODE -ne 0) { throw 'Box/Sphere numerical tests failed.' }
} finally {
    Pop-Location
}
