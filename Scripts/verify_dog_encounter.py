"""Rendered PIE integration checks for the native dog encounter. Saves no assets/config."""
import unreal as u
import pathlib, json, time, traceback, base64, re

out = pathlib.Path(u.Paths.project_saved_dir()) / 'CppSetup' / 'DogVerification'
out.mkdir(parents=True, exist_ok=True)
checks = []
stage = 0
started = time.monotonic()
p = boss = c = pc = None
jump_z = 0.
busy = False
roll_x = 0.

def get(obj, name): return obj.get_editor_property(name)
def call(obj, name, *args): return obj.call_method(name, args)
def check(name, passed, detail=''):
    checks.append({'name':name,'passed':bool(passed),'detail':str(detail)})
    if not passed: raise AssertionError(name+': '+str(detail))
def press(name,duration=.03):
    entries=[]
    for part in name.split('+'):
        key=u.Key(); key.set_editor_property('key_name',part)
        entries.append(u.InputToolsetEntry(key=key,value=u.Vector(1,0,0)))
    request = u.InputToolsetApplyInputRequest(entries=entries,duration_seconds=duration,world=p.get_world())
    library = u.get_default_object(u.load_class(None,'/Script/Engine.SubsystemBlueprintLibrary'))
    library.call_method('GetLocalPlayerSubSystemFromPlayerController',(pc,u.InputToolset)).apply_input(request)
def near(distance):
    call(p,'Rest')
    boss.set_actor_tick_enabled(False)
    boss.character_movement.set_component_tick_enabled(False)
    p.set_actor_location(u.Vector(0,0,100),False,True)
    p.set_actor_rotation(u.Rotator(yaw=0),False)
    boss.set_actor_location(u.Vector(distance,0,100),False,True)
    boss.set_actor_rotation(u.Rotator(yaw=180),False)
    pc.set_control_rotation(u.Rotator(pitch=-10,yaw=0))
def capture(name):
    result = u.get_default_object(u.SceneCaptureToolset).call_method('CaptureGameViewport',(p.get_world(),1440))
    encoded = re.search(r'Data="?([A-Za-z0-9+/=]+)',result.export_text()).group(1)
    (out/name).write_bytes(base64.b64decode(encoded))
def finish(error=None):
    (out/'result.json').write_text(json.dumps({'ok':error is None,'checks':checks,'error':error},ensure_ascii=False,indent=2),encoding='utf-8')
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
def tick(dt):
    global p,boss,c,pc,stage,started,jump_z,busy,roll_x
    if busy: return
    busy = True
    try:
        if time.monotonic()-started>70: raise TimeoutError('Dog integration timeout at stage '+str(stage))
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world: return
        if stage==0:
            p = u.GameplayStatics.get_player_character(world,0)
            bosses = u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeDogBoss'))
            if not p or not bosses: return
            boss=bosses[0]; c=get(p,'combat'); pc=u.GameplayStatics.get_player_controller(world,0)
            hud=pc.get_hud()
            if not hud: return
            boss.set_actor_tick_enabled(False)
            boss.character_movement.set_component_tick_enabled(False)
            check('Exactly one native dog boss spawned',len(bosses)==1)
            check('Player sample mesh present',p.mesh.get_skeletal_mesh_asset() is not None)
            check('Boss sample mesh present',boss.mesh.get_skeletal_mesh_asset() is not None)
            check('Boss arena replaces regular enemies',not u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeTrainingEnemy')))
            dressing=u.GameplayStatics.get_actor_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeArenaDressing'))
            check('Eight TreeGen trees instantiated',dressing is not None and get(dressing,'Trees').get_instance_count()==8)
            check('Generated source mesh replaces basic shapes','/Game/Vegetation/TreeGen/01_red_pine/' in get(get(dressing,'Trees'),'static_mesh').get_path_name())
            for filename in ['player_frame.png','boss_frame.png','enemy_frame.png']:
                source=pathlib.Path(u.Paths.project_content_dir())/'CppDemo'/'UI'/filename
                check('HUD source PNG present: '+filename,source.is_file() and source.stat().st_size>0)
            check('Player presentation component present',get(p,'Presentation') is not None)
            check('Boss presentation component present',get(boss,'Presentation') is not None)
            stage=1; started=time.monotonic()
        elif stage==1 and time.monotonic()-started>.5:
            capture('01_Arena_HUD_Pines.png')
            near(175)
            press('MiddleMouseButton'); stage=2; started=time.monotonic()
        elif stage==2 and time.monotonic()-started>.15:
            check('Middle mouse acquires boss lock',not get(p.character_movement,'bOrientRotationToMovement'))
            press('Q'); stage=3; started=time.monotonic()
        elif stage==3 and time.monotonic()-started>.15:
            check('Q releases boss lock',get(p.character_movement,'bOrientRotationToMovement'))
            check('Q is not a heavy attack',get(boss,'Health')==1200)
            press('LeftMouseButton'); stage=4; started=time.monotonic()
        elif stage==4 and get(boss,'Health')<1200:
            check('Live sword light damages boss once',get(boss,'Health')==1175,get(boss,'Health'))
            capture('02_Sword_Boss.png')
            c.set_component_tick_enabled(False)
            call(c,'Advance',.7)
            check('Sword does not duplicate damage in recovery',get(boss,'Health')==1175)
            press('LeftShift+LeftMouseButton'); stage=5; started=time.monotonic()
        elif stage==5 and time.monotonic()-started>.15:
            call(c,'Advance',1.2)
            check('Shift plus LMB heavy damages boss',get(boss,'Health')==1130,get(boss,'Health'))
            near(550)
            press('Left'); stage=6; started=time.monotonic()
        elif stage==6 and time.monotonic()-started>.15:
            call(c,'Advance',.5)
            check('Left arrow equips bow without refill',get(c,'bBowEquipped') and get(c,'Arrows')==12)
            camera=get(p,'Camera')
            pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(camera.get_world_location(),boss.get_actor_location()))
            stage=7; started=time.monotonic()
        elif stage==7 and time.monotonic()-started>.2:
            press('LeftMouseButton'); stage=8; started=time.monotonic()
        elif stage==8 and time.monotonic()-started>.15:
            call(c,'Advance',.69)
            check('Bow retains ammo before commit',get(c,'Arrows')==12)
            capture('03_Bow_Draw.png')
            call(c,'Advance',.02)
            check('Bow commit consumes one arrow',get(c,'Arrows')==11)
            stage=9; started=time.monotonic()
        elif stage==9 and get(boss,'Health')<1200:
            check('Native projectile hits boss for twenty',get(boss,'Health')==1180,get(boss,'Health'))
            near(550)
            c.set_component_tick_enabled(True)
            stage=10; started=time.monotonic()
        elif stage==10 and time.monotonic()-started>.25:
            jump_z=p.get_actor_location().z
            press('F'); stage=11; started=time.monotonic()
        elif stage==11 and time.monotonic()-started>.12:
            check('F jumps in boss arena',p.get_actor_location().z>jump_z+15)
            check('Jump does not spend dodge stamina',get(c,'Stamina')==100)
            stage=12
        elif stage==12 and time.monotonic()-started>.45 and p.character_movement.is_moving_on_ground():
            press('LeftShift'); stage=18; started=time.monotonic()
        elif stage==18 and time.monotonic()-started>.15:
            check('Shift alone never rolls',get(c,'Stamina')==100 and abs(p.get_actor_location().z-jump_z)<5)
            press('SpaceBar'); stage=13; started=time.monotonic()
        elif stage==13 and time.monotonic()-started>.12:
            check('Space backsteps on ground for twenty stamina',get(c,'Stamina')==80 and abs(p.get_actor_location().z-jump_z)<5 and p.get_actor_location().x< -5)
            near(150)
            c.set_component_tick_enabled(False)
            call(boss,'StartEncounter',p)
            call(boss,'StartPattern',get(boss,'Pattern'))
            call(boss,'AdvanceEncounter',.6)
            check('Boss warning cannot damage player',get(c,'Health')==100)
            stage=15; started=time.monotonic()
        elif stage==15 and time.monotonic()-started>.15:
            capture('04_Boss_Warning.png')
            call(boss,'AdvanceEncounter',.8)
            check('Boss paw combo deals fifteen twice',get(c,'Health')==70,get(c,'Health'))
            u.GameplayStatics.apply_damage(p,1000,None,boss,None)
            check('Player can die in boss encounter',get(c,'Health')==0)
            stage=16; started=time.monotonic()
        elif stage==16 and time.monotonic()-started>.15:
            capture('05_Death_Retry.png')
            press('E'); stage=14; started=time.monotonic()
        elif stage==14 and time.monotonic()-started>.15:
            check('E respawns at checkpoint',abs(p.get_actor_location().x+650)<5,p.get_actor_location())
            check('E restores player resources',get(c,'Health')==100 and get(c,'Heals')==3 and get(c,'Arrows')==12)
            check('E resets boss health and waiting state',get(boss,'Health')==1200 and 'WAITING' in str(get(boss,'State')).upper(),get(boss,'State'))
            check('E restores free movement orientation',get(p.character_movement,'bOrientRotationToMovement'))
            c.set_component_tick_enabled(True)
            press('Left'); stage=20; started=time.monotonic()
        elif stage==20 and time.monotonic()-started>.55:
            check('Left arrow selects the secondary bow',get(c,'bBowEquipped'))
            press('Left'); stage=21; started=time.monotonic()
        elif stage==21 and time.monotonic()-started>.55:
            check('Repeated secondary selection does not toggle to sword',get(c,'bBowEquipped'))
            press('Right'); stage=22; started=time.monotonic()
        elif stage==22 and time.monotonic()-started>.55:
            check('Right arrow selects the primary sword',not get(c,'bBowEquipped'))
            press('Tab'); stage=23; started=time.monotonic()
        elif stage==23 and time.monotonic()-started>.55:
            check('Tab has no legacy weapon shortcut',not get(c,'bBowEquipped'))
            press('LeftAlt+W',.3); stage=24; started=time.monotonic()
        elif stage==24 and time.monotonic()-started>.15:
            check('Alt uses walking speed',get(p.character_movement,'max_walk_speed')==160)
            stage=25
        elif stage==25 and time.monotonic()-started>.5:
            press('W+SpaceBar',.75); stage=26; started=time.monotonic()
        elif stage==26 and time.monotonic()-started>.6:
            check('Holding Space with movement sprints',get(p.character_movement,'max_walk_speed')==650)
            check('Out-of-combat sprint spends no stamina',get(c,'Stamina')==100,get(c,'Stamina'))
            stage=27
        elif stage==27 and time.monotonic()-started>1.0:
            check('Releasing sprint does not trigger a dodge',get(c,'Stamina')==100 and 'IDLE' in str(get(c,'Action')).upper(),get(c,'Action'))
            press('W',.45); stage=28; started=time.monotonic()
        elif stage==28 and time.monotonic()-started>.07:
            roll_x=p.get_actor_location().x
            press('SpaceBar'); stage=29; started=time.monotonic()
        elif stage==29 and time.monotonic()-started>.17:
            check('Space rolls in the held movement direction',get(c,'Stamina')==80 and p.get_actor_location().x>roll_x+2,p.get_actor_location())
            stage=30
        elif stage==30 and time.monotonic()-started>.8:
            call(p,'Rest')
            call(boss,'StartEncounter',p)
            press('W+SpaceBar',.75); stage=31; started=time.monotonic()
        elif stage==31 and time.monotonic()-started>.6:
            check('Combat sprint uses the configured stamina cost',0<get(c,'Stamina')<100,get(c,'Stamina'))
            stage=32
        elif stage==32 and time.monotonic()-started>1.0:
            check('Sprint release preserves idle instead of adding a roll','IDLE' in str(get(c,'Action')).upper(),get(c,'Action'))
            u.GameplayStatics.apply_damage(boss,100000,pc,p,None)
            check('Boss defeat disables collision',get(boss,'Health')==0 and boss.capsule_component.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION)
            capture('06_Boss_Defeated.png')
            finish()
    except Exception: finish(traceback.format_exc())
    finally: busy = False

u.EditorPythonScripting.set_keep_python_script_alive(True)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/CppDemo/L_CPPDemo')
handle=u.register_slate_post_tick_callback(tick)
u.get_default_object(u.EditorAppToolset).call_method('StartPIE',(None,))
