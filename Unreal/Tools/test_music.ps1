param([switch]$Packaged)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$flavour=if($Packaged){'package'}else{'editor'}
$base=Join-Path $root ('Intermediate/music-'+$flavour)
$exe=if($Packaged){Join-Path $root 'Releases/GunyuSenzen-Development/Windows/GunyuTactics/Binaries/Win64/GunyuTactics.exe'}else{'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe'}
$runArgs=@()
if(!$Packaged){$runArgs+=('"'+(Join-Path $root 'Unreal/GunyuTactics.uproject')+'"');$runArgs+='-game'}
$runArgs+=@('-GunyuCapture','-GunyuMusicQA','-GunyuNoOpening','-RenderOffscreen','-windowed','-ResX=1280','-ResY=720','-ForceRes','-unattended','-nosplash',('-UserDir="'+$base+'"'),'-SaveToUserDir',('-abslog="'+$base+'.log"'))
$qa=Start-Process -FilePath $exe -ArgumentList $runArgs -WindowStyle Hidden -PassThru
if(!$qa.WaitForExit(180000)){Stop-Process -Id $qa.Id;throw 'Music QA timed out'}
$qa.Refresh()
$log=Get-Content -LiteralPath ($base+'.log') -Raw
if($qa.ExitCode -ne 0 -or $log -notmatch 'GUNYU_MUSIC_QA: PASS' -or $log -match 'GUNYU_MUSIC_QA: FAIL|Fatal error:'){throw ('Music QA failed: '+$base+'.log')}
Write-Output ($flavour+' music PASS')
