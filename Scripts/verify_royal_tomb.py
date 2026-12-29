"""Live traversal, checkpoints, gates, campaign loadout and rendered map review."""
import unreal as u
import pathlib, json, time, traceback, re, base64

out=pathlib.Path(u.Paths.project_saved_dir())/'RoyalTomb'
out.mkdir(parents=True,exist_ok=True)
checks=[]
frame_deltas=[]
stage=0
started=time.monotonic()
busy=False
p=pc=c=tomb=dog=None
start_z=0.

def get(o,n): return o.get_editor_property(n)
def call(o,n,*args): return o.call_method(n,args)
def check(name,ok,detail=''):
    checks.append({'name':name,'passed':bool(ok),'detail':str(detail)})
    if not ok: raise AssertionError(name+': '+str(detail))
def press(keys,duration=.03):
    entries=[]
    for name in keys.split('+'):
        k=u.Key(); k.set_editor_property('key_name',name)
        entries.append(u.InputToolsetEntry(key=k,value=u.Vector(1,0,0)))
    lib=u.get_default_object(u.load_class(None,'/Script/Engine.SubsystemBlueprintLibrary'))
    sub=lib.call_method('GetLocalPlayerSubSystemFromPlayerController',(pc,u.InputToolset))
    sub.apply_input(u.InputToolsetApplyInputRequest(entries=entries,duration_seconds=duration,world=p.get_world()))
def ground(x,y): return call(tomb,'GroundHeight',float(x),float(y))
def place(x,y,z=None,yaw=0,pitch=-10):
    p.character_movement.stop_movement_immediately()
    p.set_actor_location(u.Vector(x,y,ground(x,y)+100 if z is None else z),False,True)
    p.set_actor_rotation(u.Rotator(yaw=yaw),False)
    pc.set_control_rotation(u.Rotator(pitch=pitch,yaw=yaw))
def capture(name):
    r=u.get_default_object(u.SceneCaptureToolset).call_method('CaptureGameViewport',(p.get_world(),1600))
    data=re.search(r'Data="?([A-Za-z0-9+/=]+)',r.export_text()).group(1)
    (out/name).write_bytes(base64.b64decode(data))
def next_stage(n):
    global stage,started
    stage=n; started=time.monotonic()
def finish(error=None):
    times=sorted(frame_deltas)
    timing={'samples':len(times),'median_frame_ms':round(times[len(times)//2]*1000,2) if times else None,
            'note':'Editor PIE sampling; capture stalls excluded, not a packaged performance benchmark.'}
    (out/'Verification.json').write_text(json.dumps({'ok':error is None,'checks':checks,'frame_timing':timing,'error':error},ensure_ascii=False,indent=2),encoding='utf-8')
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()

def tick(dt):
    global p,pc,c,tomb,dog,busy,start_z
    if busy:return
    if stage>1 and 0<dt<.5:frame_deltas.append(dt)
    busy=True
    try:
        if time.monotonic()-started>150:raise TimeoutError('Royal tomb stage '+str(stage))
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world:return
        elapsed=time.monotonic()-started
        if stage==0:
            p=u.GameplayStatics.get_player_character(world,0)
            tomb=u.GameplayStatics.get_actor_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeRoyalTomb'))
            dog=u.GameplayStatics.get_actor_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeDogBoss'))
            if not p or not tomb or not dog:return
            pc=u.GameplayStatics.get_player_controller(world,0);c=get(p,'combat')
            if not pc.get_hud():return
            check('Royal tomb uses the native player',p.get_class().get_path_name()=='/Script/Soullike.SoullikeDemoCharacter')
            check('TreeGen forest is populated',get(tomb,'TreeCount')>200,get(tomb,'TreeCount'))
            check('Stone road and architecture are instanced',get(tomb,'StoneInstanceCount')>500,get(tomb,'StoneInstanceCount'))
            check('Walkable terrain has collision',get(tomb,'Terrain').get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION)
            check('Campaign bow is locked',not get(c,'bBowUnlocked') and not get(c,'bBowEquipped') and get(c,'Arrows')==0)
            check('Exactly one dog guardian is placed',len(u.GameplayStatics.get_all_actors_of_class(world,dog.get_class()))==1)
            regulars=u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/Soullike.SoullikeTrainingEnemy'))
            check('Three regular enemies are outside the boss court',len(regulars)==3)
            for a in regulars+[dog]:
                a.set_actor_tick_enabled(False)
                a.character_movement.set_component_tick_enabled(False)
            check('Guardian gate begins physically closed',get(tomb,'DogGate').get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION and not get(tomb,'bDogGateOpen'))
            check('Shortcut begins barred',not get(tomb,'bShortcutOpen'))
            next_stage(1)
        elif stage==1 and elapsed>6:
            check('Player starts grounded at the pine approach',p.character_movement.is_moving_on_ground())
            capture('01_Pine_Approach.png')
            start_z=p.get_actor_location().z
            press('F');next_stage(2)
        elif stage==2 and elapsed>.18:
            check('Fixed F jump works on authored terrain',p.get_actor_location().z>start_z+15)
            next_stage(3)
        elif stage==3 and elapsed>.8:
            place(1100,-100)
            press('W+SpaceBar',2.4);next_stage(4)
        elif stage==4 and elapsed>2.7:
            check('Player physically crosses Geumcheon bridge',p.get_actor_location().x>2250,p.get_actor_location())
            check('Bridge exit has continuous ground',p.character_movement.is_moving_on_ground(),p.get_actor_location())
            place(2350,-80,pitch=-5)
            press('Left');next_stage(5)
        elif stage==5 and elapsed>.7:
            check('Weapon shortcut cannot grant the chapter two bow',not get(c,'bBowEquipped') and get(c,'Arrows')==0)
            capture('02_Hongsalmun.png')
            place(6800,-950)
            u.GameplayStatics.apply_damage(p,40,None,dog,None)
            next_stage(6)
        elif stage==6 and elapsed>.5:
            press('E');next_stage(7)
        elif stage==7 and elapsed>.25:
            check('E registers the second jangseung',get(tomb,'ActiveCheckpoint')==1)
            expected=call(tomb,'CheckpointLocation',1)
            check('Rest restores health at the registered point',get(c,'Health')==100 and abs(p.get_actor_location().x-expected.x)<5)
            check('Rest preserves the chapter one weapon lock',get(c,'Arrows')==0 and not get(c,'bBowUnlocked'))
            u.GameplayStatics.apply_damage(p,1000,None,dog,None)
            press('E');next_stage(8)
        elif stage==8 and elapsed>.3:
            expected=call(tomb,'CheckpointLocation',1)
            check('Death retry returns to the latest registered jangseung',get(c,'Health')==100 and abs(p.get_actor_location().x-expected.x)<5)
            place(10700,0)
            press('W+SpaceBar',1.5);next_stage(9)
        elif stage==9 and elapsed>1.8:
            check('Unbeaten guardian gate blocks physical traversal',11000<p.get_actor_location().x<11190,p.get_actor_location())
            place(9475,0)
            press('LeftMouseButton');next_stage(10)
        elif stage==10 and elapsed>.8:
            check('Native sword damages the placed dog guardian',get(dog,'Health')==1175,get(dog,'Health'))
            place(8050,-100)
            next_stage(11)
        elif stage==11 and elapsed>.5:
            capture('03_Guardian_Court.png')
            u.GameplayStatics.apply_damage(dog,100000,pc,p,None)
            next_stage(12)
        elif stage==12 and elapsed>.5:
            check('Guardian defeat opens the actual gate',get(tomb,'bDogGateOpen') and get(tomb,'DogGate').get_collision_enabled()==u.CollisionEnabled.NO_COLLISION)
            place(10700,0)
            press('W+SpaceBar',1.8);next_stage(13)
        elif stage==13 and elapsed>2.1:
            check('Opened gate allows physical traversal',p.get_actor_location().x>11500,p.get_actor_location())
            place(12000,0,pitch=-4)
            next_stage(14)
        elif stage==14 and elapsed>.6:
            capture('04_Jeongjagak_Approach.png')
            press('W+SpaceBar',6.2);next_stage(15)
        elif stage==15 and elapsed>6.5:
            check('Shallow steps and the T-shaped hall are traversable',p.get_actor_location().x>15700,p.get_actor_location())
            check('Hall exit reconnects to the upper slope',p.character_movement.is_moving_on_ground(),p.get_actor_location())
            place(11000,-3400)
            press('E');next_stage(16)
        elif stage==16 and elapsed>.2:
            check('Shortcut cannot be opened from its barred side',not get(tomb,'bShortcutOpen'))
            place(11380,-3400)
            press('E');next_stage(17)
        elif stage==17 and elapsed>.4:
            check('E opens shortcut from the inner side',get(tomb,'bShortcutOpen') and get(tomb,'ShortcutGate').get_collision_enabled()==u.CollisionEnabled.NO_COLLISION)
            place(14800,-2100,ground(14500,0)+270,yaw=110,pitch=0)
            next_stage(18)
        elif stage==18 and elapsed>.5:
            capture('05_Hall_Detail.png')
            place(16600,-950)
            press('E');next_stage(19)
        elif stage==19 and elapsed>.3:
            check('Third jangseung can be registered',get(tomb,'ActiveCheckpoint')==2)
            check('Rest does not resurrect the defeated guardian',get(dog,'Health')==0 and get(tomb,'bDogGateOpen'))
            place(16800,0)
            press('W+SpaceBar',6.2);next_stage(20)
        elif stage==20 and elapsed>6.5:
            check('Upper ascent can be climbed with live movement',p.get_actor_location().x>20200,p.get_actor_location())
            check('Upper tomb court is reached',get(tomb,'bUpperCourtReached'))
            check('Upper court is grounded',p.character_movement.is_moving_on_ground())
            place(20700,-700,pitch=-6)
            next_stage(21)
        elif stage==21 and elapsed>.6:
            capture('06_Upper_Tomb.png')
            u.GameplayStatics.apply_damage(p,1000,None,dog,None)
            press('E');next_stage(22)
        elif stage==22 and elapsed>.3:
            expected=call(tomb,'CheckpointLocation',2)
            check('Upper court death returns to the third jangseung',abs(p.get_actor_location().x-expected.x)<5 and get(c,'Health')==100)
            check('Death retains cleared gate and unlocked shortcut',get(tomb,'bDogGateOpen') and get(tomb,'bShortcutOpen') and get(dog,'Health')==0)
            p.character_movement.set_component_tick_enabled(False)
            p.set_actor_hidden_in_game(True)
            get(p,'SpringArm').set_editor_property('target_arm_length',0.)
            get(p,'SpringArm').set_editor_property('socket_offset',u.Vector(0,0,0))
            place(10000,-15000,14000,yaw=77,pitch=-39)
            u.SystemLibrary.execute_console_command(world,'showhud',pc)
            next_stage(23)
        elif stage==23 and elapsed>1.:
            capture('07_Royal_Tomb_Overview.png')
            finish()
    except Exception:finish(traceback.format_exc())
    finally:busy=False

u.EditorPythonScripting.set_keep_python_script_alive(True)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/RoyalTomb/L_RoyalTomb')
handle=u.register_slate_post_tick_callback(tick)
u.get_default_object(u.EditorAppToolset).call_method('StartPIE',(None,))
