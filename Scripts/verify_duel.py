"""Fresh reload, actual Blueprint execution, live input, bone motion and viewport captures."""
import unreal as u,pathlib,json,time,traceback,base64,re
ROOT=pathlib.Path(u.Paths.project_dir());OUT=ROOT/'Saved'/'DuelVerification';OUT.mkdir(exist_ok=True)
checks=[];stage=0;started=time.monotonic();p=None;e=None;hand_start=None;shot_result=None
def get(o,n):return o.get_editor_property(n)
def put(o,n,v):o.set_editor_property(n,v)
def run(o,n,*args):return o.call_method(n,args)
def check(name,ok,detail=''):
    checks.append({'name':name,'passed':bool(ok),'detail':str(detail)})
    if not ok:raise AssertionError(name+': '+str(detail))
def tick_player(dt):run(p,'CombatTick',dt)
def reset_near(distance=175):
    run(p,'ResetAtCheckpoint');put(e,'Enabled',False)
    p.set_actor_location(u.Vector(0,0,100),False,True);p.set_actor_rotation(u.Rotator(yaw=0),False)
    e.set_actor_location(u.Vector(distance,0,90),False,True);e.set_actor_rotation(u.Rotator(yaw=180),False)
def capture(name):
    world=p.get_world()
    result=u.get_default_object(u.SceneCaptureToolset).call_method('CaptureGameViewport',(world,1440))
    data=re.search(r'Data="?([A-Za-z0-9+/=]+)',result.export_text()).group(1)
    (OUT/(name+'.png')).write_bytes(base64.b64decode(data))
def static_checks():
    check('Regular mob data',get(e,'MaxHealth')==100 and get(e,'DisplayNameKo')=='이매탈 광대')
    check('Enemy skeletal body exists',get(e,'EnemyBody').get_skeletal_mesh_asset() is not None)
    check('Sword child model attached',get(p,'SwordHeld').get_editor_property('child_actor') is not None)
    check('Bow child model attached',get(p,'BowHeld').get_editor_property('child_actor') is not None)
    altar=u.GameplayStatics.get_actor_of_class(p.get_world(),u.load_class(None,'/Game/Prototype/Visuals/BP_Jangseung_Altar.BP_Jangseung_Altar_C'))
    check('Distinct Jangseung actor exists',altar is not None)
    check('Carved face, bird and brazier geometry',len(altar.get_components_by_class(u.StaticMeshComponent))>=20)
    p.set_actor_tick_enabled(False);e.set_actor_tick_enabled(False)
    reset_near();run(p,'Light')
    check('Sword action plays an animation',get(get(p,'Mesh'),'animation_mode')==u.AnimationMode.ANIMATION_SINGLE_NODE)
    tick_player(.29);check('Light hit deals 25 to normal mob',get(e,'Health')==75,get(e,'Health'))
    tick_player(.1);check('No duplicate damage during one swing',get(e,'Health')==75)
    run(p,'SwitchWeapon');check('Weapon switch cannot cancel attack',get(p,'State')==1 and not get(p,'Bow'))
    tick_player(.3);check('Idle restores movement animation',get(p,'State')==0 and get(get(p,'Mesh'),'animation_mode')==u.AnimationMode.ANIMATION_BLUEPRINT)
    run(p,'Heavy');tick_player(.61);check('Heavy hit deals 45',get(e,'Health')==30,get(e,'Health'))
    reset_near()
    for i in range(4):run(p,'Light');tick_player(.61)
    check('Four light hits defeat 100 HP enemy',get(e,'Health')==0 and get(e,'Phase')==5)
    check('Regular mob falls without boss seal',get(e,'Sealed') and not e.get_editor_property('hidden'))
    check('Corpse collision disabled',not e.get_actor_enable_collision())
    run(p,'ResetAtCheckpoint');check('Checkpoint respawns ordinary mob',get(e,'Health')==100 and not get(e,'Sealed') and e.get_actor_enable_collision())
    put(p,'Health',40.);run(p,'Heal');tick_player(.79)
    check('Heal remains pending before .8',get(p,'Health')==40 and get(p,'Heals')==3)
    run(p,'ReceiveCombatDamage',20.,e);check('Hit interrupts heal without charge',get(p,'Heals')==3 and get(p,'Health')==20 and get(p,'State')==7)
    reset_near();run(p,'Dodge');tick_player(.1);run(p,'ReceiveCombatDamage',20.,e)
    check('Dodge invulnerability retained',get(p,'Health')==100)
    reset_near();put(p,'Guard',True);run(p,'ReceiveCombatDamage',20.,e)
    check('Frontal guard reduces 20 to 9',get(p,'Health')==91 and get(p,'Stamina')==75)
    reset_near();run(p,'ReceiveCombatDamage',500.,e);check('Player death plays death state',get(p,'State')==8)
    run(p,'Interact');check('Death retry restores resources',get(p,'Health')==100 and get(p,'Heals')==3 and get(p,'Arrows')==12 and get(e,'Health')==100)
    p.set_actor_tick_enabled(True);e.set_actor_tick_enabled(True)
def finish(error=None):
    (OUT/'result.json').write_text(json.dumps({'ok':error is None,'checks':checks,'error':error},ensure_ascii=False,indent=2),encoding='utf8')
    u.unregister_slate_post_tick_callback(handle);u.SystemLibrary.quit_editor()
def on_tick(dt):
    global stage,started,p,e,hand_start,shot_result
    try:
        if time.monotonic()-started>120:raise TimeoutError('Duel verification timeout')
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world:return
        if stage==0:
            p=u.GameplayStatics.get_player_character(world,0)
            if not p:return
            e=get(p,'Enemy')
            if not e:return
            put(e,'Enabled',False)
            if time.monotonic()-started<5:return
            static_checks()
            run(p,'ResetAtCheckpoint');put(e,'Enabled',False)
            u.GameplayStatics.get_player_controller(world,0).set_control_rotation(u.Rotator(pitch=-12,yaw=0))
            stage=1;started=time.monotonic()
        elif stage==1 and time.monotonic()-started>.6:
            capture('01_Landmarks_Weapons_HUD')
            reset_near();u.GameplayStatics.get_player_controller(world,0).set_control_rotation(u.Rotator(pitch=-12,yaw=-25))
            hand_start=get(p,'Mesh').get_socket_location('hand_r')
            key=u.Key();key.set_editor_property('key_name','LeftMouseButton')
            req=u.InputToolsetApplyInputRequest(entries=[u.InputToolsetEntry(key=key,value=u.Vector(1,0,0))],duration_seconds=.02,world=world)
            lib=u.get_default_object(u.load_class(None,'/Script/Engine.SubsystemBlueprintLibrary'))
            sub=lib.call_method('GetLocalPlayerSubSystemFromPlayerController',(u.GameplayStatics.get_player_controller(world,0),u.InputToolset))
            shot_result=sub.apply_input(req)
            stage=2;started=time.monotonic()
        elif stage==2 and get(p,'State')==1 and get(p,'ActionTime')>.17:
            check('Live LMB triggers sword attack',get(p,'State')==1,(get(p,'State'),get(p,'ActionTime')))
            moved=(get(p,'Mesh').get_socket_location('hand_r')-hand_start).length()
            check('Sword hand actually moves in PIE',moved>4,moved)
            capture('02_Player_Sword_Swing')
            stage=3;started=time.monotonic()
        elif stage==3 and get(p,'State')==0:
            reset_near();put(p,'Guard',True);put(e,'Enabled',True);put(e,'PhaseTime',1.)
            stage=4;started=time.monotonic()
        elif stage==4 and get(e,'Phase')==1 and get(e,'PhaseTime')>.35:
            check('Enemy begins first animated windup',get(e,'Phase')==1)
            capture('03_Imae_Attack_Guard')
            stage=5
        elif stage==5 and get(e,'HitsLanded')>=2:
            check('Imae combo contains two strikes',get(e,'HitsLanded')==2,get(e,'HitsLanded'))
            check('Two guarded hits deal 18 total',abs(get(p,'Health')-82)<.1,get(p,'Health'))
            reset_near(550);put(p,'Bow',True);put(p,'Locked',True);run(p,'UpdateVisuals');run(p,'Light')
            stage=6;started=time.monotonic()
        elif stage==6 and get(p,'State')==6 and get(p,'ActionTime')>.45:
            check('Bow draw before release keeps ammo',get(p,'State')==6 and get(p,'Arrows')==12)
            anim=get(p,'Mesh').get_anim_instance().get_animation_asset()
            check('Authored bow draw animation runs',anim is not None and anim.get_name()=='AS_BowDraw',anim)
            capture('04_Bow_Draw_String')
            stage=7
        elif stage==7 and get(e,'Health')<100 and get(p,'State')==0:
            check('Projectile hits enemy for 20',get(e,'Health')==80,get(e,'Health'))
            check('One projectile spends one arrow',get(p,'Arrows')==11,get(p,'Arrows'))
            run(e,'TakeCombatHit',1000.,0.)
            stage=8;started=time.monotonic()
        elif stage==8 and time.monotonic()-started>.85:
            check('Death remains a visible corpse',get(e,'Phase')==5 and not get(e,'hidden'))
            capture('05_Enemy_Defeated')
            run(p,'ResetAtCheckpoint');put(e,'Enabled',False)
            check('Post-victory reset restores duel',get(e,'Health')==100 and get(p,'Heals')==3 and get(p,'Arrows')==12)
            finish()
    except Exception:finish(traceback.format_exc())
for path in ['/Game/Prototype/BP_Player','/Game/Prototype/BP_Enemy','/Game/Prototype/BP_CombatHUD','/Game/Prototype/Visuals/BP_Arrow_Projectile','/Game/Prototype/Visuals/BP_Gakgung_Sample']:
    bp=u.load_asset(path);errors=list(u.BlueprintToolset.compile_blueprint(bp))
    check('Compile after fresh reload: '+bp.get_name(),not errors,errors)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/Prototype/L_CombatPrototype')
handle=u.register_slate_post_tick_callback(on_tick)
u.get_default_object(u.EditorAppToolset).call_method('StartPIE',(None,))
