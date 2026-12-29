"""Author readable combat visuals and the sheet's Mask_Imae regular enemy."""
import sys,pathlib,unreal as u,math,json,traceback,re
ROOT=pathlib.Path(u.Paths.project_dir());sys.path.insert(0,str(ROOT/'Scripts'))
from build_prototype import B,D,AS,ES,LS,P,E,H,G,var,func,write,compile,fn,event,v,at,start,ready,WHITE,RED,GREEN,YELLOW,CYAN
A=u.ActorToolset
OUT=ROOT/'Saved'/'CombatUpgrade';OUT.mkdir(exist_ok=True)
FOLDER='/Game/Prototype/Visuals'
AN='/Game/Characters/Mannequins/Anims'
IDLE=AN+'/Unarmed/MM_Idle'
WALK=AN+'/Unarmed/Walk/MF_Unarmed_Walk_Fwd'
ATTACKS=[AN+'/Unarmed/Attack/MM_Attack_0'+str(i) for i in [1,2,3]]
HEAVY=AN+'/Unarmed/Attack/MM_ChargedAttack'
HIT=AN+'/Rifle/HitReact/MM_HitReact_Front_Lgt_01'
DEATH=AN+'/Death/MM_Death_Front_01'
RIFLE=AN+'/Rifle/MF_Rifle_Idle_ADS'
def read(bp,scope=''):return D.call_method('Read',(bp.get_path_name(),scope,False)).dsl
def comp(owner,typ,name):
    # Reuse authored components on a repeated upgrade.
    if isinstance(owner,u.Blueprint):
        lib=u.SubobjectDataBlueprintFunctionLibrary
        for h in u.get_engine_subsystem(u.SubobjectDataSubsystem).k2_gather_subobject_data_for_blueprint(owner):
            data=lib.get_data(h)
            if str(lib.get_variable_name(data))==name:return lib.get_object(data)
    return A.add_component(owner,typ,name)
def material(name,color,metal=0.,emission=0.):
    path=FOLDER+'/'+name
    if AS.does_asset_exist(path):return u.load_asset(path)
    m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,FOLDER,u.Material,u.MaterialFactoryNew())
    e=u.MaterialEditingLibrary.create_material_expression(m,u.MaterialExpressionConstant3Vector)
    e.set_editor_property('constant',u.LinearColor(*color,1))
    u.MaterialEditingLibrary.connect_material_property(e,'',u.MaterialProperty.MP_BASE_COLOR)
    if emission:u.MaterialEditingLibrary.connect_material_property(e,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    for prop,value in [(u.MaterialProperty.MP_ROUGHNESS,.45),(u.MaterialProperty.MP_METALLIC,metal)]:
        k=u.MaterialEditingLibrary.create_material_expression(m,u.MaterialExpressionConstant)
        k.set_editor_property('r',value);u.MaterialEditingLibrary.connect_material_property(k,'',prop)
    # The interactive editor compiles the authored material on first render.
    AS.save_loaded_asset(m);return m
M={}
def shape(parent,name,kind,loc,scale,mat,rotation=None):
    c=comp(parent,u.StaticMeshComponent,name)
    c.set_static_mesh(u.load_asset('/Engine/BasicShapes/'+kind))
    c.set_editor_property('relative_location',u.Vector(*loc));c.set_editor_property('relative_scale3d',u.Vector(*scale))
    if rotation:c.set_editor_property('relative_rotation',rotation)
    c.set_material(0,M[mat]);c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return c
def segment(parent,name,a,b,r,mat):
    mid=tuple((a[i]+b[i])/2 for i in range(3));delta=u.Vector(*(b[i]-a[i] for i in range(3)))
    rotation=u.MathLibrary.make_rot_from_z(delta)
    return shape(parent,name,'Cylinder',mid,(r/50,r/50,delta.length()/100),mat,rotation)
def model(name):
    p=FOLDER+'/'+name
    if AS.does_asset_exist(p):return u.load_asset(p),None
    bp=B.create(FOLDER,name,u.Actor)
    root=comp(bp,u.SceneComponent,'ModelRoot');return bp,root
def make_models():
    sword,r=model('BP_Hwando_Sample')
    if r:
        shape(r,'SteelBlade','Cube',(51,0,0),(.92,.055,.025),'Steel')
        shape(r,'BladeTip','Cone',(103,0,0),(.055,.055,.18),'Steel',u.Rotator(pitch=90))
        shape(r,'BrassGuard','Cube',(1,0,0),(.07,.28,.065),'Brass')
        shape(r,'WrappedGrip','Cylinder',(-10,0,0),(.065,.065,.22),'Dark',u.Rotator(pitch=90))
        shape(r,'Pommel','Sphere',(-23,0,0),(.085,.085,.085),'Brass')
        compile(sword)
    bow,r=model('BP_Gakgung_Sample')
    if r:
        points=[]
        for i in range(13):
            z=-60+i*10;points.append((20*(z/60)**2,0,z))
        for i in range(12):segment(r,'BowLimb'+str(i),points[i],points[i+1],2.0,'Wood')
        segment(r,'BowString',points[0],points[-1],.28,'String')
        shape(r,'Grip','Cylinder',(0,0,0),(.06,.06,.18),'Dark')
        compile(bow)
    club,r=model('BP_Imae_Club')
    if r:
        segment(r,'ClubShaft',(-15,0,0),(75,0,0),3.0,'Wood')
        shape(r,'ClubHead','Sphere',(77,0,0),(.25,.17,.17),'Wood')
        compile(club)
    mask,r=model('BP_Imae_Mask')
    if r:
        # Upper face only: deliberately no lower jaw, following the Imae motif.
        shape(r,'JawlessMask','Sphere',(1,0,5),(.10,.25,.23),'Ivory')
        for side in [-1,1]:
            shape(r,'DarkEye'+str(side),'Sphere',(6,side*5.5,8),(.035,.065,.055),'Dark')
            shape(r,'Brow'+str(side),'Cube',(6,side*5.5,13),(.025,.12,.025),'Dark')
        shape(r,'LongNose','Cone',(10,0,5),(.07,.07,.22),'Ivory',u.Rotator(pitch=90))
        compile(mask)
    shrine,r=model('BP_Jangseung_Altar')
    if r:
        shape(r,'StonePlinth','Cylinder',(0,0,8),(2.4,2.4,.16),'Stone')
        shape(r,'CarvedTimber','Cylinder',(0,0,120),(.42,.42,2.4),'Wood')
        shape(r,'Forehead','Cube',(0,0,240),(.52,.57,.18),'Wood')
        for side in [-1,1]:
            shape(r,'Eye'+str(side),'Sphere',(-22,side*11,211),(.06,.12,.11),'Ivory')
            shape(r,'Pupil'+str(side),'Sphere',(-25,side*11,211),(.035,.045,.055),'Dark')
            shape(r,'Eyebrow'+str(side),'Cube',(-22,side*11,226),(.05,.24,.05),'Dark')
        shape(r,'Nose','Cone',(-33,0,200),(.13,.13,.36),'Wood',u.Rotator(pitch=-90))
        shape(r,'GrinningMouth','Cube',(-23,0,180),(.06,.35,.10),'Dark')
        for i in range(5):shape(r,'Tooth'+str(i),'Cube',(-27,-12+i*6,182),(.04,.045,.065),'Ivory')
        segment(r,'SotdaePole',(55,30,0),(55,30,345),3,'Wood')
        shape(r,'BirdBody','Sphere',(55,30,355),(.28,.12,.13),'Dark')
        shape(r,'BirdHead','Sphere',(39,30,361),(.12,.10,.10),'Dark')
        shape(r,'BirdBeak','Cone',(27,30,362),(.045,.045,.14),'Brass',u.Rotator(pitch=-90))
        shape(r,'BrassBrazier','Cylinder',(-90,0,36),(.65,.65,.40),'Brass')
        shape(r,'OrangeFlame','Cone',(-90,0,75),(.35,.35,.7),'Fire')
        for i,col in enumerate(['Red','Blue','Ivory','Brass']):
            shape(r,'Ribbon'+str(i),'Cube',(0,-32+i*18,255),(.06,.13,.7),col,u.Rotator(roll=(i-1.5)*8))
        t=comp(r,u.TextRenderComponent,'ShrineSign')
        t.set_text('JANGSEUNG  /  SAFE REST\n[E] Restore & respawn enemy')
        t.set_editor_property('relative_location',u.Vector(-35,0,305));t.set_editor_property('relative_rotation',u.Rotator(yaw=180))
        t.set_editor_property('world_size',22.);t.set_editor_property('horizontal_alignment',u.HorizTextAligment.EHTA_CENTER)
        t.set_editor_property('text_render_color',u.Color(255,210,90,255))
        light=comp(r,u.PointLightComponent,'BrazierLight');light.set_editor_property('relative_location',u.Vector(-90,0,100))
        light.set_editor_property('intensity',1800.);light.set_editor_property('light_color',u.Color(255,120,30,255))
        compile(shrine)
    return sword,bow,club,mask,shrine
def attach_model(bp,name,model):
    c=comp(bp,u.ChildActorComponent,name);c.set_child_actor_class(model.generated_class())
    c.set_editor_property('absolute_scale',True)
    return c
def play(mesh,anim,rate=1.,loop=False):
    return f'(`SkeletalMeshComponent.PlayAnimation` {mesh} "{anim}" {str(loop).lower()})\n(`SkeletalMeshComponent.SetPlayRate` {mesh} {rate:.6f})'
def attach(child,parent,socket):
    return f'(`SceneComponent.K2_AttachToComponent` {child} {parent} "{socket}" "SnapToTarget" "SnapToTarget" "KeepWorld" false)'
def get_entry(text,head,name):
    marker=f'({head} `{name}`';start=text.index(marker);depth=0;quote=False;escape=False
    for i in range(start,len(text)):
        c=text[i]
        if quote:
            if escape:escape=False
            elif c=='\\':escape=True
            elif c=='"':quote=False
        elif c=='"':quote=True
        elif c=='(':depth+=1
        elif c==')':
            depth-=1
            if depth==0:return text[start:i+1]
    raise ValueError(name)
def append_body(text,body):return text[:text.rfind(')')]+'\n'+body+'\n)'

def upgrade():
    global M
    LS.load_level('/Game/Prototype/L_CombatPrototype')
    for name,color,metal,em in [('Wood',(.22,.075,.025),0,0),('Dark',(.018,.012,.009),0,0),('Steel',(.63,.72,.8),.8,0),('Brass',(.65,.36,.06),.6,0),('Ivory',(.88,.74,.45),0,0),('String',(.9,.86,.7),0,0),('Red',(.38,.025,.018),0,0),('Blue',(.025,.19,.36),0,0),('Stone',(.14,.16,.18),0,0),('Fire',(1,.22,.025),0,1)]:M[name]=material('M_'+name,color,metal,em)
    sword,bow,club,mask,shrine=make_models()
    player=u.load_asset(P);enemy=u.load_asset(E);hud=u.load_asset(H)
    B.get_default_object(enemy).get_component_by_class(u.StaticMeshComponent).set_editor_property('relative_scale3d',u.Vector(1,1,1))
    for n,t in {'VisualState':'int','VisualTime':'float','AttackCount':'int','MobKills':'int'}.items():var(player,n,t)
    for n,t in {'WalkVisual':'bool','HitsLanded':'int','MaxHealth':'float','DisplayNameKo':'String'}.items():var(enemy,n,t)
    for name in ['UpdateVisuals','SetupWeapons']:func(player,name)
    for name in ['SetupVisuals']:func(enemy,name)
    for name,bp in [('SwordHeld',sword),('BowHeld',bow)]:attach_model(player,name,bp)
    visual=comp(enemy,u.SkeletalMeshComponent,'EnemyBody')
    visual.set_skeletal_mesh_asset(u.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple'))
    visual.set_editor_property('relative_location',u.Vector(0,0,-90));visual.set_editor_property('relative_rotation',u.Rotator(yaw=-90))
    # Cancel the legacy root's nonuniform cube scale so the skeletal body stays human sized.
    visual.set_editor_property('absolute_scale',True)
    visual.set_editor_property('relative_scale3d',u.Vector(1,1,1))
    visual.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    visual.set_editor_property('visibility_based_anim_tick_option',u.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
    for i in range(3):visual.set_material(i,M['Red'])
    attach_model(enemy,'ClubHeld',club);attach_model(enemy,'MaskWorn',mask)
    tag=comp(enemy,u.TextRenderComponent,'EnemyName')
    tag.set_text('ENEMY: IMAE MASK\nSlow two-swing combo')
    tag.set_editor_property('relative_location',u.Vector(0,0,145));tag.set_editor_property('absolute_scale',True)
    tag.set_editor_property('world_size',19.);tag.set_editor_property('horizontal_alignment',u.HorizTextAligment.EHTA_CENTER)
    tag.set_editor_property('text_render_color',u.Color(255,80,65,255))
    compile(player);compile(enemy)
    # Player bodies use native sample animations, with a separate temporary bow pose.
    pm=v('Mesh');em=v('EnemyBody');en=v('Enemy')
    ps=[]
    ps.append(fn('SetupWeapons',attach(v('SwordHeld'),pm,'hand_r')+'\n'+attach(v('BowHeld'),pm,'hand_l')+'''
       (`SceneComponent.K2_SetRelativeRotation` :`self` (`self.SwordHeld`) :`NewRotation` (struct :`Yaw` -90.0))
       (`SceneComponent.K2_SetRelativeRotation` :`self` (`self.BowHeld`) :`NewRotation` (struct :`Roll` 90.0))
       (set `self.VisualState` -99)'''))
    baseline=OUT/'PlayerBase.dsl'
    if not baseline.exists():baseline.write_text(read(player),encoding='utf8')
    source=baseline.read_text(encoding='utf8')
    begin=get_entry(source,'event','self.ReceiveBeginPlay')
    ps.append(append_body(begin,'(`self.SetupWeapons`)'))
    reset=get_entry(source,'fn','ResetAtCheckpoint')
    ps.append(append_body(reset,f'''(set `self.VisualState` -99) (set `self.AttackCount` 0)
       (`SkeletalMeshComponent.SetAnimationMode` {pm} "AnimationBlueprint" true)'''))
    light=get_entry(source,'fn','Light')
    light=light.replace('(if (> (`self.Arrows`) 0)', '(if (and (> (`self.Arrows`) 0) (>= (`self.Stamina`) 12.0))')
    ps.append(append_body(light,'''(if (and (or (== (`self.State`) 1) (== (`self.State`) 6)) (< (`self.ActionTime`) 0.001))
      (set `self.AttackCount` (+ (`self.AttackCount`) 1)) (set `self.VisualState` -99) (`self.UpdateVisuals`))'''))
    for action,state in [('Heavy',2),('Dodge',3),('Heal',4)]:
        ps.append(append_body(get_entry(source,'fn',action),f'(if (== {v("State")} {state}) (set `self.VisualState` -99) (`self.UpdateVisuals`))'))
    ps.append(fn('Interact',f'''(if (== {v('State')} 8) (`self.ResetAtCheckpoint`)
      (else (if {ready()}
        (if (and (< (`KismetMathLibrary.Vector_Distance` {at()} {v('Checkpoint')}) 250.0) (or (<= (`{E}.Health` {en}) 0.0) (> (`self.GetDistanceTo` {en}) 700.0)))
          (`self.ResetAtCheckpoint`)
          (else (if (and (> (`{E}.Stagger` {en}) 0.0) (> (`{E}.Health` {en}) 0.0) (< (`self.GetDistanceTo` {en}) 240.0))
            {start(9,.9)}))))))'''))
    # Keep validated resource/state logic; replace boss-specific interactions and hide debug spheres.
    tick=get_entry(source,'fn','CombatTick')
    tick=tick.replace('144.0 0.0','100.0 0.0')
    # No brush seal on regular enemies. The old state 10 is unreachable from Interact.
    tick=re.sub(r'\(`KismetSystemLibrary.DrawDebugSphere`.*?\) :`Duration` [0-9.]+ :`Thickness` 2.0\)','',tick)
    tick=tick.replace('(>= (`self.ActionTime`) 0.18)','(>= (`self.ActionTime`) 0.28)')
    tick=tick.replace('(>= (`self.ActionTime`) 0.42)','(>= (`self.ActionTime`) 0.60)')
    ps.append(append_body(tick,'(`self.UpdateVisuals`)'))
    # A normal Imae has no low sweep; retain physical guard / dodge behavior and actual hit motions.
    receive=get_entry(source,'fn','ReceiveCombatDamage')
    receive=receive.replace('(== (`/Game/Prototype/BP_Enemy.Pattern` (`self.Enemy`)) 2)','false')
    ps.append(append_body(receive,'(`self.UpdateVisuals`)'))
    ps.append(fn('UpdateVisuals',f'''
      (`SceneComponent.SetVisibility` {v('SwordHeld')} (not {v('Bow')}) true)
      (`SceneComponent.SetVisibility` {v('BowHeld')} {v('Bow')} true)
      (bind visualKey (select int {v('State')} :`0` (select bool {v('Guard')} :`false` (select bool {v('Bow')} :`false` 0 :`true` 12) :`true` 11) :`1` 1 :`2` 2 :`3` 3 :`4` 4 :`5` 5 :`6` 6 :`7` 7 :`8` 8 :`9` 9 :`10` 10))
      (if (or (!= {v('VisualState')} visualKey) (< {v('ActionTime')} {v('VisualTime')}))
        (set `self.VisualState` visualKey)
        (if (== visualKey 0) (`SkeletalMeshComponent.SetAnimationMode` {pm} "AnimationBlueprint" true))
        (if (== visualKey 1)
          (if (== (mod {v('AttackCount')} 2) 0) {play(pm,ATTACKS[0],1.65)} (else {play(pm,ATTACKS[1],1.65)})))
        (if (or (== visualKey 2) (== visualKey 9)) {play(pm,HEAVY,.95)})
        (if (== visualKey 7) {play(pm,HIT,1.5)})
        (if (== visualKey 8) {play(pm,DEATH,1.)})
        (if (== visualKey 11) {play(pm,RIFLE,1.,True)})
        (if (or (== visualKey 6) (== visualKey 12)) {play(pm,RIFLE,.9,True)})
        (if (== visualKey 4) {play(pm,AN+'/Pistol/MF_Pistol_Idle_ADS',.8,True)})
        (if (or (== visualKey 3) (== visualKey 5)) {play(pm,IDLE,1.,True)}))
      (set `self.VisualTime` {v('ActionTime')})
      (if (and {v('Bow')} (== {v('State')} 6))
        (`SceneComponent.K2_SetRelativeRotation` :`self` {v('BowHeld')} :`NewRotation` (`KismetMathLibrary.MakeRotator` 90.0 0.0 (* -8.0 (`KismetMathLibrary.Sin` (* {v('ActionTime')} 4.0))))))'''))
    write(player,'\n\n'.join(ps));compile(player)
    # Regular enemy, fixed two-swing combo from the spreadsheet. Readable animation is the telegraph.
    er=[]
    er.append(fn('SetupVisuals',f'''(`SceneComponent.SetVisibility` (`self.StaticMeshComponent`) false false)
      {attach(v('ClubHeld'),em,'hand_r')}
      {attach(v('MaskWorn'),em,'head')}
      (`SceneComponent.K2_SetRelativeRotation` :`self` {v('ClubHeld')} :`NewRotation` (struct :`Yaw` -90.0))
      (`SceneComponent.K2_SetRelativeLocation` :`self` {v('MaskWorn')} :`NewLocation` (0.0 0.0 0.0))
      (`SceneComponent.K2_SetRelativeRotation` :`self` {v('MaskWorn')} :`NewRotation` (struct :`Yaw` 90.0 :`Roll` 90.0))'''))
    er.append(event('self.ReceiveBeginPlay',f'''(set `self.StartLocation` {at()})
      (set `self.Player` (`GameplayStatics.GetPlayerCharacter` 0)) (`self.SetupVisuals`) (`self.ResetEnemy`)'''))
    er.append(fn('ResetEnemy',f'''(set `self.MaxHealth` 100.0) (set `self.Health` 100.0) (set `self.Posture` 0.0)
      (set `self.DisplayNameKo` "이매탈 광대")
      (set `self.PostureDelay` 0.0) (set `self.Stagger` 0.0) (set `self.Phase` 0)
      (set `self.Pattern` 0) (set `self.PhaseTime` 0.0) (set `self.Sealed` false) (set `self.WalkVisual` false)
      (set `self.HitsLanded` 0)
      (`self.SetActorHiddenInGame` false) (`self.SetActorEnableCollision` true)
      (`self.K2_SetActorLocation` :`NewLocation` {v('StartLocation')} :`bTeleport` true)
      {play(em,IDLE,1.,True)}'''))
    er.append(fn('TakeCombatHit',f'''(params (Damage :type Float) (PostureDamage :type Float))
      (if (> {v('Health')} 0.0)
        (set `self.Health` (`KismetMathLibrary.FMax` 0.0 (- {v('Health')} Damage)))
        (set `self.Posture` (+ {v('Posture')} PostureDamage)) (set `self.PostureDelay` 3.0)
        (if (<= {v('Health')} 0.0)
          (set `self.Phase` 5) (set `self.PhaseTime` 0.0) (set `self.Sealed` true)
          (`self.SetActorEnableCollision` false) {play(em,DEATH,1.)}
          (else
            (if (>= {v('Posture')} 100.0) (set `self.Stagger` 2.5) (set `self.Posture` 0.0)
              (set `self.Phase` 4) (set `self.PhaseTime` -2.2) {play(em,HIT,.4)}
              (else (if (or (== {v('Phase')} 0) (== {v('Phase')} 3))
                (set `self.Phase` 4) (set `self.PhaseTime` 0.0) {play(em,HIT,1.5)}))))))'''))
    dist=f'(`self.GetDistanceTo` {v("Player")})'
    facing=f'''(`self.K2_SetActorRotation` :`NewRotation` (`KismetMathLibrary.MakeRotator` 0.0 0.0 (.yaw (`KismetMathLibrary.FindLookAtRotation` {at()} {at(v('Player'))}))))'''
    strike=f'''(if (and (< {dist} 225.0) (> (`KismetMathLibrary.Dot_VectorVector` (`self.GetActorForwardVector`) (`KismetMathLibrary.GetDirectionUnitVector` {at()} {at(v('Player'))})) 0.0))
      (`GameplayStatics.ApplyDamage` :`DamagedActor` {v('Player')} :`BaseDamage` 20.0 :`DamageCauser` self)
      (set `self.HitsLanded` (+ {v('HitsLanded')} 1)))'''
    er.append(fn('EnemyTick',f'''(params (Dt :type Float))
      (if (`KismetSystemLibrary.IsValid` {v('Player')})
        (`SceneComponent.K2_SetWorldRotation` :`self` {v('EnemyName')} :`NewRotation` (`KismetMathLibrary.FindLookAtRotation` (`SceneComponent.K2_GetComponentLocation` {v('EnemyName')}) (`PlayerCameraManager.GetCameraLocation` (`GameplayStatics.GetPlayerCameraManager` 0)))))
      (if (and {v('Enabled')} (`KismetSystemLibrary.IsValid` {v('Player')}))
        (set `self.Stagger` (`KismetMathLibrary.FMax` 0.0 (- {v('Stagger')} Dt)))
        (set `self.PostureDelay` (- {v('PostureDelay')} Dt))
        (if (<= {v('PostureDelay')} 0.0) (set `self.Posture` (`KismetMathLibrary.FMax` 0.0 (- {v('Posture')} (* 10.0 Dt)))))
        (if (and (> {v('Health')} 0.0) (> (`{P}.Health` (cast `{P}` {v('Player')} :!pure true)) 0.0))
          (set `self.PhaseTime` (+ {v('PhaseTime')} Dt))
          (if (== {v('Phase')} 0)
            {facing}
            (if (> {dist} 165.0)
              (if (not {v('WalkVisual')}) {play(em,WALK,1.,True)} (set `self.WalkVisual` true))
              (`self.K2_SetActorLocation` :`NewLocation` (+ {at()} (* (`KismetMathLibrary.GetDirectionUnitVector` {at()} {at(v('Player'))}) (* 160.0 Dt))) :`bSweep` true)
              (else
                (if {v('WalkVisual')} {play(em,IDLE,1.,True)} (set `self.WalkVisual` false))))
            (if (and (< {dist} 215.0) (> {v('PhaseTime')} 0.75))
              (set `self.Phase` 1) (set `self.PhaseTime` 0.0) {play(em,ATTACKS[0],.65)}))
          (if (and (== {v('Phase')} 1) (> {v('PhaseTime')} 0.78))
            {strike} (set `self.Phase` 2) (set `self.PhaseTime` 0.0) {play(em,ATTACKS[1],.65)})
          (if (and (== {v('Phase')} 2) (> {v('PhaseTime')} 0.88))
            {strike} (set `self.Phase` 3) (set `self.PhaseTime` 0.0))
          (if (or (and (== {v('Phase')} 3) (> {v('PhaseTime')} 1.0)) (and (== {v('Phase')} 4) (> {v('PhaseTime')} 0.24)))
            (set `self.Phase` 0) (set `self.PhaseTime` 0.0) (set `self.WalkVisual` false) {play(em,IDLE,1.,True)})))'''))
    # Camera manager is an actor: get its location explicitly for the text's look-at rotation.
    write(enemy,'\n\n'.join(er));compile(enemy)
    B.get_default_object(enemy).set_editor_property('max_health',100.)
    B.get_default_object(enemy).set_editor_property('health',100.)
    # Compact HUD leaves the center of the screen free for character/weapon motion.
    def pv(n):return f'(`{P}.{n}` {v("Player")})'
    def txt(text,x,y,col=WHITE,scale=1.):return f'(`self.DrawText` :`Text` {text} :`TextColor` {col} :`ScreenX` {x} :`ScreenY` {y} :`Scale` {scale})'
    def num(prefix,value):return f'(`KismetStringLibrary.BuildString_Int` :`AppendTo` "{prefix}" :`InInt` (`KismetMathLibrary.FTrunc` {value}))'
    def rect(x,y,w,h,color):return f'(`self.DrawRect` {color} {x} {y} {w} {h})'
    ui=[txt('"SOULLIKE / IMAE DUEL"',24.,18.,YELLOW,1.1),rect(22.,48.,260.,18.,'(struct :`R` 0.04 :`G` 0.04 :`B` 0.04 :`A` 0.8)'),rect(24.,50.,f'(* {pv("Health")} 2.56)',14.,RED),rect(24.,74.,f'(* {pv("Stamina")} 2.56)',10.,GREEN),txt(num('HP ',pv('Health')),290.,48.),txt(num('HEALS  ',pv('Heals')),24.,94.),txt(num('ARROWS  ',pv('Arrows')),145.,94.),txt(f'(select bool {pv("Bow")} :`false` "HWANDO / SWORD" :`true` "GAKGUNG / BOW")',24.,118.,CYAN),txt('"Tab Lock  |  LMB Attack  |  R Heavy  |  RMB Guard"',24.,'(- SizeY 78.0)'),txt('"Alt Dodge  |  F Heal  |  Q Sword-Bow  |  E Jangseung / Retry"',24.,'(- SizeY 54.0)'),txt('"WASD Move  |  Shift Sprint  |  Space Jump"',24.,'(- SizeY 30.0)'),txt('"ENEMY: IMAE MASK  /  Slow two-swing combo"','(- (* SizeX 0.5) 210.0)',20.,RED),rect('(- (* SizeX 0.5) 180.0)',46.,f'(* (`{E}.Health` {pv("Enemy")}) 3.6)',12.,RED),txt(f'(select bool (<= (`{E}.Health` {pv("Enemy")}) 0.0) :`false` "" :`true` "ENEMY DEFEATED - Return to Jangseung [E] to train again")','(- (* SizeX 0.5) 250.0)',88.,YELLOW),txt(f'(select bool (== {pv("State")} 8) :`false` "" :`true` "YOU DIED - [E] Return to Jangseung")','(- (* SizeX 0.5) 175.0)','(* SizeY 0.45)',RED,1.2)]
    ui_text='\n'.join(ui).replace('SizeX','width').replace('SizeY','height')
    ui_text='(bind width (`KismetMathLibrary.Conv_IntToDouble` SizeX))\n(bind height (`KismetMathLibrary.Conv_IntToDouble` SizeY))\n'+ui_text
    write(hud,event('self.ReceiveDrawHUD',ui_text,'(params (SizeX) (SizeY))'));compile(hud)
    # Replace the ambiguous plinth and old signs, keep the physical training arena.
    for actor in ES.get_all_level_actors():
        label=actor.get_actor_label()
        if label in ['Jangseung_Checkpoint','PlayerStart_Jangseung','Dog_TrainingBoss_1200HP'] or isinstance(actor,u.TextRenderActor):ES.destroy_actor(actor)
    for actor in ES.get_all_level_actors():
        if actor.get_class()==enemy.generated_class():ES.destroy_actor(actor)
    altar=ES.spawn_actor_from_class(shrine.generated_class(),u.Vector(-700,-200,0))
    altar.set_actor_label('JANGSEUNG_Sotdae_Brazier_SAFE_REST')
    start_actor=ES.spawn_actor_from_class(u.PlayerStart,u.Vector(-650,0,100),u.Rotator(yaw=0));start_actor.set_actor_label('PlayerStart_Jangseung')
    mob=ES.spawn_actor_from_class(enemy.generated_class(),u.Vector(200,0,90));mob.set_actor_label('ENEMY_Mask_Imae_RegularMob_100HP')
    mob.set_actor_scale3d(u.Vector(1,1,1))
    mob.set_editor_property('max_health',100.);mob.set_editor_property('health',100.)
    # Sky and cool ambient fill make silhouettes, wood, steel and masks readable.
    if not any(isinstance(a,u.SkyAtmosphere) for a in ES.get_all_level_actors()):ES.spawn_actor_from_class(u.SkyAtmosphere,u.Vector(0,0,0))
    for a in ES.get_all_level_actors():
        if isinstance(a,u.SkyLight):a.light_component.set_editor_property('real_time_capture',True)
    assert LS.save_current_level()
    for bp in [player,enemy,hud,sword,bow,club,mask,shrine]:compile(bp)
    AS.save_directory('/Game/Prototype',only_if_is_dirty=False,recursive=True)
    (OUT/'result.json').write_text(json.dumps({'ok':True,'mob':'Mask_Imae','hp':100,'patterns':'slow two-swing combo','source':'Google Sheets 12_일반몹_로스터 row 2; 04_상호작용_거점 row 2','assets':['BP_Hwando_Sample','BP_Gakgung_Sample','BP_Imae_Club','BP_Imae_Mask','BP_Jangseung_Altar']},ensure_ascii=False,indent=2),encoding='utf8')
if __name__=='__main__':
    try:
        (OUT/'error.txt').unlink(missing_ok=True);upgrade()
    except Exception:
        (OUT/'error.txt').write_text(traceback.format_exc(),encoding='utf8');raise
