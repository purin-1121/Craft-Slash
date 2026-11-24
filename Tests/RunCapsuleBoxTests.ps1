$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
$taskSource = Get-Content -Raw -Encoding UTF8 (Join-Path $taskRoot 'Common/Collider/NarrowPhase.cpp')
$taskStart = $taskSource.IndexOf('CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& capsule, BoxCollider& box)')
$taskEnd = $taskSource.IndexOf('CollisionInfo NarrowPhase::IsColliding(CylinderCollider& cylinder, BoxCollider& box)', $taskStart)
$taskFunction = $taskSource.Substring($taskStart, $taskEnd - $taskStart)
$taskReverse = [regex]::Match($taskSource, 'CollisionInfo NarrowPhase::ReverseCollisionInfo\(CollisionInfo info\)\s*\{[^}]+\}').Value
if (!$taskSource.Contains('return ReverseCollisionInfo(IsColliding(*CapsuleB, *boxA));')) {
    throw 'Box/Capsule dispatch must reverse the result.'
}
$taskFixture = Get-Content -Raw -Encoding UTF8 (Join-Path $PSScriptRoot 'CapsuleBoxFixture.cpp')
$taskOutput = Join-Path ([System.IO.Path]::GetTempPath()) ('capsule-box-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $taskOutput | Out-Null
$taskCpp = Join-Path $taskOutput 'CapsuleBoxTests.cpp'
[System.IO.File]::WriteAllText($taskCpp, $taskFixture.Replace('// PRODUCTION_FUNCTIONS', $taskFunction + "`n" + $taskReverse))
$taskVs = & 'C:/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe' -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$taskDev = Join-Path $taskVs 'Common7/Tools/VsDevCmd.bat'
$taskBuild = "@echo off`r`ncall `"$taskDev`" -arch=x64 >nul`r`ncl /nologo /std:c++20 /EHsc /utf-8 CapsuleBoxTests.cpp /Fe:CapsuleBoxTests.exe`r`nif errorlevel 1 exit /b 1`r`nCapsuleBoxTests.exe`r`n"
[System.IO.File]::WriteAllText((Join-Path $taskOutput 'run.cmd'), $taskBuild)
Push-Location $taskOutput
try {
    & cmd.exe /d /c run.cmd
    if ($LASTEXITCODE -ne 0) { throw 'Capsule/Box numerical tests failed.' }
} finally {
    Pop-Location
}
