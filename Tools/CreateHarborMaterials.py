"""Build the four original Beacon Bay materials. Run with the Gallery editor's Python commandlet."""
from pathlib import Path

import unreal

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
ROOT = "/Game/Gallery/Harbor"
TOOLS = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / "Tools" / "Harbor"
SOURCE = "Gallery.Harbor.MaterialSource"
INPUTS = {
    "Paint": ("PointWS", "EyeWS", "Dusk", "Ink", "SurfaceUV", "FaceNormal"),
    "Sky": ("PointWS", "EyeWS", "Dusk", "Clock"),
    "Sea": ("PointWS", "EyeWS", "Dusk", "Clock", "Wake"),
    "Glow": ("SurfaceUV", "Ink", "Dusk"),
}


def source_node(mat, name, row):
    kind = {
        "PointWS": unreal.MaterialExpressionWorldPosition,
        "EyeWS": unreal.MaterialExpressionCameraPositionWS,
        "SurfaceUV": unreal.MaterialExpressionTextureCoordinate,
        "FaceNormal": unreal.MaterialExpressionPixelNormalWS,
        "Ink": unreal.MaterialExpressionVertexColor,
        "Wake": unreal.MaterialExpressionVectorParameter,
    }.get(name, unreal.MaterialExpressionScalarParameter)
    node = LIB.create_material_expression(mat, kind, -900, row * 200)
    if name in ("Dusk", "Clock", "Wake"):
        node.set_editor_property("parameter_name", name)
    return node


def author(part, names):
    # The packaged game reads the saved materials directly. The source files are editor-only.
    code = (TOOLS / (part + ".ush")).read_text(encoding="utf-8")
    name = "M_Harbor" + part
    path = ROOT + "/" + name
    owner = "CreateHarborMaterials/" + part
    if ASSETS.does_asset_exist(path):
        mat = ASSETS.load_asset(path)
        if not mat or ASSETS.get_metadata_tag(mat, SOURCE) != owner:
            raise RuntimeError("Refusing to replace an unrelated asset at " + path)
        expr = LIB.get_material_property_input_node(mat, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        if expr and isinstance(expr, unreal.MaterialExpressionCustom) and expr.get_editor_property("code") == code:
            unreal.log("HARBOR unchanged " + path)
            return
        LIB.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not author " + path)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    if part == "Glow":
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    shader = LIB.create_material_expression(mat, unreal.MaterialExpressionCustom, -430, 150)
    shader.set_editor_property("description", "Beacon Bay / " + part)
    shader.set_editor_property("code", code)
    shader.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    slots = []
    for pin in names:
        slot = unreal.CustomInput()
        slot.set_editor_property("input_name", pin)
        slots.append(slot)
    shader.set_editor_property("inputs", slots)
    for row, pin in enumerate(names):
        node = source_node(mat, pin, row)
        if not LIB.connect_material_expressions(node, "", shader, pin):
            raise RuntimeError("Could not wire " + path + "." + pin)
    if not LIB.connect_material_property(shader, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Could not output " + path)
    ASSETS.set_metadata_tag(mat, SOURCE, owner)
    LIB.recompile_material(mat)
    if not ASSETS.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + path)
    unreal.log("HARBOR saved " + path)


for key, inputs in INPUTS.items():
    author(key, inputs)
unreal.log("HARBOR MATERIALS READY")
