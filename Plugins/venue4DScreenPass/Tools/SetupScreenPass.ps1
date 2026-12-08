# One entry point for the checked-in AE tools and approved font set.
[CmdletBinding()]
param([string]$AfterEffectsPath='', [switch]$CheckOnly)
$ErrorActionPreference='Stop'
$designRoot=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../Design')).Path
$fontRoot=Join-Path $designRoot 'Fonts/BarlowCondensed'
$manifest=Get-Content -LiteralPath (Join-Path $fontRoot 'manifest.json') -Raw | ConvertFrom-Json
foreach($face in $manifest.faces){
 if([IO.Path]::GetFileName($face.file) -ne $face.file){throw 'Invalid font manifest filename.'}
 if((Get-FileHash -LiteralPath (Join-Path $fontRoot $face.file) -Algorithm SHA256).Hash.ToLowerInvariant() -ne $face.sha256){throw "Font hash mismatch: $($face.file)"}
}
if(-not (Test-Path -LiteralPath (Join-Path $fontRoot $manifest.licenseFile))){throw 'Font licence missing.'}
if(-not (Test-Path -LiteralPath (Join-Path $PSScriptRoot '../../ScreenPassLibrary/Design/ScreenPassTemplates.aep'))){throw 'Template library (Plugins/ScreenPassLibrary) missing; fetch Git LFS files.'}
if($CheckOnly){Write-Output 'ScreenPass setup checks passed. Approved fonts, licence and template library are present.';return}
& (Join-Path $PSScriptRoot 'AfterEffects/InstallFonts.ps1') -FontFolder $fontRoot
& (Join-Path $PSScriptRoot 'AfterEffects/InstallPanel.ps1') -AfterEffectsPath $AfterEffectsPath
Write-Output 'Restart AE. Open Plugins/ScreenPassLibrary/Design/ScreenPassTemplates.aep and Window > venue4D.jsx. Export Templates suggests Design/Exports next to it; use Import / Update Templates in UE.'
