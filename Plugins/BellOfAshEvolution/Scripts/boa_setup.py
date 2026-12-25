"""Makes the Blueprints and the level for the slice in /Game/BellOfAsh.

Anything that already exists is left exactly as it is, so your edits are safe.
Run it from Tools > Execute Python Script, or let Build-Mac.command run it.
"""
import unreal

FOLDER = "/Game/BellOfAsh"
LEVEL = FOLDER + "/L_BellOfAsh"


def say(text):
    unreal.log("BELL OF ASH SETUP: " + text)


def blueprint(name, parent):
    path = FOLDER + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        say("kept " + path)
        return None
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    made = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Blueprint, factory)
    if not made:
        raise RuntimeError("could not make " + path)
    say("made " + path)
    return path


def ash_material():
    """One matte material for everything. The mesh says where ash, shade and cracks are; the game sets the colors."""
    path = FOLDER + "/M_Ash"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        say("kept " + path)
        return
    lib = unreal.MaterialEditingLibrary
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Ash", FOLDER, unreal.Material, unreal.MaterialFactoryNew())

    def node(kind, x, y, **values):
        made = lib.create_material_expression(mat, kind, x, y)
        for key, value in values.items():
            made.set_editor_property(key, value)
        return made

    def link(a, out, b, to):
        if not lib.connect_material_expressions(a, out, b, to):
            raise RuntimeError("could not connect the ash material at " + to)

    mesh = node(unreal.MaterialExpressionVertexColor, -1200, 0)
    color = node(unreal.MaterialExpressionVectorParameter, -1200, -500, parameter_name="Color", default_value=unreal.LinearColor(0.2, 0.18, 0.18, 1))
    ash = node(unreal.MaterialExpressionVectorParameter, -1200, -250, parameter_name="AshColor", default_value=unreal.LinearColor(0.39, 0.34, 0.31, 1))
    fire = node(unreal.MaterialExpressionVectorParameter, -1200, 300, parameter_name="FireColor", default_value=unreal.LinearColor(1, 0.1, 0.01, 1))
    heat = node(unreal.MaterialExpressionScalarParameter, -1200, 550, parameter_name="Heat", default_value=0.5)
    rough = node(unreal.MaterialExpressionConstant, -400, 150, r=0.94)
    mix = node(unreal.MaterialExpressionLinearInterpolate, -800, -350)
    shade = node(unreal.MaterialExpressionMultiply, -500, -250)
    line = node(unreal.MaterialExpressionMultiply, -900, 200)
    hot = node(unreal.MaterialExpressionMultiply, -700, 300)
    glow = node(unreal.MaterialExpressionMultiply, -500, 350)
    link(color, "", mix, "A")
    link(ash, "", mix, "B")
    link(mesh, "R", mix, "Alpha")
    link(mix, "", shade, "A")
    link(mesh, "G", shade, "B")
    link(mesh, "B", line, "A")
    link(mesh, "B", line, "B")
    link(line, "", hot, "A")
    link(fire, "", hot, "B")
    link(hot, "", glow, "A")
    link(heat, "", glow, "B")
    lib.connect_material_property(shade, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path)
    say("made " + path)


def defaults(path):
    return unreal.get_default_object(unreal.EditorAssetLibrary.load_blueprint_class(path))


def main():
    ash_material()
    # Placeholders for your own looks. Set them as Hero Look, Boss Look and Boss Looks in BP_BoaPawn when they are ready.
    blueprint("BP_HeroLook", unreal.Actor)
    blueprint("BP_OssricLook", unreal.Actor)
    blueprint("BP_VesnaLook", unreal.Actor)
    blueprint("BP_CorvaneLook", unreal.Actor)
    blueprint("BP_OracleLook", unreal.Actor)
    pawn = blueprint("BP_BoaPawn", unreal.BoaPawn)
    if pawn:
        unreal.EditorAssetLibrary.save_asset(pawn)
    mode = blueprint("BP_BoaGameMode", unreal.BoaGameMode)
    if mode:
        defaults(mode).set_editor_property("default_pawn_class", unreal.EditorAssetLibrary.load_blueprint_class(FOLDER + "/BP_BoaPawn"))
        unreal.EditorAssetLibrary.save_asset(mode)
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
        say("kept " + LEVEL)
    else:
        levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        if not levels.new_level(LEVEL):
            raise RuntimeError("could not make " + LEVEL)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        world.get_world_settings().set_editor_property("default_game_mode", unreal.EditorAssetLibrary.load_blueprint_class(FOLDER + "/BP_BoaGameMode"))
        levels.save_current_level()
        say("made " + LEVEL)
    unreal.EditorAssetLibrary.save_directory(FOLDER)
    say("DONE")


main()
