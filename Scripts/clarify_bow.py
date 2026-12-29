import sys,pathlib,unreal as u
root=pathlib.Path(u.Paths.project_dir());sys.path.insert(0,str(root/'Scripts'))
import upgrade_combat as c
from build_prototype import AS,B,P,write,compile,v
for name in ['Wood','Steel']:c.M[name]=u.load_asset(c.FOLDER+'/M_'+name)
bow=u.load_asset(c.FOLDER+'/BP_Gakgung_Sample')
c.shape(bow,'NockedShaft','Cube',(10,0,0),(.8,.012,.012),'Wood')
c.shape(bow,'NockedArrowhead','Cone',(56,0,0),(.035,.035,.14),'Steel',u.Rotator(pitch=90))
draw=c.read(bow,'SetDrawAmount')
for name,x in [('NockedShaft',10.),('NockedArrowhead',56.)]:
    draw=c.append_body(draw,f'''(`SceneComponent.SetVisibility` (`self.{name}`) (> Amount 0.0) false)
      (`SceneComponent.K2_SetRelativeLocation` :`self` (`self.{name}`) :`NewLocation` (`KismetMathLibrary.MakeVector` (- {x} (* 28.0 Amount)) 0.0 0.0))''')
write(bow,draw);compile(bow)
player=u.load_asset(P)
visual=c.read(player,'UpdateVisuals')
visual=c.append_body(visual,f'''(if {v('Bow')}
      (`SceneComponent.K2_SetWorldRotation` :`self` {v('BowHeld')} :`NewRotation` (`self.K2_GetActorRotation`)))''')
write(player,visual);compile(player)
AS.save_directory('/Game/Prototype',only_if_is_dirty=False,recursive=True)
