"""Create the first map once from a built editor. Refuse to overwrite existing authored content."""
import unreal

MAP = "/Game/Gallery/Maps/L_01_10000Buttons"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    raise RuntimeError("Refusing to replace " + MAP)
if not levels.new_level(MAP, False):
    raise RuntimeError("Could not create " + MAP)
wall = actors.spawn_actor_from_class(unreal.GalleryButtonWall, unreal.Vector(0, 0, 0))
wall.set_actor_label("01 - 10,000 Buttons - Play to benchmark")
start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 0))
start.set_actor_label("Gallery Camera Origin")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", unreal.GalleryGameMode)
if not levels.save_current_level() or not levels.load_level(MAP):
    raise RuntimeError("Could not save and reload " + MAP)
walls = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.GalleryButtonWall)]
if len(walls) != 1:
    raise RuntimeError("Expected exactly one gallery wall")
unreal.log("GALLERY MAP VERIFIED " + MAP)
