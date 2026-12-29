import sys,pathlib,unreal as u,math,traceback,json
ROOT=pathlib.Path(u.Paths.project_dir());sys.path.insert(0,str(ROOT/'Scripts'))
import upgrade_combat as c
from build_prototype import B,D,AS,ES,LS,P,E,var,func,write,compile,fn,event,v,at
OUT=ROOT/'Saved'/'CombatUpgrade'
def get_component(bp,name):return c.comp(bp,u.StaticMeshComponent,name)
def finish():
    LS.load_level('/Game/Prototype/L_CombatPrototype')
    for name in ['Wood','Steel','Dark','Red','String','Ivory','Brass']:c.M[name]=u.load_asset(c.FOLDER+'/M_'+name)
    # Reuse the mannequin's two-hand pose, add a visible draw/release motion to its right forearm.
    animpath=c.FOLDER+'/AS_BowDraw'
    a=u.load_asset(animpath) if AS.does_asset_exist(animpath) else AS.duplicate_asset(c.RIFLE,animpath)
    control=a.controller
    control.open_bracket('Bow draw and release',False)
    control.set_frame_rate(u.FrameRate(numerator=30,denominator=1),False)
    control.set_number_of_frames(u.FrameNumber(value=32),False)
    for bone in ['lowerarm_r','hand_r','spine_03']:
        pose=u.AnimationLibrary.get_bone_pose_for_time(u.load_asset(c.RIFLE),bone,0.,False)
        positions=[];rotations=[];scales=[]
        for frame in range(33):
            t=frame/30.;pull=min(t/.7,1.) if t<.7 else max(0.,1.-(t-.7)/.12)
            delta=u.Rotator(pitch=(-22*pull if bone=='lowerarm_r' else 0),yaw=(7*pull if bone=='spine_03' else 0),roll=(8*pull if bone=='hand_r' else 0)).quaternion()
            positions.append(pose.translation);rotations.append(pose.rotation*delta);scales.append(pose.scale3d)
        control.set_bone_track_keys(bone,positions,rotations,scales,False)
    control.close_bracket(False);AS.save_loaded_asset(a)
    # Tangible arrow with a shaft, arrowhead and red fletching. Runtime movement traces its own path.
    arrow,r=c.model('BP_Arrow_Projectile')
    if r:
        c.segment(r,'ArrowShaft',(-45,0,0),(35,0,0),.6,'Wood')
        c.shape(r,'SteelArrowhead','Cone',(40,0,0),(.035,.035,.14),'Steel',u.Rotator(pitch=90))
        c.shape(r,'FletchingA','Cube',(-35,0,0),(.12,.075,.008),'Red')
        c.shape(r,'FletchingB','Cube',(-35,0,0),(.12,.008,.075),'Red')
    var(arrow,'Age','float')
    ar=event('self.ReceiveTick',f'''(set `self.Age` (+ {v('Age')} DeltaSeconds))
      (bind nextLocation (+ {at()} (* (`self.GetActorForwardVector`) (* DeltaSeconds 2400.0))))
      (bind (hit blocked) (`KismetSystemLibrary.LineTraceSingle` :`Start` {at()} :`End` nextLocation :`TraceChannel` "TraceTypeQuery1" :`ActorsToIgnore` (`|MakeArray` self (`self.GetOwner`)) :`bIgnoreSelf` true :`DrawDebugType` "None"))
      (if blocked
        (bind (blocking penetration time distance location impact normal impactnormal physmat hitActor) (`GameplayStatics.BreakHitResult` hit))
        (bind (victim isEnemy) (cast `{E}` hitActor :!pure true))
        (if isEnemy (`{E}.TakeCombatHit` victim 20.0 8.0))
        (`self.K2_DestroyActor`)
        (else (`self.K2_SetActorLocation` :`NewLocation` nextLocation :`bTeleport` true)))
      (if (> {v('Age')} 0.8) (`self.K2_DestroyActor`))''','(params (DeltaSeconds))')
    write(arrow,ar);compile(arrow)
    # Split the bowstring at the nock. Pulling changes both segment transforms.
    bow=u.load_asset(c.FOLDER+'/BP_Gakgung_Sample')
    for part in ['StringUpper','StringLower']:
        comp=c.comp(bow,u.StaticMeshComponent,part)
        comp.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cylinder'));comp.set_material(0,c.M['String']);comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    func(bow,'SetDrawAmount','(params (Amount :type Float))')
    bd='(params (Amount :type Float))\n'
    bd+='(`SceneComponent.SetVisibility` (`self.BowString`) false false)\n'
    for part,z in [('StringUpper',60.),('StringLower',-60.)]:
        key=part.lower()
        bd+=f'''(bind {key}Start (`KismetMathLibrary.MakeVector` (* -28.0 Amount) 0.0 0.0))
          (bind {key}End (`KismetMathLibrary.MakeVector` 20.0 0.0 {z}))
          (`SceneComponent.K2_SetRelativeLocation` :`self` (`self.{part}`) :`NewLocation` (* (+ {key}Start {key}End) 0.5))
          (`SceneComponent.K2_SetRelativeRotation` :`self` (`self.{part}`) :`NewRotation` (`KismetMathLibrary.MakeRotFromZ` (- {key}End {key}Start)))
          (`SceneComponent.SetRelativeScale3D` :`self` (`self.{part}`) :`NewScale3D` (`KismetMathLibrary.MakeVector` 0.006 0.006 (/ (`KismetMathLibrary.Vector_Distance` {key}Start {key}End) 100.0)))\n'''
    write(bow,fn('SetDrawAmount',bd));compile(bow)
    player=u.load_asset(P)
    for scope in ['CombatTick','UpdateVisuals']:
        baseline=OUT/('WeaponBase_'+scope+'.dsl')
        if not baseline.exists():baseline.write_text(c.read(player,scope),encoding='utf8')
    func(player,'FireArrow')
    mesh=v('Mesh');en=v('Enemy')
    fire=f'''(bind spawnPos (+ {at()} (* (`self.GetActorForwardVector`) 65.0) (0.0 0.0 25.0)))
      (bind aim (select bool {v('Locked')} :`false` (`self.GetControlRotation`) :`true` (`KismetMathLibrary.FindLookAtRotation` spawnPos {at(en)})))
      (bind spawnTransform (`KismetMathLibrary.MakeTransform` spawnPos aim (1.0 1.0 1.0)))
      (bind projectile (`|SpawnActorFromClass` :`Class` "{c.FOLDER}/BP_Arrow_Projectile.BP_Arrow_Projectile_C" :`SpawnTransform` spawnTransform :`CollisionHandlingOverride` "AlwaysSpawn" :`Owner` self))'''
    write(player,fn('FireArrow',fire))
    tick=(OUT/'WeaponBase_CombatTick.dsl').read_text(encoding='utf8')
    tick=tick.replace('(`self.CommitAttack` 20.0 8.0 1800.0)','(`self.FireArrow`)')
    write(player,tick)
    visuals=(OUT/'WeaponBase_UpdateVisuals.dsl').read_text(encoding='utf8')
    # Bow draw is a real animation sequence, not the idle sample used for the stance.
    old=f'"{c.RIFLE}"'
    # Keep the looping idle aim; on each shot play the authored non-looping draw.
    visual_extra=f'''(if (== {v('State')} 6)
        (if (< {v('ActionTime')} 0.03) {c.play(mesh,animpath,1.,False)}))
      (bind bowActor (cast `{c.FOLDER}/BP_Gakgung_Sample` (`ChildActorComponent.ChildActor` {v('BowHeld')})))
      (`{c.FOLDER}/BP_Gakgung_Sample.SetDrawAmount` bowActor
        (select bool (and (== {v('State')} 6) (< {v('ActionTime')} 0.7)) :`false` 0.0 :`true` (`KismetMathLibrary.FMin` 1.0 (/ {v('ActionTime')} 0.7))))'''
    write(player,c.append_body(visuals,visual_extra));compile(player)
    AS.save_directory('/Game/Prototype',only_if_is_dirty=False,recursive=True)
    (OUT/'weapons-result.json').write_text(json.dumps({'ok':True,'arrow':'actual projectile, 2400 cm/s, 0.8 s lifetime, traced collision','bow':'sample pose + authored draw/release keys + animated string'},indent=2),encoding='utf8')
try:
    (OUT/'weapons-error.txt').unlink(missing_ok=True);finish()
except Exception:
    (OUT/'weapons-error.txt').write_text(traceback.format_exc(),encoding='utf8');raise
