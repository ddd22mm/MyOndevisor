import unreal as u, pathlib, time, traceback, base64, re
root=pathlib.Path(u.Paths.project_dir())/'Saved'
(root/'PreviewError.txt').unlink(missing_ok=True)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/Prototype/L_CombatPrototype')
started=time.monotonic(); stage=0
def tick(dt):
    global stage,started
    try:
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if world and stage==0:
            p=u.GameplayStatics.get_player_character(world,0)
            if not p:return
            p.get_editor_property('Enemy').set_editor_property('Enabled',False)
            u.GameplayStatics.get_player_controller(world,0).set_control_rotation(u.Rotator(pitch=-12,yaw=0,roll=0))
            stage=1;started=time.monotonic()
        if stage==1 and time.monotonic()-started>6:
            capture=u.get_default_object(u.SceneCaptureToolset).call_method('CaptureGameViewport',(world,1600))
            serialized=capture.export_text()
            encoded=re.search(r'Data="?([A-Za-z0-9+/=]+)',serialized).group(1)
            (root/'PrototypePreview.png').write_bytes(base64.b64decode(encoded))
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        if time.monotonic()-started>120: raise TimeoutError('Preview timeout')
    except Exception:
        (root/'PreviewError.txt').write_text(traceback.format_exc(),encoding='utf8')
        u.unregister_slate_post_tick_callback(handle)
        u.SystemLibrary.quit_editor()
handle=u.register_slate_post_tick_callback(tick)
u.get_default_object(u.EditorAppToolset).call_method('StartPIE',(None,))
