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


def defaults(path):
    return unreal.get_default_object(unreal.EditorAssetLibrary.load_blueprint_class(path))


def main():
    # Placeholders for your own looks. Set them as Hero Look and Boss Look in BP_BoaPawn when they are ready.
    blueprint("BP_HeroLook", unreal.Actor)
    blueprint("BP_OssricLook", unreal.Actor)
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
