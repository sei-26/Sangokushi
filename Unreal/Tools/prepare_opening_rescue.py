"""Import the opening's original rescue plate, keeping fine silk/ink detail.

UnrealEditor-Cmd <project> -run=pythonscript -script=<this file>
-unattended -nosound -RenderOffscreen
"""
from pathlib import Path
import runpy
import unreal

runpy.run_path(str(Path(__file__).with_name('import_art.py')))
for name in ('T_OpeningRescuePassV1', 'T_OpeningStrategistCommandV1'):
    texture = unreal.EditorAssetLibrary.load_asset('/Game/Art/Opening/' + name)
    assert isinstance(texture, unreal.Texture2D), name
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('never_stream', True)
    assert unreal.EditorAssetLibrary.save_loaded_asset(texture), name
    assert texture.blueprint_get_size_x() >= 1300, name
unreal.log('GUNYU_OPENING_RESCUE_ASSET: PASS (original pass, protagonist command pose, UI textures, no mip blur)')
