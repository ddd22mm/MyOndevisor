"""Authoring only: create a map whose gameplay classes are entirely native C++."""
import unreal
import json
import math
from pathlib import Path

level = '/Game/CppDemo/L_CPPDemo'
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
# A full-body placeholder flinch avoids playing an additive-only sample directly
# on a single-node instance (which would break when cooked).
flinch_path = '/Game/CppDemo/AS_CPPHitReact'
if not unreal.EditorAssetLibrary.does_asset_exist(flinch_path):
    base = unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
    flinch = unreal.EditorAssetLibrary.duplicate_asset(base.get_path_name(),flinch_path)
    control = flinch.controller
    control.open_bracket('Native demo full-body flinch',False)
    control.set_frame_rate(unreal.FrameRate(numerator=30,denominator=1),False)
    control.set_number_of_frames(unreal.FrameNumber(value=12),False)
    for bone, amount in [('spine_01',8),('spine_03',10),('neck_01',-5)]:
        pose = unreal.AnimationLibrary.get_bone_pose_for_time(base,bone,0.,False)
        positions, rotations, scales = [], [], []
        for frame in range(13):
            pulse = math.sin(math.pi*frame/12)
            delta = unreal.Rotator(pitch=amount*pulse,yaw=0,roll=0).quaternion()
            positions.append(pose.translation)
            rotations.append(pose.rotation*delta)
            scales.append(pose.scale3d)
        control.set_bone_track_keys(bone,positions,rotations,scales,False)
    control.close_bracket(False)
    unreal.EditorAssetLibrary.save_loaded_asset(flinch)
if unreal.EditorAssetLibrary.does_asset_exist(level):
    levels.load_level(level)
else:
    levels.new_level(level)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property('default_game_mode', unreal.load_class(None, '/Script/Soullike.SoullikeDemoGameMode'))

    def spawn(cls, name, xyz, yaw=0):
        actor = actors.spawn_actor_from_class(cls, unreal.Vector(*xyz), unreal.Rotator(pitch=0,yaw=yaw,roll=0))
        actor.set_actor_label(name)
        return actor

    def block(name, xyz, scale):
        actor = spawn(unreal.StaticMeshActor, name, xyz)
        actor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
        actor.set_actor_scale3d(unreal.Vector(*scale))
        return actor

    block('Arena floor', (0,0,-25), (32,24,.5))
    block('North wall', (0,1200,100), (32,.3,2.5))
    block('South wall', (0,-1200,100), (32,.3,2.5))
    block('East wall', (1600,0,100), (.3,24,2.5))
    block('West wall', (-1600,0,100), (.3,24,2.5))
    spawn(unreal.PlayerStart,'Player start / checkpoint',(-650,0,100))
    spawn(unreal.load_class(None,'/Script/Soullike.SoullikeTrainingEnemy'),'IMAE - native regular enemy',(0,0,100),180)
    altar = spawn(unreal.load_class(None,'/Game/Prototype/Visuals/BP_Jangseung_Altar.BP_Jangseung_Altar_C'),'JANGSEUNG - checkpoint',(-850,-160,0))
    altar.set_editor_property('tags',[unreal.Name('CPPCheckpoint')])
    sun = spawn(unreal.DirectionalLight,'Sun',(0,0,700))
    sun.set_actor_rotation(unreal.Rotator(pitch=-50,yaw=-25,roll=0),False)
    sky = spawn(unreal.SkyLight,'Sky light',(0,0,800))
    sky.light_component.set_editor_property('intensity',1.2)
    for name, text, xyz in [('Checkpoint label','JANGSEUNG - E: REST',(-850,-160,270)),('Enemy label','IMAE - REGULAR ENEMY',(0,0,230))]:
        label = spawn(unreal.TextRenderActor,name,xyz,180)
        label.text_render.set_text(text)
        label.text_render.set_world_size(28)

# Repair orientation on an existing authored map without recreating its geometry.
for actor in actors.get_all_level_actors():
    if isinstance(actor,unreal.TextRenderActor):
        actor.set_actor_rotation(unreal.Rotator(pitch=0,yaw=180,roll=0),False)
    elif actor.get_actor_label() == 'Sun':
        actor.set_actor_rotation(unreal.Rotator(pitch=-50,yaw=-25,roll=0),False)
levels.save_current_level()

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
result = {'map':level, 'game_mode':world.get_world_settings().get_editor_property('default_game_mode').get_path_name(),
          'actors':[a.get_class().get_path_name() for a in actors.get_all_level_actors()]}
out = Path(unreal.Paths.project_saved_dir()) / 'CppSetup' / 'MapVerification.json'
out.parent.mkdir(parents=True,exist_ok=True)
out.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
unreal.log('CPP_DEMO_MAP_READY '+str(out))
