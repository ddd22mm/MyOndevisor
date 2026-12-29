import unreal as u,pathlib,traceback
out=pathlib.Path(u.Paths.project_dir())/'Saved'/'CombatCapabilities.txt'
with out.open('w',encoding='utf8') as f:
 def emit(x):f.write(str(x)+'\n');f.flush()
 a=u.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01')
 emit(a);emit(a.controller);emit(dir(a.controller))
 emit(u.AnimationLibrary.get_bone_pose_for_time.__doc__)
 emit(u.ActorToolset.add_component.__doc__)
 emit(u.ActorToolset.get_components.__doc__)
 p=u.load_asset('/Game/Prototype/BP_Player')
 emit(u.ActorToolset.get_components(u.BlueprintToolset.get_default_object(p)))
 for bone in ['upperarm_r','lowerarm_r','hand_r','upperarm_l','lowerarm_l','hand_l','spine_03','root']:
  emit((bone,u.AnimationLibrary.get_bone_pose_for_time(a,bone,0.,False)))
 d=u.get_default_object(u.BlueprintDslToolset)
 for node in ['SkeletalMeshComponent.PlayAnimation','SkeletalMeshComponent.SetAnimationMode','SkeletalMeshComponent.Stop','SceneComponent.K2_AttachToComponent','SceneComponent.K2_SetRelativeRotation','SceneComponent.SetVisibility','TextRenderComponent.SetText','SkeletalMeshComponent.GetSocketTransform','AnimInstance.PlaySlotAnimationAsDynamicMontage']:
  try:emit(d.call_method('Schema',(p.get_path_name(),node)))
  except Exception as e:emit(e)
