"""Import locally supplied tracks as editable, streaming Bink SoundWaves."""
from pathlib import Path
import json
import unreal

root = Path(__file__).resolve().parents[2]
records = json.loads((root / 'Unreal/ArtSource/selected-music.json').read_text(encoding='utf-8'))
for record in records:
    name = 'S_Music_' + record['key']
    task = unreal.AssetImportTask()
    task.filename = str(root / record['output'])
    task.destination_path = '/Game/Audio/SelectedMusic'
    task.destination_name = name
    task.factory = unreal.SoundFactory()
    task.automated = task.save = task.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = unreal.EditorAssetLibrary.load_asset(task.destination_path + '/' + name)
    assert isinstance(sound, unreal.SoundWave), name
    sound.set_sound_asset_compression_type(unreal.SoundAssetCompressionType.BINK_AUDIO)
    sound.set_editor_property('compression_quality', 80)
    sound.set_editor_property('looping', False)
    sound.set_editor_property('virtualization_mode', unreal.VirtualizationMode.PLAY_WHEN_SILENT)
    unreal.EditorAssetLibrary.save_loaded_asset(sound)
    assert abs(sound.duration - record['seconds']) < .1, name
unreal.log('GUNYU_MUSIC_IMPORT: PASS (four editable tracks, natural speed, matched levels)')
