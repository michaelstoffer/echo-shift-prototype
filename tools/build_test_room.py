# Copyright (c) 2026 Michael Stoffer. All rights reserved.
"""Builds /Game/Maps/TestRoom from engine primitives.

Runs inside the Unreal Editor. See tests/README.md for the command.
It stops if the map already exists, so edits made in the editor are not overwritten.
Units are cm and kg. X is forward from the player start, Y is right, and Z=0 is the floor.
"""

import unreal

MAP_PATH = "/Game/Maps/TestRoom"
MATERIAL_FOLDER = "/Game/Materials"
PARENT_MATERIAL = "/Engine/BasicShapes/BasicShapeMaterial"
CUBE = "/Engine/BasicShapes/Cube"
CYLINDER = "/Engine/BasicShapes/Cylinder"

COLORS = {
    "Floor": (0.12, 0.13, 0.15),
    "Wall": (0.45, 0.47, 0.50),
    "Fixture": (0.25, 0.16, 0.09),
    "Light": (0.15, 0.55, 0.75),
    "Medium": (0.85, 0.55, 0.10),
    "Heavy": (0.55, 0.15, 0.45),
    "TooHeavy": (0.03, 0.03, 0.03),
    "Marker": (0.80, 0.03, 0.03),
}

# Name, min corner, max corner, material.
STATIC_BOXES = [
    ("Floor", (-420, -620, -20), (2420, 620, 0), "Floor"),
    ("Wall_Back", (-420, -620, 0), (-400, 620, 400), "Wall"),
    ("Wall_Front", (2400, -620, 0), (2420, 620, 400), "Wall"),
    ("Wall_Left", (-400, -620, 0), (2400, -600, 400), "Wall"),
    ("Wall_Right", (-400, 600, 0), (2400, 620, 400), "Wall"),
    # Dividing wall with a doorway 160 wide and 240 high.
    ("Divider_Left", (1600, -600, 0), (1620, 220, 400), "Wall"),
    ("Divider_Right", (1600, 380, 0), (1620, 600, 400), "Wall"),
    ("Divider_Top", (1600, 220, 240), (1620, 380, 400), "Wall"),
    # Shelf against the right wall.
    ("Shelf_Left", (800, 550, 0), (805, 600, 170), "Fixture"),
    ("Shelf_Right", (1095, 550, 0), (1100, 600, 170), "Fixture"),
    ("Shelf_Lower", (805, 550, 75), (1095, 600, 80), "Fixture"),
    ("Shelf_Upper", (805, 550, 145), (1095, 600, 150), "Fixture"),
    # Raised platform at the top of the stairs.
    ("Platform", (2010, -600, 0), (2400, 600, 150), "Fixture"),
]
STAIR_COUNT = 6
for step in range(STAIR_COUNT):
    STATIC_BOXES.append(
        (
            f"Stair_{step + 1}",
            (1800 + step * 35, 200, 0),
            (1800 + (step + 1) * 35, 400, (step + 1) * 25),
            "Fixture",
        )
    )

# Name, mesh, position of the bottom center, size, mass, material.
PROPS = [
    ("Crate_Light", CUBE, (450, 100, 0), (30, 30, 30), 2, "Light"),
    ("Crate_Medium", CUBE, (450, 220, 0), (45, 45, 45), 20, "Medium"),
    ("Crate_Heavy", CUBE, (450, 350, 0), (60, 60, 60), 45, "Heavy"),
    ("Crate_TooHeavy", CUBE, (450, 490, 0), (80, 80, 80), 90, "TooHeavy"),
    ("Shelf_Box_1", CUBE, (850, 575, 80), (20, 20, 20), 1, "Light"),
    ("Shelf_Can_1", CYLINDER, (950, 575, 80), (18, 18, 35), 2, "Light"),
    ("Shelf_Box_2", CUBE, (1045, 575, 80), (30, 30, 30), 8, "Medium"),
    ("Shelf_Can_2", CYLINDER, (880, 575, 150), (18, 18, 35), 2, "Light"),
    ("Shelf_Box_3", CUBE, (1000, 575, 150), (25, 25, 25), 3, "Light"),
    ("Stack_1", CUBE, (1300, -400, 0), (45, 45, 45), 15, "Medium"),
    ("Stack_2", CUBE, (1300, -400, 45), (35, 35, 35), 6, "Medium"),
    ("Stack_3", CUBE, (1300, -400, 80), (25, 25, 25), 2, "Light"),
    ("Platform_Crate", CUBE, (2150, -200, 150), (60, 60, 60), 45, "Heavy"),
    ("Platform_Can", CYLINDER, (2150, 50, 150), (25, 25, 50), 4, "Light"),
]

PLAYER_START = (200, 0, 100)

# Name, center, radius. The large marker is 8 m from the small one.
MARKERS = [("Throw_Spot", (200, 0), 25), ("Throw_Target", (892.8, -400), 100)]


def make_materials():
    parent = unreal.load_asset(PARENT_MATERIAL)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    materials = {}
    for name, color in COLORS.items():
        asset_name = f"MI_{name}"
        path = f"{MATERIAL_FOLDER}/{asset_name}"
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            material = unreal.load_asset(path)
        else:
            material = tools.create_asset(
                asset_name,
                MATERIAL_FOLDER,
                unreal.MaterialInstanceConstant,
                unreal.MaterialInstanceConstantFactoryNew(),
            )
        unreal.MaterialEditingLibrary.set_material_instance_parent(material, parent)
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
            material, "Color", unreal.LinearColor(*color, 1.0)
        )
        if not unreal.EditorAssetLibrary.save_loaded_asset(material, False):
            raise RuntimeError(f"Could not save {path}")
        materials[name] = material
    return materials


def spawn(actor_class, name, location, folder, rotation=None):
    actor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        actor_class, unreal.Vector(*location), rotation or unreal.Rotator()
    )
    if not actor:
        raise RuntimeError(f"Could not place {name}")
    actor.set_actor_label(name)
    actor.set_folder_path(folder)
    return actor


def spawn_mesh(name, mesh, center, size, material, folder):
    actor = spawn(unreal.StaticMeshActor, name, center, folder)
    component = actor.static_mesh_component
    component.set_static_mesh(unreal.load_asset(mesh))
    component.set_material(0, material)
    # Engine shapes are 100 cm across.
    actor.set_actor_scale3d(unreal.Vector(*(length / 100.0 for length in size)))
    return component


def add_lighting():
    sun = spawn(
        unreal.DirectionalLight, "Sun", (0, 0, 600), "Lighting", unreal.Rotator(roll=0.0, pitch=-55.0, yaw=35.0)
    )
    sun.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    spawn(unreal.SkyAtmosphere, "Sky", (0, 0, 0), "Lighting")
    sky_light = spawn(unreal.SkyLight, "SkyLight", (0, 0, 600), "Lighting")
    sky_light.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_light.root_component.set_editor_property("real_time_capture", True)


def build():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        raise RuntimeError(f"{MAP_PATH} already exists. Delete it first if you want to rebuild it.")

    materials = make_materials()
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not levels.new_level(MAP_PATH):
        raise RuntimeError(f"Could not create {MAP_PATH}")

    for name, low, high, material in STATIC_BOXES:
        center = [(a + b) / 2 for a, b in zip(low, high)]
        size = [b - a for a, b in zip(low, high)]
        spawn_mesh(name, CUBE, center, size, materials[material], "Room")

    for name, (x, y), radius in MARKERS:
        marker = spawn_mesh(name, CYLINDER, (x, y, 0), (radius * 2, radius * 2, 2), materials["Marker"], "Markers")
        marker.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)

    for name, mesh, (x, y, bottom), size, mass, material in PROPS:
        prop = spawn_mesh(name, mesh, (x, y, bottom + size[2] / 2), size, materials[material], "Props")
        prop.set_mobility(unreal.ComponentMobility.MOVABLE)
        prop.set_collision_profile_name("PhysicsActor")
        prop.set_simulate_physics(True)
        prop.set_mass_override_in_kg("None", mass, True)

    spawn(unreal.PlayerStart, "PlayerStart", PLAYER_START, "Room")
    add_lighting()

    if not levels.save_current_level():
        raise RuntimeError(f"Could not save {MAP_PATH}")
    unreal.log(f"TEST ROOM BUILT: {MAP_PATH}")


if __name__ == "__main__":
    build()
