"""Compose the reviewed moving shots with the corrected 'tami' narrator.
Natural-speed source cuts only. Preserve original footage and all watermarks.
Run: python Unreal/Tools/render_opening_movie.py --ffmpeg <ffmpeg executable>
"""
import argparse,json,subprocess,re
import opening_score
from pathlib import Path
root=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('--ffmpeg',required=True);p.add_argument('--audio-only',action='store_true');args=p.parse_args()
film=root/'Unreal/ArtSource/Opening/Film'
work=root/'Intermediate/origin-film';work.mkdir(parents=True,exist_ok=True)
out=root/'Unreal/Content/Movies/OriginOpeningV1.mp4';out.parent.mkdir(parents=True,exist_ok=True)
timing=json.loads((film.parent/'Narration/origin-narration-v2-timing.json').read_text(encoding='utf-8'))
chars=timing['original_characters'];spoken=''.join(c['text'] for c in chars)
edit=json.loads((film/'production-v1.json').read_text(encoding='utf-8'))
segments=edit['narration']['segments']
voice_end=max(s['sequence_start']+s['source_out']-s['source_in'] for s in segments)
anchors=[
('時は','時は、西暦一八四年。後漢末。'),
('漢王朝','漢王朝の威光は衰え、'),
('飢えた','飢えた民は、黄巾の旗の下に立ち上がった。'),
('天下を','天下を覆う戦火は、\\N名もなき若者からも、故郷を奪った。'),
('仇を','仇を討てば、取り戻せる。'),
('そう信じ','そう信じて仕掛けた策は敗れ、\\N仲間さえ、見失った。'),
('りゅうび','劉備、関羽、張飛。'),
('故郷を奪われ','故郷を奪われる乱世を、\\N自らの策で終わらせる。')]
cues=[]
for anchor,text in anchors:
    i=spoken.index(anchor);t=chars[i]['start_time']
    segment=next(s for s in segments if s['source_in']<=t<s['source_out'])
    cues.append({'start':round(segment['sequence_start']+t-segment['source_in'],3),'text':text})
for i,c in enumerate(cues):
    c['end']=cues[i+1]['start'] if i+1<len(cues) else round(voice_end,3)
    assert c['end']>c['start']
    assert max(map(len,c['text'].split('\\N')))<32
def stamp(t):
    cs=round(t*100);return f'{cs//360000}:{cs//6000%60:02}:{cs//100%60:02}.{cs%100:02}'
ass="""[Script Info]
ScriptType: v4.00+
PlayResX: 1280
PlayResY: 720
WrapStyle: 2
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Narration,BIZ UDMincho,30,&H00F5F4ED,&H00FFFFFF,&H00201915,&H80000000,0,0,0,0,100,100,0,0,1,2,1,2,100,100,96,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
for c in cues:ass+=f"Dialogue: 0,{stamp(c['start'])},{stamp(c['end'])},Narration,,0,0,0,,{c['text']}\n"
(film/'origin-v1.ass').write_text(ass,encoding='utf-8')
(film/'caption-cues-v1.json').write_text(json.dumps(cues,ensure_ascii=False,indent=2),encoding='utf-8')
def srt(t):
    ms=round(t*1000);return f'{ms//3600000:02}:{ms//60000%60:02}:{ms//1000%60:02},{ms%1000:03}'
(film/'origin-v1.srt').write_text('\n\n'.join(f"{i+1}\n{srt(c['start'])} --> {srt(c['end'])}\n"+c['text'].replace('\\N','\n') for i,c in enumerate(cues))+'\n',encoding='utf-8')
def run(argv,log):
    with (work/log).open('w',encoding='utf-8') as f:subprocess.run([args.ffmpeg,'-hide_banner','-y',*argv],cwd=root,stdout=f,stderr=subprocess.STDOUT,check=True)
mix=opening_score.render(root,run)
metadata=['-metadata','artist=PeriTune (music); original game narration and visuals',
          '-metadata','comment=Music: Wuxia3 / PeriTune; excerpt, EQ, scene fades and narration mix. CC BY 4.0. https://peritune.com/blog/2021/05/22/wuxia3/ https://creativecommons.org/licenses/by/4.0/']
staged=work/'OriginOpeningV1-scored.mp4'
if args.audio_only:
    if not out.is_file():raise FileNotFoundError('Use a full render before --audio-only')
    run(['-i',str(out),'-i',str(mix),'-map','0:v:0','-map','1:a:0','-c:v','copy',
         '-c:a','aac','-b:a','256k','-ar','48000',*metadata,'-movflags','+faststart',str(staged)],'render.log')
else:
    inputs=[]
    for clip in edit['clips']:inputs+=['-i',str(film/clip['file'])]
    inputs+=['-i',str(mix)]
    filters=[]
    cursor=0
    for i,clip in enumerate(edit['clips']):
        assert abs(cursor-clip['sequence_start'])<.001, 'Picture cuts must be contiguous'
        cursor+=clip['source_out']-clip['source_in']
        filters.append(f"[{i}:v]setpts=PTS-STARTPTS,fps=30:start_time=0,trim=start={clip['source_in']}:end={clip['source_out']},setpts=PTS-STARTPTS,scale=1280:720:force_original_aspect_ratio=decrease,pad=1280:720:(ow-iw)/2:(oh-ih)/2,setsar=1[v{i}]")
    assert abs(cursor-edit['format']['duration'])<.001
    filters+=['[v0][v1][v2]concat=n=3:v=1:a=0[picture]',
              "[picture]ass=Unreal/ArtSource/Opening/Film/origin-v1.ass:fontsdir=Unreal/Content/UI/Fonts[v]"]
    run(inputs+['-filter_complex',';'.join(filters),'-map','[v]','-map','3:a:0','-c:v','libx264','-crf','18','-preset','medium','-pix_fmt','yuv420p',
                '-c:a','aac','-b:a','256k','-ar','48000',*metadata,'-movflags','+faststart',str(staged)],'render.log')
run(['-i',str(staged),'-f','null','-'],'staged-decode.log')
out.write_bytes(staged.read_bytes())
run(['-i',str(out),'-f','null','-'],'decode.log')
run(['-i',str(out),'-af','loudnorm=I=-16:TP=-1.5:print_format=json','-f','null','-'],'loudness.log')
run(['-i',str(out),'-vf','fps=1,scale=320:-1,tile=6x6','-frames:v','1',str(work/'contact.jpg')],'contact.log')
print(out)
