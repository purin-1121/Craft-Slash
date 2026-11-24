param(
    [Parameter(Mandatory = $true)][string] $ProjectDirectory,
    [Parameter(Mandatory = $true)][string] $OutputDirectory
)

$ErrorActionPreference = 'Stop'
$projectRoot = [IO.Path]::GetFullPath($ProjectDirectory).TrimEnd('\') + '\'
$outputRoot = [IO.Path]::GetFullPath($OutputDirectory)
$utf8 = New-Object Text.UTF8Encoding($false, $true)
$cp932 = [Text.Encoding]::GetEncoding(932, [Text.EncoderFallback]::ExceptionFallback, [Text.DecoderFallback]::ExceptionFallback)
$files = @(Get-ChildItem -LiteralPath $projectRoot -File | Where-Object { $_.Extension -in '.hlsl', '.hlsli' })
$files += @(Get-ChildItem -LiteralPath (Join-Path $projectRoot 'Resources\Shaders') -File -Recurse | Where-Object { $_.Extension -in '.hlsl', '.hlsli' })

foreach ($file in $files) {
    $bytes = [IO.File]::ReadAllBytes($file.FullName)
    if ($bytes.Length -ge 2 -and $bytes[0] -eq 255 -and $bytes[1] -eq 254) {
        $text = [IO.File]::ReadAllText($file.FullName, [Text.Encoding]::Unicode)
    } elseif ($bytes.Length -ge 2 -and $bytes[0] -eq 254 -and $bytes[1] -eq 255) {
        $text = [IO.File]::ReadAllText($file.FullName, [Text.Encoding]::BigEndianUnicode)
    } else {
        try { $text = [IO.File]::ReadAllText($file.FullName, $utf8) }
        catch [Text.DecoderFallbackException] { $text = $cp932.GetString($bytes) }
    }

    $destination = Join-Path $outputRoot $file.FullName.Substring($projectRoot.Length)
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination)) | Out-Null
    $encoded = $utf8.GetBytes($text)
    if (!(Test-Path -LiteralPath $destination) -or
        [Convert]::ToBase64String([IO.File]::ReadAllBytes($destination)) -ne [Convert]::ToBase64String($encoded)) {
        [IO.File]::WriteAllBytes($destination, $encoded)
    }
}
