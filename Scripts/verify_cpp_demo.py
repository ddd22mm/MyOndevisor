"""PIE integration check: native classes, live input, damage, projectiles, checkpoint."""
import unreal as u
import pathlib, json, time, traceback, base64, re

# This existing regression suite exercises the original regular-enemy encounter.
# Override only the process-local CDO; never save config or alter either map.
u.get_default_object(u.load_class(None,'/Script/Soullike.SoullikeDemoSettings')).set_editor_property('bDogBossEncounter',False)

out = pathlib.Path(u.Paths.project_saved_dir()) / 'CppSetup'
out.mkdir(parents=True, exist_ok=True)
checks = []
stage = -1
started = time.monotonic()
p = e = c = pc = None
hand = None
jump_z = 0.
busy = False

def get(obj, name): return obj.get_editor_property(name)
def call(obj, name, *args): return obj.call_method(name, args)
def check(name, passed, detail=''):
    checks.append({'name':name, 'passed':bool(passed), 'detail':str(detail)})
    if not passed: raise AssertionError(name + ': ' + str(detail))
def press(name):
    entries=[]
    for part in name.split('+'):
        key = u.Key(); key.set_editor_property('key_name',part)
        entries.append(u.InputToolsetEntry(key=key,value=u.Vector(1,0,0)))
    request = u.InputToolsetApplyInputRequest(entries=entries,duration_seconds=.03,world=p.get_world())
    library = u.get_default_object(u.load_class(None,'/Script/Engine.SubsystemBlueprintLibrary'))
    subsystem = library.call_method('GetLocalPlayerSubSystemFromPlayerController',(pc,u.InputToolset))
    subsystem.apply_input(request)
def near(distance):
    call(p,'Rest')
    e.set_actor_tick_enabled(False)
    e.character_movement.set_component_tick_enabled(False)
    p.set_actor_location(u.Vector(0,0,100),False,True)
    p.set_actor_rotation(u.Rotator(yaw=0),False)
    e.set_actor_location(u.Vector(distance,0,100),False,True)
    e.set_actor_rotation(u.Rotator(yaw=180),False)
    pc.set_control_rotation(u.Rotator(pitch=-5,yaw=0))
def capture(name):
    result = u.get_default_object(u.SceneCaptureToolset).call_method('CaptureGameViewport',(p.get_world(),1440))
    encoded = re.search(r'Data="?([A-Za-z0-9+/=]+)',result.export_text()).group(1)
    (out/name).write_bytes(base64.b64decode(encoded))
def finish(error=None):
    (out/'PIEVerification.json').write_text(json.dumps({'ok':error is None,'checks':checks,'error':error},ensure_ascii=False,indent=2),encoding='utf-8')
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
def tick(dt):
    global stage,started,p,e,c,pc,hand,jump_z,busy
    if busy: return
    busy = True
    try:
        if time.monotonic()-started > 75: raise TimeoutError('Native demo verification timed out at stage '+str(stage))
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world: return
        if stage == -1:
            if u.GameplayStatics.get_time_seconds(world) < 1.0: return
            enemy = u.GameplayStatics.get_actor_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeTrainingEnemy'))
            if not enemy: return
            check('Native enemy pursues player',enemy.get_actor_location().x < -20,enemy.get_actor_location())
            stage = 0
        elif stage == 0:
            p = u.GameplayStatics.get_player_character(world,0)
            if not p: return
            e = u.GameplayStatics.get_actor_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeTrainingEnemy'))
            if not e: return
            c = get(p,'combat'); pc = u.GameplayStatics.get_player_controller(world,0)
            check('Native player class',p.get_class().get_path_name()=='/Script/Soullike.SoullikeDemoCharacter')
            check('Native game mode',u.GameplayStatics.get_game_mode(world).get_class().get_path_name()=='/Script/Soullike.SoullikeDemoGameMode')
            check('Native HUD',pc.get_hud().get_class().get_path_name()=='/Script/Soullike.SoullikeDemoHUD')
            check('Player mesh',p.mesh.get_skeletal_mesh_asset() is not None)
            check('Enemy mesh',e.mesh.get_skeletal_mesh_asset() is not None)
            check('Sword visual',get(get(p,'sword'),'child_actor') is not None)
            check('Bow visual',get(get(p,'bow'),'child_actor') is not None)
            check('Checkpoint exists',len(u.GameplayStatics.get_all_actors_with_tag(world,'CPPCheckpoint'))==1)
            call(p,'Rest')
            e.set_actor_tick_enabled(False)
            e.character_movement.set_component_tick_enabled(False)
            p.set_actor_location(u.Vector(-700,-100,100),False,True)
            u.GameplayStatics.apply_damage(p,50,None,e,None)
            call(c,'Advance',.4)
            press('E'); stage=11; started=time.monotonic()
        elif stage == 11 and time.monotonic()-started > .15:
            check('Checkpoint rest is blocked during nearby combat',get(c,'health')==50,get(c,'health'))
            near(550)
            stage=12; started=time.monotonic()
        elif stage == 12 and time.monotonic()-started > .25:
            jump_z = p.get_actor_location().z
            press('F'); stage=13; started=time.monotonic()
        elif stage == 13 and time.monotonic()-started > .12:
            check('F jumps above the ground',p.get_actor_location().z > jump_z+15,p.get_actor_location())
            check('F does not spend dodge stamina',get(c,'stamina')==100,get(c,'stamina'))
            stage=14
        elif stage == 14 and time.monotonic()-started > .45 and p.character_movement.is_moving_on_ground():
            press('SpaceBar'); stage=15; started=time.monotonic()
        elif stage == 15 and time.monotonic()-started > .12:
            check('Space spends dodge stamina',get(c,'stamina')==80,get(c,'stamina'))
            check('Space backsteps without movement input',abs(p.get_actor_location().z-jump_z)<5 and p.get_actor_location().x< -5,p.get_actor_location())
            press('F'); stage=16; started=time.monotonic()
        elif stage == 16 and time.monotonic()-started > .12:
            check('F cannot cancel dodge recovery into a jump',abs(p.get_actor_location().z-jump_z)<5,p.get_actor_location())
            near(175)
            capture('NativeDemo.png')
            hand = p.mesh.get_socket_location('hand_r')
            press('LeftMouseButton'); stage=1; started=time.monotonic()
        elif stage == 1 and get(c,'elapsed') > .18:
            check('Native attack moves sword hand',(p.mesh.get_socket_location('hand_r')-hand).length()>3)
            capture('NativeSword.png')
            stage=2
        elif stage == 2 and get(e,'health') < 100:
            check('Live LMB applies native melee damage',get(e,'health')==75,get(e,'health'))
            reaction = e.mesh.get_anim_instance().get_animation_asset()
            check('Native hit reaction is a full-body clip',reaction.get_name()=='AS_CPPHitReact' and get(reaction,'additive_anim_type')==u.AdditiveAnimationType.AAT_NONE,reaction)
            c.set_component_tick_enabled(False)
            call(c,'Advance',.7)
            check('One swing cannot duplicate damage',get(e,'health')==75)
            press('LeftShift+LeftMouseButton'); stage=3; started=time.monotonic()
        elif stage == 3 and time.monotonic()-started > .15:
            call(c,'Advance',1.2)
            check('Shift plus LMB applies heavy damage',get(e,'health')==30,get(e,'health'))
            near(550)
            press('Left'); stage=4; started=time.monotonic()
        elif stage == 4 and time.monotonic()-started > .15:
            call(c,'Advance',.5)
            check('Left arrow equips bow',get(c,'bBowEquipped'))
            check('Switch preserves resources',get(c,'arrows')==12 and get(c,'stamina')==100)
            # Aim camera ray at the enemy capsule; projectile still runs through native world tracing.
            camera = get(p,'camera')
            pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(camera.get_world_location(),e.get_actor_location()))
            stage=5; started=time.monotonic()
        elif stage == 5 and time.monotonic()-started > .2:
            press('LeftMouseButton'); stage=6; started=time.monotonic()
        elif stage == 6 and time.monotonic()-started > .15:
            call(c,'Advance',.69)
            check('Bow charge does not consume ammo early',get(c,'arrows')==12)
            call(c,'Advance',.02)
            check('Native bow release consumes one arrow',get(c,'arrows')==11)
            check('Native projectile spawned',len(u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeArrow')))==1)
            stage=7; started=time.monotonic()
        elif stage == 7 and get(e,'health') < 100:
            check('Native projectile hits for twenty',get(e,'health')==80,get(e,'health'))
            u.GameplayStatics.apply_damage(e,1000,pc,p,None)
            check('Native enemy death',get(e,'health')==0)
            check('Enemy corpse remains visible',not get(e,'hidden'))
            check('Corpse collision disabled',e.capsule_component.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION)
            u.GameplayStatics.apply_damage(p,1000,None,e,None)
            check('Native player death',get(c,'health')==0)
            press('E'); stage=8; started=time.monotonic()
        elif stage == 8 and time.monotonic()-started > .15:
            check('Live E respawns at checkpoint',abs(p.get_actor_location().x+650)<5,p.get_actor_location())
            check('Checkpoint restores native resources',get(c,'health')==100 and get(c,'heals')==3 and get(c,'arrows')==12)
            check('Checkpoint restores enemy',get(e,'health')==100)
            near(150)
            e.set_actor_tick_enabled(True)
            e.character_movement.set_component_tick_enabled(True)
            stage=9; started=time.monotonic()
        elif stage == 9 and get(c,'health') < 100:
            check('Native enemy first strike deals twenty',get(c,'health')==80,get(c,'health'))
            capture('NativeEnemyAttack.png')
            stage=10
        elif stage == 10 and get(c,'health') <= 60:
            check('Native enemy combo second strike deals twenty',get(c,'health')==60,get(c,'health'))
            finish()
    except Exception:
        finish(traceback.format_exc())
    finally:
        busy = False

u.EditorPythonScripting.set_keep_python_script_alive(True)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/CppDemo/L_CPPDemo')
handle = u.register_slate_post_tick_callback(tick)
u.get_default_object(u.EditorAppToolset).call_method('StartPIE',(None,))
