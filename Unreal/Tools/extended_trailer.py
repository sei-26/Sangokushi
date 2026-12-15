"""60s gameplay guide. Same arguments and source reel as directors_cut.py.
Additional 2560x1440 -GunyuSimple -GunyuCapture trial.png under
Intermediate/call-guide{key}/Saved from the following previews:
0: -FirstExperience=0 -EncounterPage=2; 1 and 2: -FirstExperience=1 or 2;
Alt: -FirstExperience=1 -FirstRoad=1; M3/M4: -GrandPreview=3 or 4 -GrandPhase=0.
"""
from functools import lru_cache
from pathlib import Path
from math import sin, pi
import sys
from PIL import Image, ImageDraw
import directors_cut as pv

ink, gold, white = pv.black, pv.gold, pv.paper
text, tag = pv.text, pv.tag

@lru_cache(None)
def still(key):
    return Image.open(Path(f'Intermediate/call-guide{key}/Saved/trial.png')).convert('RGB')

def grab(key,box,width):
    x,y,r,b=box
    return still(key).resize((width,round(width*(b-y)/(r-x))),Image.Resampling.LANCZOS,
                             box=tuple(a*10/3 for a in box))

def blank():
    return Image.new('RGB',(1920,1080),ink)

@lru_cache(None)
def page(key):
    im=blank()
    if key=='question':
        im.paste(grab(0,(16,60,752,323),1920),(0,132))
        text(im,960,883,'あなたは、劉備たちに策を授ける軍師。',52,gold)
    elif key=='road':
        tag(im,960,224,'同じ退路を開く、二つの策')
        for i,src in enumerate(['Alt',1]):
            x=80+910*i
            im.paste(grab(src,(20,57,250,218) if not i else (262,57,492,218),850),(x,284))
            # Keep the portrait and in-game role label. Editorial caption below.
            ImageDraw.Draw(im).rectangle((x,731,x+850,930),ink)
            text(im,x+425,788,['劉備を出口へ','関羽を森へ'][i],58,gold)
            text(im,x+425,880,['二人が敵を引き受ける','伏兵で先鋒を崩す'][i],41)
    elif key=='compare':
        im.paste(grab(2,(305,134,577,318),1020),(0,132))
        shade_start=0.45
        pv.shade(im,shade_start,.55)
        tag(im,1450,249,'初陣の損害予測')
        im.paste(grab(2,(581,130,751,249),770),(1065,328))
    elif key=='forecast':
        im.paste(pv.crop(102,(24,65,744,321),(1920,683)),(0,132))
        text(im,960,880,'三撃目は火力150％。ただし、三人とも行動を使い切る。',48,gold)
    elif key=='result':
        tag(im,960,221,'初陣の結果')
        for x,name,val in [(420,'帰還兵','4,140'),(960,'損失','60'),(1500,'信頼','10')]:
            text(im,x,354,name,44,gold,0,8)
            text(im,x,481,val,102)
        im.paste(pv.crop(350,(18,232,587,307),(1640,216)),(140,572))
        text(im,960,867,'帰還兵と残った兵糧、武将の信頼を次の戦いへ。',49,gold)
    elif key in ('M3','M4'):
        yellow=key=='M3'
        im.paste(grab(key,(2,98,570,319),1920),(0,132))
        pv.shade(im,.57,.82,True)
        text(im,960,721,'黄巾の乱　広宗' if yellow else '反董卓連合　汜水',64,gold,0,6)
        text(im,960,855,'北の仲間を救うか、中央を突破するか。' if yellow else
             '曹操と川を渡り、徐栄の軍を崩せ。',57)
    return im

def line(im,x,y,length):
    d=ImageDraw.Draw(im)
    d.line((x,y,x+length,y),gold,4)
    d.ellipse((x+length-6,y-6,x+length+6,y+6),gold)

def draft(k):
    step,dt=divmod(k-480,72)
    im=pv.board(150+24*step+min(dt,23))
    # Mark the acting officer on the actual plan, not the enemy's predicted hex.
    x,y=[(450,665),(450,408),(525,540)][step]
    d=ImageDraw.Draw(im)
    radius=84+round(8*sin(dt*pi/22))
    for a in (12,102,192,282):
        d.arc((x-radius,y-radius,x+radius,y+radius),a,a+66,gold,5)
    d.rectangle((0,766,1260,948),ink)
    line(im,85,782,int(1070*min(1,(dt+1)/16)))
    text(im,625,865,['劉備が退き、敵を森の前へ。','関羽が伏兵で襲い、敵を混乱させる。',
                     '混乱した敵を、張飛の突破で仕留める。'][step],49)
    return im

def shot(k):
    if k<48: return pv.trio(k)
    if k<120: return pv.scene(1).copy()
    if k<216: return page('question').copy()
    if k<312:
        im=page('road').copy()
        if k>=260:
            line(im,1005,930,round(820*min(1,(k-259)/15)))
            pv.stamp(im,1755,803,'採用')
        return im
    if k<384: return pv.scene(2).copy()
    if k<480:
        im=page('compare').copy()
        j=int(k>=432)
        y=402+j*226
        ImageDraw.Draw(im).rounded_rectangle((1065,y,1835,y+220+j*24),14,outline=gold,width=5)
        text(im,505,890,['単独なら、二人を残せる。','連鎖なら、敵兵を一気に削れる。'][j],50,gold)
        return im
    if k<696: return draft(k)
    if k<792: return page('forecast').copy()
    if k<966: return pv.shot(222+k-792)
    if k<1056: return pv.scene(3).copy()
    if k<1152: return page('result').copy()
    if k<1248: return page('M3').copy()
    if k<1344: return page('M4').copy()
    return pv.scene(4).copy()

def compose(k):
    im=shot(k)
    for cut in (48,120,216,312,384,480,696,792,966,1056,1152,1248,1344):
        if cut-5<=k<cut+6:
            x=(k-cut+5)*250-100
            mask=Image.new('L',im.size)
            ImageDraw.Draw(mask).polygon([(0,0),(x,0),(x-300,1080),(0,1080)],255)
            im=Image.composite(shot(max(k,cut)),shot(min(k,cut-1)),mask)
            d=ImageDraw.Draw(im)
            d.line((x,0,x-300,1080),ink,85)
            d.line((x+45,0,x-255,1080),gold,5)
    if 48<=k<120 or 312<=k<384 or 966<=k<1056 or k>=1344: pv.embers(im,k)
    if 928<=k<=930:
        im=Image.blend(im,Image.new('RGB',im.size,'#ffe1ad'),[.54,.2,.06][k-928])
    d=ImageDraw.Draw(im)
    d.rectangle((0,0,1920,131),ink)
    d.rectangle((0,948,1920,1080),ink)
    if 120<=k<1344 and not 915<=k<928:
        text(im,205,73,'群雄戦線',44,gold,2,6)
        idx=sum(k>=x for x in (384,792,966,1152))
        text(im,1620,74,['壱　軍議','弐　連鎖を組む','参　合戦','肆　戦果','伍　次の戦い'][idx],31,white,1,3)
        line(im,96,1009,round(1728*(k-120)/1224))
    return im

if __name__=='__main__':
    if sys.argv[2]=='--proof':
        grid=Image.new('RGB',(1440,1212))
        for i,k in enumerate([35,70,149,243,285,344,407,456,519,581,660,745,806,873,899,920,936,950,986,1095,1181,1296,1365,1400]):
            grid.paste(compose(k).resize((360,202)),(i%4*360,i//4*202))
        grid.save('Intermediate/longcheck.jpg',quality=95)
        sys.exit()
    cues=pv.cues[:3]+[(48,'March',.52),(120,'Command',.4),(260,'TacticConnectV1',.59),
          (312,'TacticSupportV1',.57),(384,'Command',.38),(432,'Command',.4),
          (480,'TacticConnectV1',.62),(552,'TacticConnectV1',.65),(624,'TacticConnectV1',.75),
          (696,'Command',.56)]+[(k+570,n,v) for k,n,v in pv.cues if 222<=k<480]+[
          (1056,'Command',.42),(1152,'March',.58),(1248,'March',.62),(1344,'Command',.82)]
    envelope=[(0,1),(2,1),(3,.8),(5,.72),(11,.73),(13,1),(16,.74),(20,.91),(29,1.03),
              (32,.74),(33,1.06),(36,1),(37.98,1),(38.12,.035),(38.62,.035),(38.68,1.09),
              (40,1),(40.6,.71),(47,.72),(48,1),(55,1),(56,1.07),(60,1)]
    pv.encode(compose,cues,envelope,6.05,60,3.0)
