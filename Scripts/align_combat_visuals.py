import sys,pathlib,unreal as u
root=pathlib.Path(u.Paths.project_dir());sys.path.insert(0,str(root/'Scripts'))
import upgrade_combat as c
from build_prototype import B,AS,D,E,compile,write,v
enemy=u.load_asset(E)
baseline=root/'Saved'/'CombatUpgrade'/'EnemyVisualBase.dsl'
if not baseline.exists():baseline.write_text(c.read(enemy,'EnemyTick'),encoding='utf8')
body=baseline.read_text(encoding='utf8')
lines=f'''(`SceneComponent.K2_SetWorldLocation` :`self` {v('MaskWorn')} :`NewLocation` (+ (`SceneComponent.GetSocketLocation` {v('EnemyBody')} "head") (* (`self.GetActorForwardVector`) 5.0) (0.0 0.0 5.0)))
(`SceneComponent.K2_SetWorldRotation` :`self` {v('MaskWorn')} :`NewRotation` (`self.K2_GetActorRotation`))'''
# These authored models face +X. Keep the mask on the actual head rather than the mannequin bone's unusual axes.
write(enemy,c.append_body(body,lines));compile(enemy)
shrine=u.load_asset(c.FOLDER+'/BP_Jangseung_Altar')
sign=c.comp(shrine,u.TextRenderComponent,'LowerRestSign')
sign.set_text('JANGSEUNG\n[E] REST & REFILL')
sign.set_editor_property('relative_location',u.Vector(-65,0,130))
sign.set_editor_property('relative_rotation',u.Rotator(yaw=180))
sign.set_editor_property('world_size',21.)
sign.set_editor_property('horizontal_alignment',u.HorizTextAligment.EHTA_CENTER)
sign.set_editor_property('text_render_color',u.Color(255,220,120,255))
compile(shrine)
AS.save_directory('/Game/Prototype',only_if_is_dirty=False,recursive=True)
