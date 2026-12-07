param([string]$Voice='Microsoft Ichiro',[ValidateRange(-10,10)][int]$Rate=-1)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$scriptPath=Join-Path $root 'Unreal/ArtSource/Opening/Concepts/scroll-narration-v1.json'
$data=Get-Content -LiteralPath $scriptPath -Raw -Encoding utf8 | ConvertFrom-Json
$audioDemoDir=Join-Path $root 'Intermediate/scroll-narration-demo-v1'
New-Item -ItemType Directory -Path $audioDemoDir -Force | Out-Null
Add-Type -AssemblyName System.Speech
foreach($scene in $data.scenes) {
    $narrator=New-Object System.Speech.Synthesis.SpeechSynthesizer
    try {
        $narrator.SelectVoice($Voice);$narrator.Rate=$Rate
        $narrator.SetOutputToWaveFile((Join-Path $audioDemoDir ($scene.id+'.wav')))
        $spoken=$scene.text.Replace('一八四年','百八十四年').Replace('漢王朝','かん王朝').Replace('黄巾','こうきん').Replace('劉備','りゅうび').Replace('関羽','かんう').Replace('張飛','ちょうひ').Replace('一手','いって')
        $narrator.Speak($spoken)
    } finally {$narrator.Dispose()}
}
@'
from pathlib import Path
import sys,json,wave,array
folder=Path(sys.argv[1]);scenes=json.loads(Path(sys.argv[2]).read_text(encoding='utf-8-sig'))['scenes']
parts=[];cues=[];position=.4;fmt=None
for scene in scenes:
    with wave.open(str(folder/(scene['id']+'.wav')),'rb') as source:
        current=(source.getnchannels(),source.getsampwidth(),source.getframerate())
        if fmt is None:fmt=current
        assert current==fmt and fmt[1]==2
        pcm=source.readframes(source.getnframes());duration=source.getnframes()/fmt[2]
        assert duration>1 and max(map(abs,array.array('h',pcm)))>100
    parts.append(pcm);cues.append(dict(id=scene['id'],start=round(position,3),end=round(position+duration,3)))
    position+=duration+.7
frame_bytes=fmt[0]*fmt[1]
silence=lambda seconds:bytes(round(fmt[2]*seconds)*frame_bytes)
out=folder/'narration-demo.wav'
with wave.open(str(out),'wb') as target:
    target.setnchannels(fmt[0]);target.setsampwidth(fmt[1]);target.setframerate(fmt[2]);target.writeframes(silence(.4))
    for index,part in enumerate(parts):target.writeframes(part);target.writeframes(silence(.7 if index<len(parts)-1 else 1))
with wave.open(str(out),'rb') as final:duration=final.getnframes()/final.getframerate()
(folder/'timing.json').write_text(json.dumps(dict(status='Local synthesized voice audition, not final game narration',duration=round(duration,3),cues=cues),ensure_ascii=False,indent=2),encoding='utf-8')
print('NARRATION_DEMO: PASS',round(duration,2),'seconds',out)
'@ | python - $audioDemoDir $scriptPath
if($LASTEXITCODE -ne 0){throw 'Narration audition validation failed.'}
