"""UE editor authoring only. All gameplay is saved as editable Blueprint graphs."""
import unreal as u
import pathlib, json, traceback
ROOT=pathlib.Path(u.Paths.project_dir())
OUT=ROOT/'Saved'/'PrototypeBuild'
OUT.mkdir(exist_ok=True)
D=u.get_default_object(u.BlueprintDslToolset)
B=u.BlueprintToolset
AS=u.EditorAssetLibrary
ES=u.get_editor_subsystem(u.EditorActorSubsystem)
LS=u.get_editor_subsystem(u.LevelEditorSubsystem)
P='/Game/Prototype/BP_Player'
E='/Game/Prototype/BP_Enemy'
H='/Game/Prototype/BP_CombatHUD'
G='/Game/Prototype/BP_CombatGameMode'
def call(name,*args): return D.call_method(name,args)
def write(bp,text):
    (OUT/(bp.get_name()+'.dsl')).write_text(text,encoding='utf8')
    r=call('Write',bp.get_path_name(),text,'')
    return r
def compile(bp):
    errors=list(B.compile_blueprint(bp))
    if errors: raise RuntimeError(bp.get_name()+': '+str(errors))
    AS.save_loaded_asset(bp)
def asset(path,base):
    if AS.does_asset_exist(path): return u.load_asset(path)
    return B.create('/Game/Prototype',path.split('/')[-1],base)
def var(bp,name,typ):
    B.add_variable(bp,name,typ)
    u.get_default_object(B).call_method('SetVariableInstanceEditable',(bp,name,True))
    u.get_default_object(B).call_method('SetVariableCategory',(bp,name,'Prototype | Runtime',None))
def func(bp,name,params=''):
    B.add_function_graph(bp,name,None)
    write(bp,f'(fn `{name}` {params})')
def v(n): return f'(`self.{n}`)'
def setv(n,x): return f'(set `self.{n}` {x})'
def f(n,*args): return f'(`{n}` '+ ' '.join(map(str,args))+')'
def fn(n,body,params=''): return f'(fn `{n}` {params}\n{body}\n)'
def event(n,body,params=''): return f'(event `{n}` {params}\n{body}\n)'
def at(obj='self'): return f'(`Actor.K2_GetActorLocation` {obj})'
def note(s): return f'(`KismetSystemLibrary.PrintString` :`InString` "{s}" :`Duration` 1.5)'
def start(state,duration,cost=0):
    return '\n'.join([setv('State',state),setv('ActionTime','0.0'),setv('ActionDuration',duration),setv('Committed','false'),setv('Stamina',f'(- {v("Stamina")} {cost:.1f})'),setv('RegenDelay',duration+.75),setv('Guard','false')])
def ready(cost=0): return f'(and (== {v("State")} 0) (>= {v("Stamina")} {cost:.1f}))'
def sphere(pos,radius,color,duration=.1):
    return f'(`KismetSystemLibrary.DrawDebugSphere` :`Center` {pos} :`Radius` {radius:.1f} :`Segments` 16 :`LineColor` {color} :`Duration` {duration:.2f} :`Thickness` 2.0)'
WHITE='(struct :`R` 1.0 :`G` 1.0 :`B` 1.0 :`A` 1.0)'
RED='(struct :`R` 1.0 :`G` 0.1 :`B` 0.05 :`A` 1.0)'
GREEN='(struct :`R` 0.1 :`G` 1.0 :`B` 0.3 :`A` 1.0)'
YELLOW='(struct :`R` 1.0 :`G` 0.6 :`B` 0.05 :`A` 1.0)'
CYAN='(struct :`R` 0.1 :`G` 0.8 :`B` 1.0 :`A` 1.0)'

def build():
    # Empty map, separate from the template and source design data.
    map_path='/Game/Prototype/L_CombatPrototype'
    if AS.does_asset_exist(map_path):
        assert LS.load_level(map_path)
        for actor in ES.get_all_level_actors():
            if isinstance(actor,(u.StaticMeshActor,u.PlayerStart,u.DirectionalLight,u.SkyLight,u.TextRenderActor)):
                ES.destroy_actor(actor)
    else:
        assert LS.new_level(map_path)
    player=u.load_asset(P) if AS.does_asset_exist(P) else AS.duplicate_asset('/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter',P)
    for interface in u.get_default_object(B).call_method('ListInterfaces',(player,False)):
        u.get_default_object(B).call_method('RemoveInterface',(player,interface,False))
    enemy=asset(E,u.StaticMeshActor)
    hud=asset(H,u.HUD)
    gm=asset(G,u.GameModeBase)
    for n,t in {'Health':'float','Stamina':'float','Heals':'int','Arrows':'int','State':'int','ActionTime':'float','ActionDuration':'float','Committed':'bool','RegenDelay':'float','Guard':'bool','Bow':'bool','Locked':'bool','Checkpoint':'Vector','Enemy':E+' Object Reference','LastDamage':'float','Combo':'int','Buffered':'int','BufferTime':'float','DodgeDirection':'Vector'}.items(): var(player,n,t)
    for n,t in {'Blocked':'bool','JumpTime':'float','SprintHeld':'bool'}.items(): var(player,n,t)
    for n,t in {'Health':'float','Posture':'float','PostureDelay':'float','Stagger':'float','Phase':'int','Pattern':'int','PhaseTime':'float','Player':'Character Object Reference','Sealed':'bool','StartLocation':'Vector','Enabled':'bool'}.items(): var(enemy,n,t)
    # Declare signatures first so references resolve regardless of body order.
    pfunc={'ResetAtCheckpoint':'','Light':'','Heavy':'','Dodge':'','Heal':'','SwitchWeapon':'','Interact':'','TryJump':'','CombatTick':'(params (Dt :type Float))','CommitAttack':'(params (Damage :type Float) (Posture :type Float) (Reach :type Float))','ReceiveCombatDamage':'(params (Damage :type Float) (Causer :type "Actor Object Reference"))'}
    efunc={'ResetEnemy':'','TakeCombatHit':'(params (Damage :type Float) (PostureDamage :type Float))','EnemyTick':'(params (Dt :type Float))'}
    for n,sig in pfunc.items(): func(player,n,sig)
    for n,sig in efunc.items(): func(enemy,n,sig)
    compile(player); compile(enemy)
    ecdo=B.get_default_object(enemy)
    mesh=ecdo.get_component_by_class(u.StaticMeshComponent)
    mesh.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
    mesh.set_editor_property('relative_scale3d',u.Vector(.8,.8,1.8))
    mesh.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    ecdo.set_editor_property('can_be_damaged',True)
    # Prototype settings are editable Blueprint defaults.
    pcdo=B.get_default_object(player)
    pcdo.get_component_by_class(u.CharacterMovementComponent).set_editor_property('max_walk_speed',450.)
    pcdo.set_editor_property('health',100.)
    pcdo.set_editor_property('stamina',100.)
    pcdo.set_editor_property('heals',3)
    pcdo.set_editor_property('arrows',12)
    ecdo.set_editor_property('health',1200.)
    ecdo.set_editor_property('enabled',True)
    # Enemy functions: windup -> one committed hit -> recovery; no repeated hit during active frames.
    er=[]
    er.append(event('self.ReceiveBeginPlay',f'''(set `self.StartLocation` {at()})
        (set `self.Player` (`GameplayStatics.GetPlayerCharacter` 0))
        (`self.ResetEnemy`)'''))
    er.append(fn('ResetEnemy',f'''(set `self.Health` 1200.0) (set `self.Posture` 0.0)
        (set `self.Stagger` 0.0) (set `self.PostureDelay` 0.0)
        (set `self.Phase` 0) (set `self.Pattern` 0) (set `self.PhaseTime` 0.0)
        (set `self.Sealed` false)
        (`self.SetActorHiddenInGame` false)
        (`self.SetActorEnableCollision` true)
        (`self.K2_SetActorLocation` :`NewLocation` {v('StartLocation')} :`bTeleport` true)'''))
    er.append(fn('TakeCombatHit',f'''(if (and (> {v('Health')} 0.0) (not {v('Sealed')}))
        (set `self.Health` (`KismetMathLibrary.FMax` 0.0 (- {v('Health')} Damage)))
        (set `self.PostureDelay` 3.0)
        (if (<= {v('Stagger')} 0.0)
          (set `self.Posture` (+ {v('Posture')} PostureDamage))
          (if (>= {v('Posture')} 100.0)
            (set `self.Stagger` 2.5) (set `self.Posture` 0.0)
            (set `self.Phase` 0) (set `self.PhaseTime` 0.0)))
        {sphere(at(),100,CYAN,.2)}
        (if (<= {v('Health')} 0.0) {note('Enemy defeated: hold nothing, press E nearby for brush seal.')}))''',efunc['TakeCombatHit']))
    distance=f'(`Actor.GetDistanceTo` self {v("Player")})'
    er.append(event('self.ReceiveTick','(`self.EnemyTick` DeltaSeconds)','(params (DeltaSeconds))'))
    er.append(fn('EnemyTick',f'''
      (if (and {v('Enabled')} (not {v('Sealed')}) (`KismetSystemLibrary.IsValid` {v('Player')}))
        (set `self.Stagger` (- {v('Stagger')} Dt))
        (set `self.PostureDelay` (- {v('PostureDelay')} Dt))
        (if (<= {v('PostureDelay')} 0.0) (set `self.Posture` (`KismetMathLibrary.FMax` 0.0 (- {v('Posture')} (* 10.0 Dt)))))
        (if (and (> {v('Health')} 0.0) (<= {v('Stagger')} 0.0))
          (set `self.PhaseTime` (+ {v('PhaseTime')} Dt))
          (if (== {v('Phase')} 0)
            (if (and (< {distance} 1500.0) (> {distance} 170.0))
              (`self.K2_SetActorLocation` :`NewLocation` (+ {at()} (* (`KismetMathLibrary.GetDirectionUnitVector` {at()} {at(v('Player'))}) (* 170.0 Dt))) :`bSweep` true))
            (if (and (< {distance} 260.0) (> {v('PhaseTime')} 1.2))
              (set `self.Phase` 1) (set `self.PhaseTime` 0.0)
              (set `self.Pattern` (mod (+ {v('Pattern')} 1) 3))))
          (if (== {v('Phase')} 1)
            (`self.K2_SetActorRotation` :`NewRotation` (`KismetMathLibrary.FindLookAtRotation` {at()} {at(v('Player'))}))
            {sphere(at(),250,YELLOW,.04)}
            (if (> {v('PhaseTime')} (+ 0.65 (* 0.15 {v('Pattern')})))
              (set `self.Phase` 2) (set `self.PhaseTime` 0.0)
              {sphere(at(),250,RED,.2)}
              (if (< {distance} 260.0)
                (`GameplayStatics.ApplyDamage` :`DamagedActor` {v('Player')} :`BaseDamage` (select int {v('Pattern')} :`0` 15.0 :`1` 26.25 :`2` 15.0) :`DamageCauser` self))))
          (if (and (== {v('Phase')} 2) (> {v('PhaseTime')} 1.0))
            (set `self.Phase` 0) (set `self.PhaseTime` 0.0))))
      (if (and (not {v('Sealed')}) (or (<= {v('Health')} 0.0) (> {v('Stagger')} 0.0)))
        {sphere(at(),110,CYAN,.04)})''',efunc['EnemyTick']))
    write(enemy,'\n\n'.join(er)); compile(enemy)
    # Player actions share a single state lock. Input cannot cancel another action or reset resources.
    pr=[]
    pr.append(event('self.ReceiveBeginPlay',f'''(set `self.Checkpoint` {at()})
      (bind enemyActor (`GameplayStatics.GetActorOfClass` "{E}.BP_Enemy_C"))
      (bind enemyTyped (cast `{E}` enemyActor))
      (set `self.Enemy` enemyTyped)
      (`self.ResetAtCheckpoint`)'''))
    pr.append(fn('ResetAtCheckpoint',f'''(set `self.Health` 100.0) (set `self.Stamina` 100.0)
      (set `self.Heals` 3) (set `self.Arrows` 12) (set `self.State` 0)
      (set `self.Guard` false) (set `self.Bow` false) (set `self.Locked` false)
      (set `self.SprintHeld` false) (set `self.JumpTime` 0.0)
      (set `self.ActionTime` 0.0) (set `self.Committed` false) (set `self.RegenDelay` 0.0)
      (set `self.Combo` 0) (set `self.Buffered` 0) (set `self.BufferTime` 0.0)
      (`CharacterMovementComponent.StopMovementImmediately` (`self.CharacterMovement`))
      (`self.K2_SetActorLocation` :`NewLocation` {v('Checkpoint')} :`bTeleport` true)
      (if (`KismetSystemLibrary.IsValid` {v('Enemy')}) (`{E}.ResetEnemy` {v('Enemy')}))'''))
    pr.append(fn('Light',f'''(if {ready(15)}
       (if {v('Bow')}
         (if (> {v('Arrows')} 0) {start(6,1.05,0)})
         (else {start(1,.60,15)}))
       (else (if (and (or (== {v('State')} 1) (== {v('State')} 2)) (<= (- {v('ActionDuration')} {v('ActionTime')}) 0.12))
         (set `self.Buffered` 1) (set `self.BufferTime` 0.12))))'''))
    pr.append(fn('Heavy',f'''(if (and {ready(28)} (not {v('Bow')})) {start(2,1.1,28)})'''))
    pr.append(fn('Dodge',f'''(if {ready(20)}
      (set `self.DodgeDirection` (`self.GetLastMovementInputVector`))
      (if (< (`KismetMathLibrary.VSize` {v('DodgeDirection')}) 0.1) (set `self.DodgeDirection` (`self.GetActorForwardVector`)))
      {start(3,.60,20)}
      {sphere(at(),55,CYAN,.35)})'''))
    pr.append(fn('Heal',f'''(if (and {ready()} (< {v('Health')} 100.0) (> {v('Heals')} 0)) {start(4,1.2)})'''))
    pr.append(fn('SwitchWeapon',f'''(if {ready()} {start(5,.45)})'''))
    pr.append(fn('TryJump',f'''(if (and {ready(15)} (`self.CanJump`))
      (set `self.Stamina` (- {v('Stamina')} 15.0)) (set `self.RegenDelay` 1.05)
      (set `self.JumpTime` 0.0) (`self.Jump`))'''))
    pr.append(event('EnhancedInput|/Game/Input/Actions/IA_Jump','(:`Started` (`self.TryJump`)) (:`Completed` (`self.StopJumping`))'))
    en=v('Enemy'); eh=f'(`{E}.Health` {en})'; es=f'(`{E}.Stagger` {en})'
    pr.append(fn('Interact',f'''(if (== {v('State')} 8) (`self.ResetAtCheckpoint`)
      (else (if {ready()}
        (if (and (`KismetSystemLibrary.IsValid` {en}) (< (`self.GetDistanceTo` {en}) 260.0) (not (`{E}.Sealed` {en})))
          (if (<= {eh} 0.0)
            {start(10,1.2)}
            (else (if (> {es} 0.0) {start(9,.9)}))))
        (if (< (`KismetMathLibrary.Vector_Distance` {at()} {v('Checkpoint')}) 250.0) (`self.ResetAtCheckpoint`)))))'''))
    # Damage is committed once and tested in a facing cone + unobstructed line to the target.
    pr.append(fn('CommitAttack',f'''(if (and (`KismetSystemLibrary.IsValid` {en}) (< (`self.GetDistanceTo` {en}) Reach) (> {eh} 0.0))
      (if (> (`KismetMathLibrary.Dot_VectorVector` (`self.GetActorForwardVector`) (`KismetMathLibrary.GetDirectionUnitVector` {at()} {at(en)})) 0.25)
        (bind (hit success) (`KismetSystemLibrary.LineTraceSingle` :`Start` {at()} :`End` {at(en)} :`TraceChannel` "TraceTypeQuery1" :`ActorsToIgnore` (`|MakeArray` self) :`bIgnoreSelf` true :`DrawDebugType` "ForDuration" :`DrawTime` 0.3))
        (bind (blocking penetration time distance location impact normal impactnormal physmat actor) (`GameplayStatics.BreakHitResult` hit))
        (if (== actor {en}) (`{E}.TakeCombatHit` {en} Damage Posture))))''',pfunc['CommitAttack']))
    # Guard only covers a 140 degree frontal cone; breaking guard is a real action lock.
    pr.append(event('self.ReceiveAnyDamage','(`self.ReceiveCombatDamage` Damage DamageCauser)','(params (Damage) (DamageType) (InstigatedBy) (DamageCauser))'))
    pr.append(fn('ReceiveCombatDamage',f'''(if (and (!= {v('State')} 8) (not (and (== {v('State')} 3) (>= {v('ActionTime')} 0.05) (< {v('ActionTime')} 0.35))))
      (if (and (== (`{E}.Pattern` {en}) 2) (`CharacterMovementComponent.IsFalling` (`self.CharacterMovement`)) (>= {v('JumpTime')} 0.10) (<= {v('JumpTime')} 0.35))
        {note('Jump avoided low sweep')}
        (else
          (set `self.LastDamage` Damage)
          (set `self.Blocked` false)
          (if (and {v('Guard')} (== {v('State')} 0) (> (`KismetMathLibrary.Dot_VectorVector` (`self.GetActorForwardVector`) (`KismetMathLibrary.GetDirectionUnitVector` {at()} {at('Causer')})) 0.342))
            (set `self.Blocked` true)
            (set `self.Stamina` (`KismetMathLibrary.FMax` 0.0 (- {v('Stamina')} (* Damage 1.25))))
            (set `self.LastDamage` (* Damage 0.45))
            (set `self.RegenDelay` 0.75)
            (if (<= {v('Stamina')} 0.0) {start(7,.9)}))
          (set `self.Health` (`KismetMathLibrary.FMax` 0.0 (- {v('Health')} {v('LastDamage')})))
          (if (not {v('Blocked')})
            (if (!= {v('State')} 7) {start(7,.35)}))
          (if (<= {v('Health')} 0.0)
            (set `self.State` 8) (set `self.Guard` false)
            {note('YOU DIED - E: retry at Jangseung (full reset)')}))))''',pfunc['ReceiveCombatDamage']))
    # Tick is split into a function to make the exact same state machine callable by smoke tests.
    pr.append(event('self.ReceiveTick','(`self.CombatTick` DeltaSeconds)','(params (DeltaSeconds))'))
    enemypos=at(en)
    tick=f'''
      (set `self.ActionTime` (+ {v('ActionTime')} Dt))
      (set `self.RegenDelay` (- {v('RegenDelay')} Dt))
      (set `self.BufferTime` (- {v('BufferTime')} Dt))
      (if (`CharacterMovementComponent.IsFalling` (`self.CharacterMovement`))
        (set `self.JumpTime` (+ {v('JumpTime')} Dt)) (else (set `self.JumpTime` 0.0)))
      (if (<= {v('BufferTime')} 0.0) (set `self.Buffered` 0))
      (if (and (!= {v('State')} 8) (<= {v('RegenDelay')} 0.0))
        (set `self.Stamina` (`KismetMathLibrary.FMin` 100.0 (+ {v('Stamina')} (* Dt (select bool {v('Guard')} :`false` 25.0 :`true` 10.0))))))
      (set `CharacterMovementComponent.MaxWalkSpeed` (`self.CharacterMovement`) (select int {v('State')} :`0` (select bool {v('Guard')} :`false` 450.0 :`true` 200.0) :`1` 100.0 :`2` 80.0 :`3` 0.0 :`4` 200.0 :`5` 200.0 :`6` 150.0 :`7` 0.0 :`8` 0.0 :`9` 0.0 :`10` 0.0))
      (set `CharacterMovementComponent.bOrientRotationToMovement` (`self.CharacterMovement`) (not {v('Locked')}))
      (if (and {v('SprintHeld')} (== {v('State')} 0) (not {v('Guard')}) (not {v('Bow')}) (> {v('Stamina')} 0.0) (> (`KismetMathLibrary.VSize` (`self.GetVelocity`)) 10.0))
        (set `CharacterMovementComponent.MaxWalkSpeed` (`self.CharacterMovement`) 650.0)
        (set `self.Stamina` (`KismetMathLibrary.FMax` 0.0 (- {v('Stamina')} (* 12.0 Dt))))
        (set `self.RegenDelay` 0.75))
      (if (and {v('Locked')} (`KismetSystemLibrary.IsValid` {en}))
        (if (or (> (`self.GetDistanceTo` {en}) 2200.0) (`{E}.Sealed` {en}))
          (set `self.Locked` false)
          (else
            (`Controller.SetControlRotation` (`self.GetController`) (`KismetMathLibrary.FindLookAtRotation` (+ {at()} (0.0 0.0 120.0)) {enemypos}))
            (`self.K2_SetActorRotation` :`NewRotation` (`KismetMathLibrary.MakeRotator` 0.0 0.0 (.yaw (`self.GetControlRotation`)))))))
      (if (== {v('State')} 3)
        (`self.K2_SetActorLocation` :`NewLocation` (+ {at()} (* {v('DodgeDirection')} (* 500.0 Dt))) :`bSweep` true))
      (if (not {v('Committed')})
        (if (and (== {v('State')} 1) (>= {v('ActionTime')} 0.18))
          (set `self.Committed` true) (`self.CommitAttack` 25.0 12.0 220.0) {sphere(at(),220,WHITE,.1)})
        (if (and (== {v('State')} 2) (>= {v('ActionTime')} 0.42))
          (set `self.Committed` true) (`self.CommitAttack` 45.0 28.0 260.0) {sphere(at(),260,YELLOW,.14)})
        (if (and (== {v('State')} 4) (>= {v('ActionTime')} 0.8))
          (set `self.Committed` true) (set `self.Heals` (- {v('Heals')} 1))
          (set `self.Health` (`KismetMathLibrary.FMin` 100.0 (+ {v('Health')} 40.0))) {sphere(at(),70,GREEN,.4)})
        (if (and (== {v('State')} 5) (>= {v('ActionTime')} 0.3))
          (set `self.Committed` true) (set `self.Bow` (not {v('Bow')})))
        (if (and (== {v('State')} 6) (>= {v('ActionTime')} 0.7))
          (set `self.Committed` true)
          (if (and (> {v('Arrows')} 0) (>= {v('Stamina')} 12.0))
            (set `self.Arrows` (- {v('Arrows')} 1)) (set `self.Stamina` (- {v('Stamina')} 12.0))
            (set `self.RegenDelay` 1.10) (`self.CommitAttack` 20.0 8.0 1800.0)))
        (if (and (== {v('State')} 9) (>= {v('ActionTime')} 0.45))
          (set `self.Committed` true)
          (if (and (< (`self.GetDistanceTo` {en}) 260.0) (> {es} 0.0))
            (`{E}.TakeCombatHit` {en} 144.0 0.0)
            (set `{E}.Stagger` {en} 0.0) {sphere(enemypos,140,CYAN,.4)}))
        (if (and (== {v('State')} 10) (>= {v('ActionTime')} 1.2))
          (set `self.Committed` true)
          (if (and (< (`self.GetDistanceTo` {en}) 260.0) (<= {eh} 0.0))
            (set `{E}.Sealed` {en} true)
            (`Actor.SetActorHiddenInGame` {en} true) (`Actor.SetActorEnableCollision` {en} false)
            {note('BRUSH SEAL COMPLETE - return to Jangseung / E to reset')})))
      (if (and (> {v('State')} 0) (!= {v('State')} 8) (>= {v('ActionTime')} {v('ActionDuration')}))
        (set `self.State` 0)
        (if (== {v('Buffered')} 1) (set `self.Buffered` 0) (`self.Light`)))
    '''
    pr.append(fn('CombatTick',tick,pfunc['CombatTick']))
    for key,method in [('LeftMouseButton','Light'),('R','Heavy'),('LeftAlt','Dodge'),('F','Heal'),('Q','SwitchWeapon'),('E','Interact')]:
        pr.append(event('Key|'+key,f'(:`Pressed` (`self.{method}`))'))
    pr.append(event('Key|RightMouseButton',f'''(:`Pressed` (if (and (== {v('State')} 0) (not {v('Bow')})) (set `self.Guard` true)))
      (:`Released` (set `self.Guard` false))'''))
    pr.append(event('Key|LeftShift','(:`Pressed` (set `self.SprintHeld` true)) (:`Released` (set `self.SprintHeld` false))'))
    pr.append(event('Key|Tab',f'''(:`Pressed` (if (and (`KismetSystemLibrary.IsValid` {en}) (< (`self.GetDistanceTo` {en}) 1500.0)) (set `self.Locked` (not {v('Locked')}))))'''))
    # Override template movement to respect dead/action states; camera input pauses while locked.
    pr.append(fn('Move',f'''(if (!= {v('State')} 8)
      (`self.AddMovementInput` (`KismetMathLibrary.GetRightVector` (`KismetMathLibrary.MakeRotator` 0.0 0.0 (.yaw (`self.GetControlRotation`)))) `X Axis`)
      (`self.AddMovementInput` (`KismetMathLibrary.GetForwardVector` (`KismetMathLibrary.MakeRotator` 0.0 0.0 (.yaw (`self.GetControlRotation`)))) `Y Axis`))'''))
    pr.append(fn('Aim',f'''(if (not {v('Locked')}) (`self.AddControllerYawInput` `X Axis`) (`self.AddControllerPitchInput` `Y Axis`))'''))
    write(player,'\n\n'.join(pr)); compile(player)
    # Canvas HUD keeps the prototype dependency-free and visible in Play.
    var(hud,'Player',P+' Object Reference')
    ui=[event('self.ReceiveBeginPlay',f'''(bind typed (cast `{P}` (`GameplayStatics.GetPlayerCharacter` 0))) (set `self.Player` typed)''')]
    def pv(n): return f'(`{P}.{n}` (`self.Player`))'
    def txt(text,y,color=WHITE): return f'(`self.DrawText` :`Text` {text} :`TextColor` {color} :`ScreenX` 25.0 :`ScreenY` {float(y)} :`Scale` 1.2)'
    def label(prefix,value): return f'(`KismetStringLibrary.BuildString_Double` :`AppendTo` "{prefix}" :`InDouble` {value})'
    lines=[txt('"COMBAT PROTOTYPE / draft tuning"',20),txt(label('HP  ',pv('Health')),52,GREEN),txt(label('STAMINA  ',pv('Stamina')),78,GREEN),txt(label('HEALS  ',pv('Heals')),104),txt(label('ARROWS  ',pv('Arrows')),130),txt(label('ACTION  ',pv('State')),156),txt(f'(select bool {pv("Bow")} :`false` "SWORD" :`true` "BOW (prototype test grant)")',182,CYAN),txt('"WASD Move / Shift Sprint / Mouse Camera / Space Jump / Tab Lock"',220),txt('"LMB Light or Shoot / R Heavy / RMB Guard / LeftAlt Dodge"',246),txt('"F Heal / Q Sword-Bow / E Riposte, Brush Seal, Jangseung, Retry"',272),txt('"Orange = windup | Red = hit | Cyan = posture break / seal ready"',298,YELLOW),txt(label('ENEMY HP  ',f'(`{E}.Health` (`{P}.Enemy` (`self.Player`)))'),338,RED),txt(label('ENEMY POSTURE  ',f'(`{E}.Posture` (`{P}.Enemy` (`self.Player`)))'),364,YELLOW),txt(f'(select bool (== {pv("State")} 8) :`false` "" :`true` "YOU DIED - Press E to retry")',408,RED)]
    ui.append(event('self.ReceiveDrawHUD','\n'.join(lines),'(params (SizeX) (SizeY))'))
    write(hud,'\n\n'.join(ui)); compile(hud)
    gcd=B.get_default_object(gm)
    gcd.set_editor_property('default_pawn_class',player.generated_class())
    gcd.set_editor_property('player_controller_class',u.load_asset('/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController').generated_class())
    gcd.set_editor_property('hud_class',hud.generated_class())
    compile(gm)
    u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world().get_world_settings().set_editor_property('default_game_mode',gm.generated_class())
    # Whitebox arena with physical walls so dodge/line-of-sight can be checked.
    def cube(name,loc,scale):
        a=ES.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*loc))
        a.set_actor_label(name)
        a.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
        a.set_actor_scale3d(u.Vector(*scale))
        return a
    cube('Arena_Floor',(0,0,-30),(40,40,.5))
    for name,loc,scale in [('North',(0,2000,150),(40,.3,3)),('South',(0,-2000,150),(40,.3,3)),('East',(2000,0,150),(.3,40,3)),('West',(-2000,0,150),(.3,40,3)),('LOS_Test_Pillar',(250,350,150),(1.5,1.5,3))]: cube(name,loc,scale)
    shrine=cube('Jangseung_Checkpoint',(-750,-200,100),(.5,.5,2))
    startActor=ES.spawn_actor_from_class(u.PlayerStart,u.Vector(-650,0,100),u.Rotator(0,0,0))
    startActor.set_actor_label('PlayerStart_Jangseung')
    enemyActor=ES.spawn_actor_from_class(enemy.generated_class(),u.Vector(400,0,90))
    enemyActor.set_actor_label('Dog_TrainingBoss_1200HP')
    sun=ES.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,700),u.Rotator(-45,-35,0))
    sun.light_component.set_editor_property('intensity',4.)
    ES.spawn_actor_from_class(u.SkyLight,u.Vector(0,0,600))
    text=ES.spawn_actor_from_class(u.TextRenderActor,u.Vector(-900,-200,230),u.Rotator(0,0,0))
    text.text_render.set_text('JANGSEUNG\nE: REST / RESET')
    text.text_render.set_editor_property('world_size',28.)
    assert LS.save_current_level()
    for bp in [player,enemy,hud,gm]: compile(bp)
    AS.save_directory('/Game/Prototype',only_if_is_dirty=False,recursive=True)
    (OUT/'build-result.json').write_text(json.dumps({'ok':True,'map':'/Game/Prototype/L_CombatPrototype','blueprints':[P,E,H,G]},indent=2),encoding='utf8')

if __name__ == '__main__':
    try:
        (OUT/'build-error.txt').unlink(missing_ok=True)
        (OUT/'build-result.json').unlink(missing_ok=True)
        build()
    except Exception:
        (OUT/'build-error.txt').write_text(traceback.format_exc(),encoding='utf8')
        raise
