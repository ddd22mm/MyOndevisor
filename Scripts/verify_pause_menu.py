"""Verify native pause UI, frozen simulation, preference persistence and resume."""
import unreal as u
import pathlib,json,time,traceback,re,base64
out=pathlib.Path(u.Paths.project_saved_dir())/'PauseMenu'
out.mkdir(parents=True,exist_ok=True)
checks=[]
stage=0
started=time.monotonic()
pc=p=c=world=settings=None
before_time=before_action=0.
original=None
busy=False
inspector=None
pre_mode=u.GameUserSettings.get_game_user_settings().get_fullscreen_mode()
def call(o,n,*args):return o.call_method(n,args)
def get(o,n):return o.get_editor_property(n)
def check(name,ok,detail=''):
    checks.append({'name':name,'passed':bool(ok),'detail':str(detail)})
    if not ok:raise AssertionError(name+': '+str(detail))
def capture(name):
    r=u.get_default_object(u.SceneCaptureToolset).call_method('CaptureGameViewport',(world,1440))
    (out/name).write_bytes(base64.b64decode(re.search(r'Data="?([A-Za-z0-9+/=]+)',r.export_text()).group(1)))
def click(label):
    global inspector
    if inspector is None:
        inspector=u.get_default_object(u.load_class(None,'/Script/SlateInspectorToolset.SlateInspectorToolset'))
        call(inspector,'Observe','',60)
    snapshot=call(inspector,'Snapshot','',60,False)
    (out/'WidgetTree.txt').write_text(snapshot,encoding='utf-8')
    candidates=[line for line in snapshot.splitlines() if 'button' in line and '"'+label+'"' in line]
    if not candidates:raise AssertionError('Visible button not found: '+label)
    ref=re.search(r'\[ref=([^\]]+)\]',candidates[0]).group(1)
    check('Mouse click delivered: '+label,call(inspector,'Click',ref,u.SlateInspectorToolsetClickParams()))
def press(name):
    key=u.Key();key.set_editor_property('key_name',name)
    lib=u.get_default_object(u.load_class(None,'/Script/Engine.SubsystemBlueprintLibrary'))
    sub=lib.call_method('GetLocalPlayerSubSystemFromPlayerController',(pc,u.InputToolset))
    sub.apply_input(u.InputToolsetApplyInputRequest(entries=[u.InputToolsetEntry(key=key,value=u.Vector(1,0,0))],duration_seconds=.03,world=world))
def advance(n):
    global stage,started
    stage=n;started=time.monotonic()
def finish(error=None):
    try:
        if pc and original:
            call(pc,'ApplyMenuOptions',*original)
            call(pc,'ResumeGame')
    except Exception:pass
    (out/'Verification.json').write_text(json.dumps({'ok':error is None,'checks':checks,'error':error},ensure_ascii=False,indent=2),encoding='utf-8')
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
def tick(dt):
    global busy,world,p,pc,c,settings,original,before_time,before_action,inspector
    if busy:return
    busy=True
    try:
        elapsed=time.monotonic()-started
        if elapsed>90:raise TimeoutError('Pause stage '+str(stage))
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world:return
        if stage==0:
            p=u.GameplayStatics.get_player_character(world,0);pc=u.GameplayStatics.get_player_controller(world,0)
            if not p or not pc or not pc.get_hud():return
            check('Native pause controller is used',pc.get_class().get_path_name()=='/Script/Soullike.SoullikePlayerController')
            inspector=u.get_default_object(u.load_class(None,'/Script/SlateInspectorToolset.SlateInspectorToolset'))
            call(inspector,'Observe','',60)
            settings=u.GameUserSettings.get_game_user_settings()
            check('Native persistent settings class is loaded',settings.get_class().get_path_name()=='/Script/Soullike.SoullikeUserSettings',settings.get_class())
            original=(call(pc,'GetMasterVolume'),call(pc,'GetMouseSensitivity'),pre_mode!=u.WindowMode.WINDOWED,settings.is_v_sync_enabled())
            c=get(p,'combat')
            advance(1)
        elif stage==1 and elapsed>.8:
            call(c,'Request',u.SoullikeAction.LIGHT)
            press('Escape');advance(2)
        elif stage==2 and elapsed>.3:
            check('Escape opens the pause menu',call(pc,'IsPauseMenuOpen'))
            check('World simulation is paused',u.GameplayStatics.is_game_paused(world))
            check('Main pause screen is visible',call(pc,'GetMenuScreen')=='Main')
            check('Mouse cursor is visible',get(pc,'bShowMouseCursor'))
            before_time=u.GameplayStatics.get_time_seconds(world)
            before_action=get(c,'Elapsed')
            capture('01_Pause.png')
            advance(3)
        elif stage==3 and elapsed>.8:
            check('World time stays frozen',abs(u.GameplayStatics.get_time_seconds(world)-before_time)<.001)
            check('Combat action timing stays frozen',abs(get(c,'Elapsed')-before_action)<.001)
            click('설정');advance(4)
        elif stage==4 and elapsed>.3:
            check('Settings screen is visible',call(pc,'GetMenuScreen')=='Settings')
            capture('02_Settings.png')
            call(pc,'ApplyMenuOptions',.37,1.35,original[2],original[3])
            check('Audio preference is applied',abs(call(pc,'GetMasterVolume')-.37)<.001)
            check('Camera sensitivity is applied',abs(call(pc,'GetMouseSensitivity')-1.35)<.001)
            settings.load_settings(True)
            check('Audio preference survives file reload',abs(call(pc,'GetMasterVolume')-.37)<.001)
            check('Mouse preference survives file reload',abs(call(pc,'GetMouseSensitivity')-1.35)<.001)
            check('Settings leave the battle paused',u.GameplayStatics.is_game_paused(world))
            click('뒤로');advance(8)
        elif stage==8 and elapsed>.3:
            check('Back button returns to main screen',call(pc,'GetMenuScreen')=='Main')
            click('게임 종료');advance(5)
        elif stage==5 and elapsed>.3:
            check('Quit requires an explicit confirmation screen',call(pc,'GetMenuScreen')=='Quit')
            capture('03_Quit_Confirmation.png')
            click('취소')
            check('Cancel returns to main pause screen',call(pc,'GetMenuScreen')=='Main')
            advance(9)
        elif stage==9 and elapsed>.3:
            click('재개')
            check('Resume clears pause state',not u.GameplayStatics.is_game_paused(world) and not call(pc,'IsPauseMenuOpen'))
            check('Resume restores hidden cursor',not get(pc,'bShowMouseCursor'))
            advance(6)
        elif stage==6 and elapsed>.8:
            check('World time advances after resume',u.GameplayStatics.get_time_seconds(world)>before_time+.2)
            check('Combat continues after resume','IDLE' in str(get(c,'Action')).upper())
            for i in range(3):call(pc,'TogglePauseMenu');call(pc,'ResumeGame')
            check('Repeated open/resume leaves no active menu',call(pc,'GetMenuScreen')=='Closed' and not u.GameplayStatics.is_game_paused(world))
            finish()
    except Exception:finish(traceback.format_exc())
    finally:busy=False
u.EditorPythonScripting.set_keep_python_script_alive(True)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/RoyalTomb/L_RoyalTomb')
handle=u.register_slate_post_tick_callback(tick)
u.get_default_object(u.EditorAppToolset).call_method('StartPIE',(None,))
