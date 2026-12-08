param(
    [Parameter(Mandatory = $true)]
    [string] $ShaderDirectory
)

$ErrorActionPreference = 'Stop'

# FXC can reject a UTF-8 BOM at the start of a shader, even inside a comment.
# Remove only those three bytes; preserve all code, comments, and line endings.
Get-ChildItem -LiteralPath $ShaderDirectory -Recurse -File |
    Where-Object { $_.Extension -in '.hlsl', '.hlsli' } |
    ForEach-Object {
        $shaderBytes = [System.IO.File]::ReadAllBytes($_.FullName)
        if ($shaderBytes.Length -ge 3 -and
            $shaderBytes[0] -eq 0xEF -and
            $shaderBytes[1] -eq 0xBB -and
            $shaderBytes[2] -eq 0xBF) {
            $contentBytes = New-Object byte[] ($shaderBytes.Length - 3)
            [System.Array]::Copy($shaderBytes, 3, $contentBytes, 0, $contentBytes.Length)
            [System.IO.File]::WriteAllBytes($_.FullName, $contentBytes)
            Write-Host "Removed UTF-8 BOM: $($_.Name)"
        }
    }
