# Install only the approved, hash-checked ScreenPass faces for the current Windows user.
param([string]$FontFolder=(Join-Path $PSScriptRoot '../../Design/Fonts/BarlowCondensed'))
$ErrorActionPreference='Stop'
$fontRoot=(Resolve-Path -LiteralPath $FontFolder).Path
$manifest=Get-Content -LiteralPath (Join-Path $fontRoot 'manifest.json') -Raw | ConvertFrom-Json
if(-not (Test-Path -LiteralPath (Join-Path $fontRoot $manifest.licenseFile))){throw 'Font licence is missing.'}
foreach($face in $manifest.faces){
    if([IO.Path]::GetFileName($face.file) -ne $face.file){throw 'Font filenames must stay within the approved folder.'}
    $source=Join-Path $fontRoot $face.file
    if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant() -ne $face.sha256){throw "Font hash mismatch: $($face.file)"}
}
$destination=Join-Path $env:LOCALAPPDATA 'Microsoft/Windows/Fonts'
New-Item -ItemType Directory -Path $destination -Force | Out-Null
$registry='HKCU:\Software\Microsoft\Windows NT\CurrentVersion\Fonts'
New-Item -Path $registry -Force | Out-Null
foreach($face in $manifest.faces){
    $target=Join-Path $destination $face.file
    Copy-Item -LiteralPath (Join-Path $fontRoot $face.file) -Destination $target -Force
    New-ItemProperty -Path $registry -Name ($face.postScriptName+' (TrueType)') -Value $target -PropertyType String -Force | Out-Null
}
Write-Output 'Installed approved ScreenPass fonts. Restart After Effects to load them.'
