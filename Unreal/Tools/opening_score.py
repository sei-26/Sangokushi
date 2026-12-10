"""Render the opening's narrated soundtrack from an explicit scene cue sheet."""
import json, re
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
    edit = json.loads((root / 'Unreal/ArtSource/Opening/Film/production-v1.json').read_text(encoding='utf-8'))
    segments = edit['narration']['segments']
    filters = [f"[0:a]asplit={len(segments)}" + ''.join(f'[n{i}]' for i in range(len(segments)))]
    parts = []
    cursor = 0
    for i, segment in enumerate(segments):
        gap = round(segment['sequence_start'] - cursor, 6)
        assert gap >= 0, 'Narration segments must not overlap'
        if gap:
            filters.append(f'anullsrc=r=48000:cl=stereo:d={gap}[gap{i}]')
            parts.append(f'[gap{i}]')
        length = segment['source_out'] - segment['source_in']
        filters.append(f"[n{i}]atrim=start={segment['source_in']}:end={segment['source_out']},asetpts=PTS-STARTPTS,aresample=48000,aformat=channel_layouts=stereo,afade=t=in:d=0.008,afade=t=out:st={length-.008}:d=0.008[a{i}]")
        parts.append(f'[a{i}]')
        cursor = segment['sequence_start'] + length
    filters += [
        ''.join(parts) + f"concat=n={len(parts)}:v=0:a=1,apad=whole_dur={sheet['duration']},atrim=end={sheet['duration']},asplit=3[voice][key][voicecheck]",
        f"[1:a]atrim=start={sheet['source_in']}:end={sheet['source_out']},asetpts=PTS-STARTPTS,aresample=48000,aformat=channel_layouts=stereo,equalizer=f=2200:t=q:w=0.8:g=-2.5,volume='{expression}':eval=frame,volume={sheet['bed_gain_db']}dB[bed]",
        '[bed][key]sidechaincompress=threshold=0.04:ratio=3:attack=25:release=450:knee=3,asplit=2[duck][musiccheck]',
        '[voice][duck]amix=inputs=2:duration=first:normalize=0,alimiter=limit=0.8414:level=false:latency=true[mix]'
    ]
    # Stems remain local, for quantitative checks and subsequent listening review.
    run(['-i', str(narration), '-i', str(music), '-filter_complex', ';'.join(filters),
         '-map', '[mix]', '-c:a', 'pcm_s24le', str(work / 'opening-mix-v2.wav'),
         '-map', '[voicecheck]', '-c:a', 'pcm_s16le', str(work / 'opening-voice-v2.wav'),
         '-map', '[musiccheck]', '-c:a', 'pcm_s24le', str(work / 'opening-music-v2.wav')], 'score-v2.log')
    # A valid encode can still have lost a trimmed speech segment. Check each
    # intended interval, and the deliberate silence after the final sentence.
    checks = []
    for i, segment in enumerate(segments):
        start = segment['sequence_start']
        end = start + segment['source_out'] - segment['source_in']
        run(['-i', str(work / 'opening-voice-v2.wav'), '-af',
             f'atrim=start={start}:end={end},volumedetect', '-f', 'null', '-'], f'voice-check-{i}.log')
        log = (work / f'voice-check-{i}.log').read_text(encoding='utf-8')
        peak = float(re.search(r'max_volume: ([-\d.]+)', log)[1])
        if peak < -40:
            raise ValueError(f'Narration segment {i} is missing or inaudible: {peak} dB')
        checks.append(dict(start=start, end=round(end, 3), peak_db=peak))
    run(['-i', str(work / 'opening-voice-v2.wav'), '-af',
         f"atrim=start={edit['ending_revision']['title_reveal']}:end={sheet['duration']},volumedetect",
         '-f', 'null', '-'], 'voice-title-check.log')
    tail = (work / 'voice-title-check.log').read_text(encoding='utf-8')
    tail_peak = float(re.search(r'max_volume: ([-\d.]+)', tail)[1])
    if tail_peak > -90:
        raise ValueError('Narration overlaps the wordless title interval')
    (work / 'voice-checks.json').write_text(json.dumps(dict(segments=checks, title_peak_db=tail_peak), indent=2), encoding='utf-8')
    return work / 'opening-mix-v2.wav'
