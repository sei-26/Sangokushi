param([switch]$Packaged,[string]$FFmpegPath)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$FFmpegPath) {
    $encoder=Get-Command ffmpeg -ErrorAction SilentlyContinue
    if($encoder){$FFmpegPath=$encoder.Source}
    else {$FFmpegPath=(Get-ChildItem -Path (Join-Path $env:USERPROFILE '.codex/integrations/video-tools/imageio_ffmpeg/binaries/ffmpeg*.exe') -ErrorAction SilentlyContinue | Select-Object -First 1).FullName}
}
if(!$FFmpegPath -or !(Test-Path -LiteralPath $FFmpegPath)){throw 'Pass -FFmpegPath with a local ffmpeg executable.'}
$cueRoot=Join-Path $root 'Unreal/ArtSource/Audio'
$music=Join-Path $root 'App/Music/banner-of-dawn.wav'
foreach($source in @($music,(Join-Path $cueRoot 'S_Command.wav'),(Join-Path $cueRoot 'S_March.wav'),(Join-Path $cueRoot 'S_TacticSupportV1.wav'))) {
    if(!(Test-Path -LiteralPath $source)){throw ('Missing original preview audio: '+$source)}
}
$base=Join-Path $root ('Intermediate/opening-rescue-reel-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path (Join-Path $base 'Saved/OpeningRescueReel') -Force | Out-Null
$exe=if($Packaged){Join-Path $root 'Releases/GunyuSenzen-Development/Windows/GunyuTactics/Binaries/Win64/GunyuTactics.exe'}else{'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe'}
$runArgs=@()
if(!$Packaged){$runArgs+=('"'+(Join-Path $root 'Unreal/GunyuTactics.uproject')+'"');$runArgs+='-game'}
$runArgs+=@('-GunyuCapture','-OpeningRescueReel','-RenderOffscreen','-windowed','-ResX=1280','-ResY=720','-ForceRes','-unattended','-nosound','-nosplash',('-UserDir="'+$base+'"'),'-SaveToUserDir',('-abslog="'+$base+'.log"'))
$qa=Start-Process -FilePath $exe -ArgumentList $runArgs -WindowStyle Hidden -PassThru
if(!$qa.WaitForExit(300000)){Stop-Process -Id $qa.Id;throw ('Rescue capture timed out: '+$base)}
$qa.Refresh();$log=Get-Content -LiteralPath ($base+'.log') -Raw
if($qa.ExitCode -ne 0 -or $log -notmatch 'GUNYU_OPENING_RESCUE_REEL: PASS' -or $log -match 'Fatal error:|GUNYU_[A-Z_]+: FAIL'){throw ('Rescue capture failed: '+$base+'.log')}
$frames=Join-Path $base 'Saved/OpeningRescueReel'
if((Get-ChildItem -LiteralPath $frames -Filter 'frame-*.png').Count -ne 576){throw 'Expected 576 real game frames.'}
$out=Join-Path $root 'Intermediate/opening-rescue-preview.mp4'
# The preview uses a reference mix of the runtime's original sources. It does not
# pretend to be a microphone/device recording or include the unaccepted narration.
$mix='[1:a]atrim=start=21.6,asetpts=PTS-STARTPTS,volume=0.35,afade=t=out:st=20.4:d=2[m];[2:a]volume=0.38,adelay=5600:all=1[c];[3:a]volume=0.24,adelay=7300:all=1[s];[4:a]volume=0.38,adelay=18200:all=1[r];[m][c][s][r]amix=inputs=4:normalize=0:duration=longest,apad[a]'
& $FFmpegPath -hide_banner -loglevel error -y -framerate 24 -i (Join-Path $frames 'frame-%04d.png') -i $music -i (Join-Path $cueRoot 'S_Command.wav') -i (Join-Path $cueRoot 'S_March.wav') -i (Join-Path $cueRoot 'S_TacticSupportV1.wav') -filter_complex $mix -map '0:v' -map '[a]' -frames:v 576 -t 24 -c:v libx264 -crf 19 -pix_fmt yuv420p -c:a aac -movflags +faststart $out
if($LASTEXITCODE -ne 0){throw 'Rescue preview encoding failed.'}
Write-Output ('OPENING_RESCUE_PREVIEW: PASS '+$out)
Write-Output ('FRAME_DIRECTORY='+$frames)
