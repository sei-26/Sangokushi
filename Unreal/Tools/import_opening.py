"""Import the original panorama and dawn score.

Run through UnrealEditor-Cmd -run=pythonscript -script=<this file>
-unattended -AllowCommandletAudio (omit -nosound so audio can be compressed).
"""
from pathlib import Path
import runpy
import unreal

root = Path(__file__).resolve().parents[2]
runpy.run_path(str(root / 'Unreal/Tools/import_art.py'))
name = '/Game/Audio/S_OpeningDawnV1'
if not unreal.EditorAssetLibrary.does_asset_exist(name):
    task = unreal.AssetImportTask()
    task.filename = str(root / 'App/Music/banner-of-dawn.wav')
    task.destination_path = '/Game/Audio'
    task.destination_name = 'S_OpeningDawnV1'
    task.factory = unreal.SoundFactory()
    task.automated = task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
score = unreal.EditorAssetLibrary.load_asset(name)
assert isinstance(score, unreal.SoundWave)
score.set_sound_asset_compression_type(unreal.SoundAssetCompressionType.PCM)
score.set_editor_property('virtualization_mode', unreal.VirtualizationMode.PLAY_WHEN_SILENT)
unreal.EditorAssetLibrary.save_loaded_asset(score)
assert 40 < score.duration < 46
unreal.log('GUNYU_OPENING_ASSETS: PASS (original panorama and original dawn score)')
