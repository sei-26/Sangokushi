param([switch]$Packaged,[switch]$Capture,[float]$Time=3,[switch]$Sound,[switch]$Movie)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$flavour=if($Packaged){'package'}else{'editor'}
if($Sound -and !$Capture){$Movie=$true}
$case=if($Capture){'capture-'+$Time.ToString('0.0',[Globalization.CultureInfo]::InvariantCulture)}elseif($Movie){'movie'}else{'smoke'}
if($Sound){$case+='-audio'}
$base=Join-Path $root ('Intermediate/opening-'+$flavour+'-'+$case)
$exe=if($Packaged){Join-Path $root 'Releases/GunyuSenzen-Development/Windows/GunyuTactics/Binaries/Win64/GunyuTactics.exe'}else{'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe'}
$runArgs=@()
if(!$Packaged){$runArgs+=('"'+(Join-Path $root 'Unreal/GunyuTactics.uproject')+'"');$runArgs+='-game'}
$runArgs+=if($Capture){@('-GunyuCapture',('-OpeningTime='+$Time.ToString('0.0',[Globalization.CultureInfo]::InvariantCulture)))}elseif($Movie){@('-GunyuCapture','-OpeningMovieQA')}else{@('-GunyuSmoke','-GunyuOpeningOnly')}
if($Sound){$runArgs+='-GunyuOpeningAudio'}else{$runArgs+='-nosound'}
$runArgs+=@('-RenderOffscreen','-windowed','-ResX=1280','-ResY=720','-ForceRes','-unattended','-nosplash',('-UserDir="'+$base+'"'),'-SaveToUserDir',('-abslog="'+$base+'.log"'))
$qa=Start-Process -FilePath $exe -ArgumentList $runArgs -WindowStyle Hidden -PassThru
if(!$qa.WaitForExit(240000)) { Stop-Process -Id $qa.Id;throw ('Opening QA timed out: '+$base) }
$qa.Refresh()
$log=Get-Content -LiteralPath ($base+'.log') -Raw
$marker=if($Capture){'GUNYU_OPENING_CAPTURE: PASS'}elseif($Movie){'GUNYU_OPENING_MOVIE: PASS'}else{'GUNYU_OPENING: PASS'}
if($qa.ExitCode -ne 0 -or $log -notmatch [regex]::Escape($marker) -or $log -match 'GUNYU_[A-Z_]+: FAIL\b|Fatal error:'){throw ('Opening QA failed: '+$base+'.log')}
if($Sound -and !$Capture -and $log -notmatch 'GUNYU_OPENING_AUDIO: PASS'){throw ('Opening audio QA failed: '+$base+'.log')}
if($Capture) {
    $image=Get-ChildItem -LiteralPath $base -Recurse -Filter trial.png | Select-Object -First 1
    if(!$image){throw ('Missing opening capture: '+$base)}
    Write-Output $image.FullName
}
Write-Output ($flavour+' '+$case+' PASS')
