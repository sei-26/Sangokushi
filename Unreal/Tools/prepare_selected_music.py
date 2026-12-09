"""Preserve supplied MP3s locally and prepare level-matched, natural-speed WAVs.
Run with --source-dir <folder containing four supplied MP3s> --ffmpeg <exe>.
Third-party audio stays out of the public Git repository; see MUSIC_CREDITS.md.
"""
import argparse, hashlib, json, re, shutil, subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TRACKS = [
    ('Kenran', '絢爛華麗.mp3', '南雲莉翠', '出会い・勝利後'),
    ('Shenxian', 'PerituneMaterial_Shenxian.mp3', 'PeriTune', '軍議・静かな会話・敗戦後'),
    ('Wuxia3', 'PerituneMaterial_Wuxia3.mp3', 'PeriTune', '初陣・通常戦闘'),
    ('Reika', '霊華ノ封刃.mp3', 'Tak_mfk', '大決戦'),
]

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--source-dir', type=Path, required=True)
    p.add_argument('--ffmpeg', required=True)
    a = p.parse_args()
    folder = ROOT / 'Unreal/ArtSource/SelectedMusic'
    folder.mkdir(parents=True, exist_ok=True)
    work = ROOT / 'Intermediate/selected-music'
    work.mkdir(parents=True, exist_ok=True)
    records = []
    for key, filename, artist, scene in TRACKS:
        src = a.source_dir / filename
        original = folder / filename
        if src.resolve() != original.resolve():
            shutil.copy2(src, original)
        scan = subprocess.run([a.ffmpeg, '-hide_banner', '-i', str(original),
            '-af', 'loudnorm=I=-18:TP=-2:LRA=11:print_format=json', '-f', 'null', '-'],
            capture_output=True, encoding='utf-8', errors='replace', check=True).stderr
        measured = json.loads(re.findall(r'\{[^{}]+\}', scan)[-1])
        gain = min(-18 - float(measured['input_i']), -2 - float(measured['input_tp']))
        # Constant gain preserves the source's dynamics. No pitch or speed edits.
        output = folder / ('S_Music_' + key + '.wav')
        subprocess.run([a.ffmpeg, '-hide_banner', '-y', '-i', str(original),
            '-map_metadata', '-1', '-af', f'volume={gain:.4f}dB',
            '-ar', '48000', '-ac', '2', '-c:a', 'pcm_s16le', str(output)],
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=True)
        import wave
        with wave.open(str(output)) as wav:
            duration = wav.getnframes() / wav.getframerate()
            assert wav.getnchannels() == 2 and wav.getsampwidth() == 2
        verify = subprocess.run([a.ffmpeg, '-hide_banner', '-i', str(output),
            '-af', 'loudnorm=I=-18:TP=-2:LRA=11:print_format=json', '-f', 'null', '-'],
            capture_output=True, encoding='utf-8', errors='replace', check=True).stderr
        final = json.loads(re.findall(r'\{[^{}]+\}', verify)[-1])
        assert abs(float(final['input_i']) + 18) < .1
        assert float(final['input_tp']) < -2
        records.append(dict(key=key, file=filename, artist=artist, scene=scene,
            sha256=hashlib.sha256(original.read_bytes()).hexdigest(),
            seconds=round(duration, 4), input_lufs=float(measured['input_i']),
            input_true_peak=float(measured['input_tp']), gain_db=round(gain, 4),
            output=str(output.relative_to(ROOT)), speed=1,
            verified_output_lufs=float(final['input_i']),
            verified_output_true_peak=float(final['input_tp']),
            loop='runtime 2.5-second tail/head crossfade; not a beat-aligned remix'))
        print(key, duration, 'gain', round(gain, 2), flush=True)
    (ROOT / 'Unreal/ArtSource/selected-music.json').write_text(
        json.dumps(records, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')

if __name__ == '__main__':
    main()
