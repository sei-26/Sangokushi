"""24s trailer. Run from repository root with Python/Pillow and FFmpeg as first arg.
Capture GunyuChainReel at 2560x1440 as in render_chain_trailer.py, using
Intermediate/promoHQ as UserDir. Requires the local Reika WAV and Windows fonts.
Second arg is MP4 destination, or --proof to show the cut sequence.
"""
from PIL import Image, ImageDraw, ImageFont, ImageOps
from pathlib import Path
from functools import lru_cache
from math import sin, exp
import sys, subprocess, random

W,H=1920,1080
black=(5,9,13)
gold='#f4cd83'
paper='#fff7e4'
red='#b62e20'
root=Path('Unreal/ArtSource')
frames=Path('Intermediate/promoHQ/Saved/Reel')
officers=['liu','guan','zhang']
names=['劉備','関羽','張飛']
tactics=['誘導','伏兵','突破']
cuts=[222,271,321]
rnd=random.Random(182)
sparks=[(rnd.randrange(W),rnd.randrange(H),rnd.uniform(.6,3),rnd.uniform(1,4)) for _ in range(75)]

def clamp(t):
    return max(0,min(1,t))

@lru_cache(None)
def art(name):
    return Image.open(root/(name+'.png')).convert('RGBA')

@lru_cache(None)
def font(px,style):
    return ImageFont.truetype('C:/Windows/Fonts/'+['yumindb.ttf','YuGothB.ttc','HGRGY.TTC'][style],px)

def text(im,x,y,s,px,c=paper,style=0,space=0):
    d=ImageDraw.Draw(im)
    face=font(px,style)
    if not space:
        d.text((x,y),s,font=face,fill=c,anchor='mm',stroke_width=int(px>80),stroke_fill='#261913')
    else:
        for j,ch in enumerate(s):
            text(im,x+(j-(len(s)-1)/2)*(px+space),y,ch,px,c,style)

@lru_cache(None)
def grad(start,end,axis):
    mask=Image.new('L',(W,1))
    mask.putdata([round(255*clamp((i/W-start)/(end-start))) for i in range(W)])
    if axis: mask=mask.transpose(Image.Transpose.ROTATE_270)
    return mask.resize((W,H))

def shade(im,a,b,axis=False):
    im.paste(black,(0,0,W,H),grad(a,b,axis))

def plate(file):
    return ImageOps.fit(art(file).convert('RGB'),(W,H))

def embers(im,k):
    d=ImageDraw.Draw(im,'RGBA')
    for x,y,v,l in sparks:
        x=(x+k*v*.45)%W
        y=(y-k*v)%H
        d.line((x,y,x+l,y-l*1.6),(255,181,78,int(94+80*sin(k*.12+x))),round(l*.6))

def tag(im,x,y,s):
    text(im,x,y,s,30,gold,1,5)
    d=ImageDraw.Draw(im)
    for side in (-1,1):
        a=x+side*(len(s)*18+35)
        d.line((a,y,a+side*110,y),gold,2)
        d.polygon([(a-6,y),(a,y-6),(a+6,y),(a,y+6)],gold)

def stamp(im,x,y,s):
    d=ImageDraw.Draw(im)
    d.rectangle((x-27,y-50,x+27,y+50),red)
    d.rectangle((x-23,y-46,x+23,y+46),outline='#f6c298',width=2)
    for j,c in enumerate(s): text(im,x,y-21+42*j,c,38,paper,2)

@lru_cache(6)
def footage(k):
    return Image.open(frames/f'f{k:04}.png').convert('RGB')

def crop(k,box,size):
    return footage(k).resize(size,Image.Resampling.BICUBIC,box=tuple(a*10/3 for a in box))

@lru_cache(None)
def portrait(j):
    p=art('Novel/'+officers[j]+'-conversation-v1')
    return p.crop((0,0,1024,850)).resize((1260,1046),Image.Resampling.LANCZOS)

def panel(im,j,x,width,offset):
    hero=portrait(j)
    layer=Image.new('RGB',(W,H),['#18314a','#123331','#47201b'][j])
    layer.paste(hero,(x+width//2-614+offset,68),hero)
    mask=Image.new('L',(W,H))
    ImageDraw.Draw(mask).polygon([(x+125,0),(x+width+117,0),(x+width-133,H),(x-125,H)],255)
    im.paste(layer,(0,0),mask)
    ImageDraw.Draw(im).line((x+122,0,x-128,H),gold,3)

def trio(k):
    im=Image.new('RGB',(W,H),black)
    for j in range(3):
        dt=k-j*7
        if dt>=0: panel(im,j,j*640,640,round(115*exp(-.46*dt)))
    shade(im,.55,.91,True)
    for j in range(3):
        if k>=j*7: text(im,298+j*640,809,names[j],106,paper,2,14)
    embers(im,k)
    return im

def board(k):
    j=min(2,(k-150)//24)
    dt=k-150-j*24
    im=Image.new('RGB',(W,H),black)
    # The preview, including its arrows and percentages, is captured in game.
    im.paste(crop([36,70,98][j],(28,68,452,323),(1357,816)),(0,132))
    panel(im,j,1360,780,round(140*exp(-dt*.4)))
    shade(im,.59,.93,True)
    text(im,1570,760,names[j],100,paper,2,9)
    text(im,1570,862,tactics[j],45,gold,0,12)
    for i in range(3):
        col=gold if i<=j else '#81959c'
        x=125+i*327
        ImageDraw.Draw(im).line((x,796,x+290,796),col,4)
        text(im,x+145,858,names[i]+'  '+tactics[i] if i<=j else '・',40,col)
    return im

def battle(k):
    j=0 if k<271 else 1 if k<321 else 2
    t=k-cuts[j]
    f=120+t if j==0 else 169+t if j==1 else (219+round(t*1.49) if k<345 else min(280,255+round((k-358)*.69)))
    im=Image.new('RGB',(W,H),black)
    im.paste(crop(f,(0,52,768,319),(1920,668)),(0,132))
    d=ImageDraw.Draw(im)
    d.line((0,801,W,801),'#836b48',2)
    stamp(im,144,876,['一手','二手','三手'][j])
    text(im,350,875,names[j],74,gold,2,8)
    text(im,1040,874,['敵を森へ誘い出す','伏兵で敵の列を乱す','一気に突破する'][j],57,paper,0,6)
    for i in range(3):
        x=1610+i*64
        d.polygon([(x-18,876),(x,858),(x+18,876),(x,894)],gold if i<=j else '#374249')
    return im
@lru_cache(None)
def scene(n):
    if n==1:
        im=plate('Novel/first-road-v1')
        shade(im,.73,-.04)
        tag(im,521,357,'一八四年　黄巾の乱')
        text(im,520,536,'民の退路が、',87)
        text(im,520,678,'断たれる。',110,gold,2)
    elif n==2:
        im=plate('Novel/command-tent-v2')
        shade(im,.35,.83)
        a=art('Opening/strategist-command-v1')
        im.paste(a,(-238,134),a)
        tag(im,1455,363,'軍師の策')
        text(im,1410,533,'三手で、',102,gold,2)
        text(im,1410,661,'道を開く。',100)
    elif n==3:
        im=plate('Novel/first-road-v1')
        shade(im,.64,-.09)
        h=art('Novel/zhang-warm-v1')
        im.paste(h,(975,122),h)
        tag(im,548,346,'張飛')
        text(im,535,503,'「軍師、見ろよ。',78)
        text(im,605,639,'あいつら、道を通っていく！」',62,gold)
    else:
        im=plate('Opening/empire-dawn-v1')
        shade(im,.88,-.24)
        shade(im,.53,1.04,True)
        tag(im,696,321,'三国志 戦略シミュレーション')
        text(im,675,526,'群雄戦線',248,paper,2,3)
        stamp(im,1224,537,'軍師')
        text(im,696,757,'次の一手は、あなたが決める。',48,gold,0,5)
        text(im,960,899,'開発中のゲーム映像を使用　　｜　　音楽　霊華ノ封刃  /  Tak_mfk',25,paper,1)
    return im

def shot(k):
    if k<36: im=trio(k)
    elif k<150: im=scene(1 if k<94 else 2).copy()
    elif k<222: im=board(k)
    elif 345<=k<358:
        im=Image.new('RGB',(W,H),black)
        text(im,1000,528,'今だ。',176,paper,2,13)
    elif k<396: im=battle(k)
    elif k<480: im=scene(3).copy()
    else: im=scene(4).copy()
    if 36<=k<150 or 345<=k<358 or k>=396: embers(im,k)
    return im

def compose(k):
    im=shot(k)
    # Angled gold-edged transition between the illustrated story panels.
    for cut in (36,94,150,396,480):
        if cut-5<=k<cut+6:
            x=(k-cut+5)*250-100
            mask=Image.new('L',(W,H))
            ImageDraw.Draw(mask).polygon([(0,0),(x,0),(x-300,H),(0,H)],255)
            im=Image.composite(shot(max(k,cut)),shot(min(k,cut-1)),mask)
            draw=ImageDraw.Draw(im)
            draw.polygon([(x-55,0),(x+75,0),(x-225,H),(x-355,H)],black)
            draw.line((x+75,0,x-225,H),gold,5)
    if k in (358,359,360):
        im=Image.blend(im,Image.new('RGB',(W,H),'#ffe1ad'),[.54,.20,.06][k-358])
    d=ImageDraw.Draw(im)
    d.rectangle((0,0,W,131),black)
    d.rectangle((0,948,W,H),black)
    return im

if __name__=='__main__' and sys.argv[2]=='--proof':
    grid=Image.new('RGB',(1440,1080))
    for i,k in enumerate([25,61,110,162,185,207,232,254,280,305,333,352,365,385,425,508]):
        grid.paste(compose(k).resize((360,202)),(i%4*360,i//4*202))
    grid.crop((0,0,1440,808)).save('Intermediate/cutcheck.jpg',quality=93)
    sys.exit()

# Frame numbers on the edited timeline.
cues=[(0,'Command',.7),(7,'Command',.62),(14,'Command',.7),
      (36,'March',.4),(94,'TacticSupportV1',.58),
      (150,'TacticConnectV1',.65),(174,'TacticConnectV1',.65),(198,'TacticConnectV1',.78),
      (222,'March',.8),(248,'TacticConnectV1',.76),(271,'Command',.65),
      (297,'TacticCombo2V1',.88),(297,'Impact',.68),(321,'Command',.77),
      (358,'TacticCombo3V1',1.05),(358,'Impact',.96),(396,'TacticSupportV1',.53),
      (480,'Command',.76)]

def encode(render,cues,points,start,duration,trim_db=3.6):
    args=[sys.argv[1],'-v','error','-y','-f','rawvideo','-pixel_format','rgb24','-video_size','1920x1080',
          '-framerate','24','-i','-','-i',str(root/'SelectedMusic/S_Music_Reika.wav')]
    reuse = len(sys.argv)==4
    if reuse:
        args[4:args.index('-i')+2]=['-i',sys.argv[3]]
    gain='1'
    for (a,x),(b,y) in reversed(list(zip(points,points[1:]))):
        gain=f'if(lt(t,{b}),{x}+({y}-{x})*(t-{a})/{b-a},{gain})'
    mix=[f"[1:a]atrim=start={start}:duration={duration},asetpts=PTS-STARTPTS,asetnsamples=n=480,volume='{gain}':eval=frame,afade=t=in:d=0.02,afade=t=out:st={duration-1.55}:d=1.55[m]"]
    for i,(frame,name,level) in enumerate(cues):
        args+=['-i',str(root/f'Audio/S_{name}.wav')]
        mix.append(f'[{i+2}:a]volume={level},adelay={round(frame*1000/24)}:all=1[e{i}]')
    mix.append('[m]'+''.join(f'[e{i}]' for i in range(len(cues)))+
               f'amix=inputs={len(cues)+1}:normalize=0,volume={trim_db}dB,alimiter=limit=0.82:level=false:latency=true,atrim=duration={duration}[a]')
    args+=['-filter_complex',';'.join(mix),'-map','0:v','-map','[a]','-vf',
           f'fade=in:0:3,fade=out:{duration*24-18}:18,scale=out_color_matrix=bt709,format=yuv420p',
           '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
           '-c:v','libx264','-crf','16','-preset','fast','-c:a','aac','-b:a','256k','-ar','48000','-ac','2',
           '-movflags','+faststart','-metadata','title=群雄戦線 ｜ 三手で、道を開く。',
           '-metadata','comment=Music: 霊華ノ封刃 / Tak_mfk. Excerpt and game SFX mix. https://booth.pm/ja/items/7650812',sys.argv[2]]
    if reuse:
        args[args.index('-vf'):args.index('-c:a')]=['-c:v','copy']
        subprocess.run(args,check=True)
        return
    with subprocess.Popen(args,stdin=subprocess.PIPE) as enc:
        for k in range(duration*24):
            enc.stdin.write(render(k).tobytes())
    if enc.returncode: raise SystemExit(enc.returncode)

if __name__=='__main__':
    points=[(0,1),(1.5,1),(1.9,.72),(3.8,.72),(4,1),(6,.8),(9.2,1.1),
            (10.31,.78),(10.7,1),(12.37,.79),(12.7,1.08),(14.22,1.1),
            (14.38,.04),(14.86,.04),(14.918,1.1),(16.3,1.06),(16.7,.7),(19.55,.7),(20,1.14),(24,1)]
    encode(compose,cues,points,9.003,24)
