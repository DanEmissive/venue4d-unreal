# Installs the venue4D ScreenPass panel into After Effects (Window > venue4D.jsx). Run once from the ue-lite checkout,
# in an elevated (administrator) PowerShell because it writes under Program Files. The installed loader runs the tools
# straight from this checkout, so a git pull updates the panel after an After Effects restart. Re-run only if the
# checkout moves or After Effects is upgraded.
#   .\InstallPanel.ps1                                   # newest installed After Effects
#   .\InstallPanel.ps1 -AfterEffectsPath "C:/Program Files/Adobe/Adobe After Effects 2025/Support Files"
param([string]$AfterEffectsPath='')
$ErrorActionPreference='Stop'
if(-not $AfterEffectsPath){
  $found=Get-ChildItem -Path 'C:/Program Files/Adobe' -Directory -Filter 'Adobe After Effects *' -ErrorAction SilentlyContinue |
    Where-Object { Test-Path (Join-Path $_.FullName 'Support Files/AfterFX.exe') } | Sort-Object Name -Descending | Select-Object -First 1
  if(-not $found){throw 'No After Effects install found under C:/Program Files/Adobe. Pass -AfterEffectsPath "<...>/Support Files".'}
  $AfterEffectsPath=Join-Path $found.FullName 'Support Files'
}
$aeRoot=(Resolve-Path -LiteralPath $AfterEffectsPath).Path
if(-not (Test-Path -LiteralPath (Join-Path $aeRoot 'AfterFX.exe'))){throw 'Choose Support Files containing AfterFX.exe.'}
$panelRoot=Join-Path $aeRoot 'Scripts/ScriptUI Panels'
$tools=(Resolve-Path -LiteralPath $PSScriptRoot).Path -replace '\\','/'
$loader=@'
// venue4D ScreenPass panel, written by InstallPanel.ps1. Runs the tools from the ue-lite checkout below.
$.global.venueScreenPassTools='__TOOLS__';
if(!new File($.global.venueScreenPassTools+'/ScreenPassPanel.jsx').exists)alert('venue4D ScreenPass tools not found at '+$.global.venueScreenPassTools+'.\nRun Plugins/venue4DScreenPass/Tools/AfterEffects/InstallPanel.ps1 from the ue-lite checkout again.');
else{
 $.global.venueOverlayPanelHost=this;$.global.venueOverlayToolRoot=$.global.venueScreenPassTools;
 try { $.evalFile(new File($.global.venueOverlayToolRoot+'/ScreenPassPanel.jsx')); }
 finally { delete $.global.venueOverlayPanelHost; delete $.global.venueOverlayToolRoot; }
}
'@
[IO.File]::WriteAllText((Join-Path $panelRoot 'venue4D.jsx'),$loader.Replace('__TOOLS__',$tools))
# Copies left by earlier installs (this tool's old bundle and the eco prototype's names).
foreach($old in @((Join-Path $panelRoot 'Venue4DScreenPass'),(Join-Path $panelRoot 'VenueOverlay'),(Join-Path $panelRoot 'venue4D Overlay.jsx'),(Join-Path $panelRoot 'venue4D ScreenPass.jsx'))){
  if(Test-Path -LiteralPath $old){Remove-Item -LiteralPath $old -Recurse -Force}
}
Write-Output "Installed into $aeRoot (tools: $tools). Restart After Effects and open Window > venue4D.jsx."
