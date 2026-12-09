"""Render the opening's narrated soundtrack from an explicit scene cue sheet."""
import json
from pathlib import Path

def render(root: Path, run):
    work = root / 'Intermediate/origin-film'
    sheet = json.loads((root / 'Unreal/ArtSource/Opening/Film/score-v2.json').read_text(encoding='utf-8'))
    music = root / sheet['source']
    if not music.is_file():
        raise FileNotFoundError('Prepare the supplied Wuxia3 with prepare_selected_music.py first: ' + str(music))
    points = sheet['envelope']
    assert points[0]['time'] == 0 and points[-1]['time'] == sheet['duration']
    expression = '0'
    for start, end in reversed(list(zip(points, points[1:]))):
        a, b, x, y = start['time'], end['time'], start['gain'], end['gain']
        assert b > a and 0 <= x <= 1 and 0 <= y <= 1
        segment = f'{x}+({y-x})*(t-{a})/{b-a}'
        expression = f'if(lt(t,{b}),{segment},{expression})'
    narration = root / 'Unreal/ArtSource/Opening/Narration/origin-narration-v2.wav'
    filters = [
        '[0:a]asplit=2[n0][n1]',
        '[n0]atrim=start=0:end=20.397,asetpts=PTS-STARTPTS[a0]',
        '[n1]atrim=start=23.085:end=36.968,asetpts=PTS-STARTPTS[a1]',
        '[a0][a1]concat=n=2:v=0:a=1,aresample=48000,aformat=channel_layouts=stereo,adelay=800:all=1,apad=whole_dur=36,atrim=end=36,asplit=3[voice][key][voicecheck]',
        f"[1:a]atrim=start={sheet['source_in']}:end={sheet['source_out']},asetpts=PTS-STARTPTS,aresample=48000,aformat=channel_layouts=stereo,equalizer=f=2200:t=q:w=0.8:g=-2.5,volume='{expression}':eval=frame,volume={sheet['bed_gain_db']}dB[bed]",
        '[bed][key]sidechaincompress=threshold=0.04:ratio=3:attack=25:release=450:knee=3,asplit=2[duck][musiccheck]',
        '[voice][duck]amix=inputs=2:duration=first:normalize=0,alimiter=limit=0.8414:level=false:latency=true[mix]'
    ]
    # Stems remain local, for quantitative checks and subsequent listening review.
    run(['-i', str(narration), '-i', str(music), '-filter_complex', ';'.join(filters),
         '-map', '[mix]', '-c:a', 'pcm_s24le', str(work / 'opening-mix-v2.wav'),
         '-map', '[voicecheck]', '-c:a', 'pcm_s16le', str(work / 'opening-voice-v2.wav'),
         '-map', '[musiccheck]', '-c:a', 'pcm_s24le', str(work / 'opening-music-v2.wav')], 'score-v2.log')
    return work / 'opening-mix-v2.wav'
