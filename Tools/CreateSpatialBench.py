"""Create the editable exhibit 09 level once, without changing the startup map."""
import unreal

MAP = "/Game/Gallery/Maps/L_09_SpatialDesigner"
SKIN = "/Game/Gallery/Designer/MI_Pearl"
MESH = "/Game/Gallery/Designer/SM_Vesper"
assets = unreal.EditorAssetLibrary
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for path in (MAP, MESH, SKIN):
    if assets.does_asset_exist(path):
        raise RuntimeError("Refusing to replace " + path)

finish = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    "MI_Pearl", "/Game/Gallery/Designer", unreal.MaterialInstanceConstant,
    unreal.MaterialInstanceConstantFactoryNew())
if not finish:
    raise RuntimeError("Could not create preview finish")
materials = unreal.MaterialEditingLibrary
materials.set_material_instance_parent(finish, assets.load_asset("/Game/Gallery/Workshop/M_WorkshopRelic"))
for key, value in {
    "Pigment": (0.70, 0.85, 0.97),
    "Spark": (0.04, 0.85, 0.97),
    "Inlay": (0.95, 0.45, 0.08),
}.items():
    # UE 5.8 writes the override but returns false. Compare the stored value.
    materials.set_material_instance_vector_parameter_value(finish, key, unreal.LinearColor(*value, 1.0))
    rgba = materials.get_material_instance_vector_parameter_value(finish, key)
    if any(abs(a - b) > 1e-4 for a, b in zip((rgba.r, rgba.g, rgba.b), value)):
        raise RuntimeError("Preview parameter not found " + key)
materials.update_material_instance(finish)
if not assets.save_loaded_asset(finish, False):
    raise RuntimeError("Could not save preview material")

mesh = unreal.GallerySpatialBench.create_vesper_sample()
if not mesh or not assets.save_loaded_asset(mesh, False):
    raise RuntimeError("Could not build the Vesper surface")
if not levels.new_level(MAP, False):
    raise RuntimeError("Could not create " + MAP)
bench = actors.spawn_actor_from_class(unreal.GallerySpatialBench, unreal.Vector(0, 0, 0))
bench.set_actor_label("09 - Vesper - Select for DreamGUI 3D Designer")
bench.set_editor_property("demo_view", True)
bench.get_editor_property("relic").set_static_mesh(mesh)

# Keep the projection surface a separate, non-interactive stage object.
backdrop = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(560, 0, 0))
backdrop.set_actor_label("Workshop - Star field")
wall = backdrop.get_editor_property("static_mesh_component")
wall.set_static_mesh(assets.load_asset("/Engine/BasicShapes/Cube"))
wall.set_material(0, assets.load_asset("/Game/Gallery/Workshop/M_WorkshopStars"))
wall.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
wall.set_editor_property("cast_shadow", False)
backdrop.set_actor_scale3d(unreal.Vector(0.20, 40, 35))

origin = unreal.Vector(-460, 0, 0)
start = actors.spawn_actor_from_class(unreal.PlayerStart, origin)
start.set_actor_label("Workshop - Camera origin")
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
editor.get_editor_world().get_world_settings().set_editor_property("default_game_mode", unreal.GalleryGameMode)
editor.set_level_viewport_camera_info(origin, unreal.Rotator())
if not levels.save_current_level() or not levels.load_level(MAP):
    raise RuntimeError("Level did not save and reload")
examples = [actor for actor in actors.get_all_level_actors() if isinstance(actor, unreal.GallerySpatialBench)]
if len(examples) != 1 or len(examples[0].get_editor_property("finishes").get_editor_property("zones")) != 4:
    raise RuntimeError("Expected four editable finish zones")
unreal.log("GALLERY SPATIAL BENCH READY " + MAP)
