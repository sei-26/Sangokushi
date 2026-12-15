"""Run from repo root with Pillow installed. Args: ffmpeg path, frame directory, output mp4.
Capture with UnrealEditor GunyuTactics.uproject -game -GunyuCapture -GunyuSimple
-GunyuChainReel -GunyuNoOpening -nosound -RenderOffscreen -windowed -ResX=1280
-ResY=720 -ForceRes -UseFixedTimeStep -FPS=24 -UserDir=<absolute> -SaveToUserDir.
Frames are in <absolute>/Saved/Reel. Optional fourth argument: Reika or Wuxia3
(requires local WAVs prepared by prepare_selected_music.py).
"""
from pathlib import Path
import subprocess, sys
from functools import lru_cache
from PIL import Image, ImageDraw, ImageFont

ff, frames, output = sys.argv[1:4]
# Align the musical accent with Zhang Fei's hit at 14.9 s without retiming.
scores = {
    'Reika': (9.02, '霊華ノ封刃 / Tak_mfk', 'https://booth.pm/ja/items/7650812'),
    'Wuxia3': (113.50, 'Wuxia3 / PeriTune', 'https://peritune.com/blog/2021/05/22/wuxia3/ CC BY 4.0 https://creativecommons.org/licenses/by/4.0/'),
}
score = sys.argv[4] if len(sys.argv)>4 else None
if score:
    start, credit, source = scores[score]
art = Path('Unreal/ArtSource/Opening')
dawn = Image.open(art/'empire-dawn-v1.png').convert('RGB')
hero = Image.open(art/'strategist-command-v1.png').convert('RGBA').resize((980,794),Image.Resampling.LANCZOS)
gold, ivory, ink = '#ffda8b','#fff7e4','#0c1722'
size = (1280,720)
@lru_cache(None)
def font(px,sans):
    return ImageFont.truetype('C:/Windows/Fonts/'+('YuGothB.ttc' if sans else 'yumindb.ttf'),px)

def label(im,x,y,s,px,color=ivory,sans=False):
    ImageDraw.Draw(im).text((x,y),s,font=font(px,sans),anchor='mm',fill=color,
        stroke_width=1 if px>40 else 0,stroke_fill='#18151a')

def title(end):
    im=dawn.resize(size,Image.Resampling.LANCZOS)
    veil=Image.new('L',(1280,1))
    veil.putdata([int(215-155*min(1,max(0,(x-380)/790))) for x in range(1280)])
    im.paste((5,14,23),(0,0,1280,720),veil.resize(size))
    if end: im.paste(hero,(645,22),hero)
    x=364 if end else 476
    d=ImageDraw.Draw(im)
    for sign in (-1,1):
        d.line((x+sign*162,214,x+sign*270,214),fill=gold,width=1)
    label(im,x,214,'三国志 戦略シミュレーション' if end else '後漢末期　黄巾の乱',21,gold,True)
    label(im,x,332,'群雄戦線' if end else '三人の豪傑。',126 if end else 85)
    label(im,x,468,'軍師は、あなた。' if end else '誰から動かす？',42 if end else 69,gold)
    if end:
        label(im,x,630,'開発中のゲーム映像を使用しています',17,ivory,True)
        if score:
            label(im,x,585,'音楽　'+credit+('　CC BY 4.0' if score=='Wuxia3' else ''),20,gold,True)
    return im

def gameplay(k):
    im=Image.open(Path(frames)/f'f{k:04}.png').convert('RGB')
    d=ImageDraw.Draw(im)
    if k<120:
        d.rectangle((0,0,768,103),fill=ink)
        label(im,385,48,'戦法を選び、連鎖を組め。',39,gold)
    else:
        # Cover the dense control strip, keeping damage and response panels in view.
        d.rectangle((0,530,1279,719),fill=ink)
        d.line((55,545,1225,545),fill='#876e45',width=1)
        n=0 if k<169 else 1 if k<219 else 2 if k<288 else 3
        label(im,640,588,['一手目　劉備','二手目　関羽','三手目　張飛','戦いのあと'][n],24,gold,True)
        label(im,640,651,['敵を森の前へ誘い出す。','伏兵で、敵の列を乱す。','一気に突破。民の道を開け！','あなたの一手を、仲間が語る。'][n],41)
    return im

sounds=[('Command',0),('Command',.5),('Command',1),('Command',4),('TacticConnectV1',5.25),('TacticConnectV1',6.5),
        ('TacticConnectV1',7.75),('March',9),('TacticConnectV1',10.05),
        ('TacticCombo2V1',12.25),('Impact',12.25),('TacticCombo3V1',14.9),
        ('Impact',14.9),('TacticSupportV1',20)]
cmd=[ff,'-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1280x720','-r','24','-i','-',
     '-i','App/Music/battle-of-the-burning-river.wav']
fx=['[1:a]volume=0.73,afade=t=out:st=22.4:d=1.6[b]']
if score:
    cmd[-1]=f'Unreal/ArtSource/SelectedMusic/S_Music_{score}.wav'
    # Ease back during planning and dialogue, briefly duck under each impact.
    points=[(0,1),(1.5,1),(3.95,.82),(7.75,.82),(9,1.03),
            (10,.99),(10.05,.68),(10.38,1),(12.18,1),(12.25,.68),(12.6,1),
            (14.5,1),(14.84,.48),(14.92,.65),(15.23,1.07),(15.94,1),
            (16.45,.70),(19.55,.70),(20,1.04),(24,1.04)]
    gain='1'
    for (a,v),(b,w) in reversed(list(zip(points,points[1:]))):
        gain=f'if(lt(t,{b}),{v}+({w}-{v})*(t-{a})/{b-a},{gain})'
    fx=[f"[1:a]atrim=start={start}:duration=24,asetpts=PTS-STARTPTS,asetnsamples=n=480,"
        f"volume='{gain}':eval=frame,afade=t=in:d=0.04,afade=t=out:st=22.35:d=1.65[b]"]
for i,(name,t) in enumerate(sounds):
    cmd+=['-i',f'Unreal/ArtSource/Audio/S_{name}.wav']
    fx.append(f'[{i+2}:a]volume=0.63,adelay={int(t*1000)}:all=1[s{i}]')
fx.append('[b]'+''.join(f'[s{i}]' for i in range(len(sounds)))+
          f'amix=inputs={len(sounds)+1}:normalize=0,alimiter=limit=0.92:level=false,atrim=duration=24[a]')
if score:
    # Match integrated loudness of the two edited 24-second mixes.
    trim_db = 3.0 if score == 'Reika' else 1.5
    fx[-1] = fx[-1].replace('alimiter=', f'volume={trim_db}dB,alimiter=')
cmd+=['-filter_complex',';'.join(fx),'-map','0:v','-map','[a]','-vf',
      'fade=in:0:4,fade=out:558:18','-c:v','libx264','-preset','fast','-crf','16','-pix_fmt','yuv420p',
      '-c:a','aac','-ar','48000','-ac','2','-b:a','192k','-movflags','+faststart',output]
if score:
    cmd[-1:-1]=['-metadata',f'comment=Music: {credit}. Excerpt, volume, fades and game SFX mix. {source}']
intro,outro=title(False),title(True)
with subprocess.Popen(cmd,stdin=subprocess.PIPE) as enc:
    for i in range(576):
        if i<36:
            # Cold open on the three actual cut-ins. Keep the battle visible.
            shot=(125,174,224)[i//12]+i%12
            im=gameplay(shot)
            ImageDraw.Draw(im).rectangle((0,530,1279,719),fill=ink)
            label(im,640,620,('劉備','関羽','張飛')[i//12],59,gold)
        elif i<96: im=intro
        elif i<384: im=gameplay(i-96)
        elif i<480: im=gameplay(300+int((i-384)*.83))
        else: im=outro
        enc.stdin.write(im.tobytes())
if enc.returncode: raise SystemExit(enc.returncode)
