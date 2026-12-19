"""Standalone PIE smoke test. Run in a separate UE editor using -ExecutePythonScript."""
import time
import unreal as ue

editor = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
assert editor.load_level('/Game/RoadGrid/L_RoadGrid')
started = time.monotonic()
phase = 'start'


def check_world(world):
    def actors(name):
        cls = ue.load_class(None, '/Script/Coop_Driving.' + name)
        return ue.GameplayStatics.get_all_actors_of_class(world, cls)

    grids = actors('RoadGridGenerator')
    if not grids or not grids[0].get_editor_property('bReady'):
        return False
    tiles = actors('RoadTile')
    assert len(tiles) == 10 and len({t.get_outer() for t in tiles}) == 1, 'expected ten tiles in one level'
    hazards = actors('Gimmick')
    markers = [p for tile in tiles for p in tile.get_components_by_class(ue.RoadGimmickPoint)]
    assert len(hazards) == 8, len(hazards)
    assert len({a.get_owner() for a in hazards}) == 8, 'duplicate tile'
    for a in hazards:
        assert any(p.get_owner() == a.get_owner() and p.get_editor_property('GimmickClass') == a.get_class()
                   for p in markers), a.get_name()
    assert len(actors('DrivingDestinationZone')) == 1, 'finish'
    props = actors('RoadGridProp')
    assert len(props) > 100 and all(p.get_component_by_class(ue.StaticMeshComponent).static_mesh for p in props)
    trucks = actors('CoopVehicle')
    assert len(trucks) == 1, 'truck'
    if trucks[0].get_game_time_since_creation() < 3:
        return False
    pos = trucks[0].get_actor_location()
    assert -50 < pos.z < 200, pos
    ue.log('[RoadGrid] Verified 10 BP tiles, variable markers, 8 independent hazards, props and truck ' + str(pos))
    return True


def tick(delta):
    global phase, started
    elapsed = time.monotonic() - started
    if phase == 'stop':
        if elapsed > 2:
            ue.unregister_slate_post_tick_callback(callback)
            ue.SystemLibrary.quit_editor()
        return
    try:
        if elapsed > 45:
            raise RuntimeError('Timeout waiting for generated map')
        if phase == 'start':
            editor.editor_request_begin_play()
            phase = 'play'
            return
        worlds = ue.EditorLevelLibrary.get_pie_worlds(False)
        if not worlds or not check_world(worlds[0]):
            return
    except Exception:
        import traceback
        ue.log_error('[RoadGrid] ' + traceback.format_exc())
    editor.editor_request_end_play()
    phase = 'stop'
    started = time.monotonic()


callback = ue.register_slate_post_tick_callback(tick)
ue.EditorPythonScripting.set_keep_python_script_alive(True)
