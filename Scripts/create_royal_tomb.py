"""Author the first-chapter environment; never alter the existing combat maps."""
import unreal as u
import json
from pathlib import Path

ROOT='/Game/RoyalTomb'
LEVEL=ROOT+'/L_RoyalTomb'
assets=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
library=u.EditorAssetLibrary
for folder in [ROOT,ROOT+'/Materials']:
    library.make_directory(folder)

def material_assets():
    path=ROOT+'/Materials/M_RT_Surface'
    master=u.load_asset(path)
    if not master:
        master=assets.create_asset('M_RT_Surface',ROOT+'/Materials',u.Material,u.MaterialFactoryNew())
        master.set_editor_property('two_sided',True)
        def expression(cls,x,y): return edit.create_material_expression(master,cls,x,y)
        world=expression(u.MaterialExpressionWorldPosition,-900,-100)
        noise=expression(u.MaterialExpressionNoise,-680,-100)
        noise.set_editor_property('scale',.012)
        noise.set_editor_property('levels',3)
        noise.set_editor_property('quality',1)
        noise.set_editor_property('output_min',0.)
        noise.set_editor_property('output_max',1.)
        edit.connect_material_expressions(world,'',noise,'Position')
        a=expression(u.MaterialExpressionVectorParameter,-650,-360)
        a.set_editor_property('parameter_name','ColorLow')
        a.set_editor_property('default_value',u.LinearColor(.1,.1,.1,1))
        b=expression(u.MaterialExpressionVectorParameter,-650,-250)
        b.set_editor_property('parameter_name','ColorHigh')
        b.set_editor_property('default_value',u.LinearColor(.25,.25,.25,1))
        mix=expression(u.MaterialExpressionLinearInterpolate,-360,-260)
        edit.connect_material_expressions(a,'',mix,'A')
        edit.connect_material_expressions(b,'',mix,'B')
        edit.connect_material_expressions(noise,'',mix,'Alpha')
        edit.connect_material_property(mix,'',u.MaterialProperty.MP_BASE_COLOR)
        rough=expression(u.MaterialExpressionScalarParameter,-350,50)
        rough.set_editor_property('parameter_name','Roughness')
        rough.set_editor_property('default_value',.9)
        edit.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
        spec=expression(u.MaterialExpressionConstant,-350,145)
        spec.set_editor_property('r',.22)
        edit.connect_material_property(spec,'',u.MaterialProperty.MP_SPECULAR)
        emission=expression(u.MaterialExpressionScalarParameter,-360,260)
        emission.set_editor_property('parameter_name','Emission')
        emission.set_editor_property('default_value',0.)
        mul=expression(u.MaterialExpressionMultiply,-100,100)
        edit.connect_material_expressions(mix,'',mul,'A')
        edit.connect_material_expressions(emission,'',mul,'B')
        edit.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        edit.recompile_material(master)
        library.save_loaded_asset(master)
    # Runtime -game cannot repair editor-only automatic material usage flags.
    master.set_editor_property('used_with_instanced_static_meshes',True)
    edit.recompile_material(master)
    library.save_loaded_asset(master)
    colors={
        'Grass':((.065,.11,.04),(.105,.16,.065),.96,0),
        'Understory':((.07,.10,.025),(.21,.25,.08),.96,0),
        'Stone':((.22,.23,.20),(.32,.33,.29),.91,0),
        'DarkStone':((.10,.12,.11),(.19,.21,.18),.94,0),
        'Wood':((.055,.028,.012),(.17,.095,.035),.88,0),
        'Red':((.18,.027,.018),(.39,.075,.04),.82,0),
        'Green':((.018,.065,.055),(.035,.13,.10),.84,0),
        'Gold':((.34,.21,.07),(.61,.41,.16),.65,0),
        'Roof':((.035,.047,.052),(.10,.12,.13),.88,0),
        'Rock':((.10,.12,.11),(.26,.29,.25),.97,0),
        'Glow':((1,.22,.018),(1,.55,.12),.7,3.5),
        'Water':((.025,.06,.065),(.055,.13,.14),.18,0),
    }
    for name,(low,high,roughness,emission) in colors.items():
        instance=u.load_asset(ROOT+'/Materials/MI_RT_'+name)
        if not instance:
            instance=assets.create_asset('MI_RT_'+name,ROOT+'/Materials',u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
        edit.set_material_instance_parent(instance,master)
        edit.set_material_instance_vector_parameter_value(instance,'ColorLow',u.LinearColor(*low,1))
        edit.set_material_instance_vector_parameter_value(instance,'ColorHigh',u.LinearColor(*high,1))
        edit.set_material_instance_scalar_parameter_value(instance,'Roughness',roughness)
        edit.set_material_instance_scalar_parameter_value(instance,'Emission',emission)
        library.save_loaded_asset(instance)

material_assets()
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
if library.does_asset_exist(LEVEL):
    levels.load_level(LEVEL)
    # Regenerate only objects owned by this authoring tool. Preserve manual additions.
    for actor in actors.get_all_level_actors():
        if actor.actor_has_tag('RTGenerated'):
            actors.destroy_actor(actor)
else:
    levels.new_level(LEVEL)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',u.load_class(None,'/Script/Soullike.SoullikeDemoGameMode'))

def spawn(cls,name,xyz,yaw=0):
    a=actors.spawn_actor_from_class(cls,u.Vector(*xyz),u.Rotator(yaw=yaw))
    a.set_actor_label(name)
    a.set_editor_property('tags',[u.Name('RTGenerated')])
    return a

tomb=spawn(u.load_class(None,'/Script/Soullike.SoullikeRoyalTomb'),'Wangneung | native environment',(0,0,0))
tomb.call_method('RebuildEnvironment',())
def ground(x,y): return tomb.call_method('GroundHeight',(float(x),float(y)))
start=tomb.call_method('CheckpointLocation',(0,))
spawn(u.PlayerStart,'Start | pine approach',(start.x,start.y,start.z))
for i,(x,y) in enumerate([(4850,-760),(5750,950),(18100,1050)]):
    spawn(u.load_class(None,'/Script/Soullike.SoullikeTrainingEnemy'),'Imae | approach '+str(i+1),(x,y,ground(x,y)+100),180)
dog=spawn(u.load_class(None,'/Script/Soullike.SoullikeDogBoss'),'Dog | chamdo guardian',(9650,0,ground(9650,0)+100),180)

sun=spawn(u.DirectionalLight,'Late afternoon | warm sun',(12000,-3000,6000))
sun.set_actor_rotation(u.Rotator(pitch=-32,yaw=40),False)
sun.light_component.set_editor_property('intensity',8.)
sun.light_component.set_editor_property('light_color',u.Color(255,221,177,255))
sun.light_component.set_editor_property('atmosphere_sun_light',True)
sun.light_component.set_editor_property('light_source_angle',2.0)
sky=spawn(u.SkyLight,'Cool sky fill',(12000,0,5000))
sky.light_component.set_editor_property('intensity',.95)
sky.light_component.set_editor_property('real_time_capture',True)
spawn(u.SkyAtmosphere,'Sky atmosphere',(0,0,-5000))
fog=spawn(u.ExponentialHeightFog,'Blue green distance haze',(15000,0,0))
fc=fog.get_component_by_class(u.ExponentialHeightFogComponent)
fc.set_editor_property('fog_density',.012)
fc.set_editor_property('fog_height_falloff',.10)
fc.set_editor_property('fog_inscattering_luminance',u.LinearColor(.24,.30,.32,1))
fc.set_editor_property('start_distance',1800.)
fc.set_editor_property('enable_volumetric_fog',True)
post=spawn(u.PostProcessVolume,'Wangneung | exposure and palette',(0,0,0))
post.set_editor_property('unbound',True)
settings=post.get_editor_property('settings')
settings.set_editor_property('override_auto_exposure_min_brightness',True)
settings.set_editor_property('override_auto_exposure_max_brightness',True)
settings.set_editor_property('auto_exposure_min_brightness',0.)
settings.set_editor_property('auto_exposure_max_brightness',3.)
settings.set_editor_property('override_auto_exposure_bias',True)
settings.set_editor_property('auto_exposure_bias',.65)
settings.set_editor_property('override_vignette_intensity',True)
settings.set_editor_property('vignette_intensity',.24)
settings.set_editor_property('override_motion_blur_amount',True)
settings.set_editor_property('motion_blur_amount',0.)
post.set_editor_property('settings',settings)

# Small point lights at the three altar bowls are visual only.
for i,(x,y) in enumerate([(250,-650),(6800,-1000),(16600,-950)]):
    light=spawn(u.PointLight,'Jangseung ember '+str(i+1),(x-150,y,ground(x,y)+110))
    light.point_light_component.set_editor_property('intensity',600.)
    light.point_light_component.set_editor_property('attenuation_radius',550.)
    light.point_light_component.set_editor_property('light_color',u.Color(255,145,65,255))
    light.point_light_component.set_editor_property('cast_shadows',False)

levels.save_current_level()
result={'map':LEVEL,'game_mode':world.get_world_settings().get_editor_property('default_game_mode').get_path_name(),
        'pines':tomb.get_editor_property('TreeCount'),'stone_instances':tomb.get_editor_property('StoneInstanceCount'),
        'actors':len(actors.get_all_level_actors()),'sheep_encounter_implemented':False,
        'original_maps_preserved':all(library.does_asset_exist(p) for p in ['/Game/CppDemo/L_CPPDemo','/Game/Prototype/L_CombatPrototype'])}
out=Path(u.Paths.project_saved_dir())/'RoyalTomb'/'Creation.json'
out.parent.mkdir(parents=True,exist_ok=True)
out.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('ROYAL_TOMB_CREATED '+str(result))
