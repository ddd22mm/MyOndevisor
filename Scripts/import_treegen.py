"""Pinned TreeGen import/verification. Does not edit maps or character assets."""
import unreal as u
import pathlib, json, sys, hashlib, traceback
project = pathlib.Path(u.Paths.project_dir()).resolve()
cache = project/'Saved'/'TreeGenImport'
report = {'ok':False,'items':[],'imported':0,'reused':0,'error':None}
mode = sys.argv[1] if len(sys.argv)>1 else 'import'
try:
    config = json.loads((project/'Tools'/'TreeGenPipeline.json').read_text(encoding='utf-8-sig'))
    manifest = json.loads((cache/'generated-manifest.json').read_text(encoding='utf-8'))
    if manifest['commit'] != config['commit']: raise RuntimeError('Generated/source version mismatch')
    source_root=pathlib.Path(manifest['source'])
    selection=json.loads((source_root/'selection.json').read_text(encoding='utf-8-sig'))
    selected={item['slug']:item for item in selection['items']}
    if set(selected)!=set(item['slug'] for item in manifest['items']): raise RuntimeError('Selection changed; export the current recipes first')
    if mode not in ('import','verify'): raise RuntimeError('Invalid pipeline mode')
    library = u.EditorAssetLibrary
    meshes, heights = {}, {}
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for item in manifest['items']:
        current_recipe=source_root/selected[item['slug']]['recipe']
        if hashlib.sha256(current_recipe.read_bytes()).hexdigest()!=item['sourceSha256']: raise RuntimeError('Recipe changed; export before import/verify: '+item['slug'])
        source = pathlib.Path(item['output'])
        if hashlib.sha256(source.read_bytes()).hexdigest() != item['outputSha256']: raise RuntimeError('Generated pack changed: '+item['slug'])
        path = item['assetPath']
        reused = library.does_asset_exist(path)
        if not reused:
            if mode=='verify': raise RuntimeError('Missing generated mesh: '+path)
            task = u.AssetImportTask()
            task.set_editor_property('filename',str(source))
            task.set_editor_property('destination_path',path.rsplit('/',1)[0])
            task.set_editor_property('destination_name',path.rsplit('/',1)[1])
            task.set_editor_property('automated',True)
            task.set_editor_property('replace_existing',False)
            task.set_editor_property('save',True)
            task.set_editor_property('factory',u.TreeGenFactory())
            u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh = library.load_asset(path)
        if not isinstance(mesh,u.StaticMesh): raise RuntimeError('Factory did not produce Static Mesh: '+path)
        if mode=='import' and not reused: library.save_directory(path.rsplit('/',1)[0],only_if_is_dirty=True,recursive=True)
        lods = editor.get_lod_count(mesh)
        vertices = [editor.get_number_verts(mesh,i) for i in range(lods)]
        materials = mesh.get_editor_property('static_materials')
        if lods != config['lod']['count'] or not all(n>0 for n in vertices) or len(materials)<2: raise RuntimeError('Incomplete mesh/LOD/materials: '+path)
        for slot in materials:
            if slot.get_editor_property('material_interface') is None: raise RuntimeError('Missing generated material: '+path)
        meshes[item['slug']] = mesh
        heights[item['slug']] = item['nativeHeightCm']
        report['reused' if reused else 'imported'] += 1
        report['items'].append({'slug':item['slug'],'asset':path,'lods':lods,'vertices':vertices,'sourceSha256':item['sourceSha256'],'fingerprint':item['fingerprint']})
    catalog_path = config['contentRoot']+'/'+config['catalogName']
    catalog = library.load_asset(catalog_path) if library.does_asset_exist(catalog_path) else None
    if mode=='import':
        if catalog is None:
            factory=u.DataAssetFactory()
            factory.set_editor_property('data_asset_class',u.load_class(None,'/Script/Soullike.SoullikeTreeCatalog'))
            catalog=u.AssetToolsHelpers.get_asset_tools().create_asset(config['catalogName'],config['contentRoot'],None,factory)
        if catalog.get_class().get_path_name() != '/Script/Soullike.SoullikeTreeCatalog': raise RuntimeError('Catalog path is occupied by another asset type')
        catalog.set_editor_property('Meshes',meshes)
        catalog.set_editor_property('NativeHeightsCm',heights)
        catalog.set_editor_property('SourceCommit',manifest['commit'])
        library.save_loaded_asset(catalog)
        wind_path='/Game/TreeGen/MPC_TreeGen'
        if library.does_asset_exist(wind_path): library.save_loaded_asset(library.load_asset(wind_path))
    if catalog is None: raise RuntimeError('Missing native tree catalog')
    if len(catalog.get_editor_property('Meshes'))!=len(manifest['items']) or catalog.get_editor_property('SourceCommit')!=manifest['commit']: raise RuntimeError('Catalog does not match selected recipes')
    report['catalog']=catalog_path
    report['ok']=True
    u.log('TREEGEN_PIPELINE_VERIFIED '+str(len(report['items'])))
except Exception:
    report['error']=traceback.format_exc()
    u.log_error(report['error'])
finally:
    cache.mkdir(parents=True,exist_ok=True)
    (cache/'ImportVerification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
