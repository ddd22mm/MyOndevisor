import { readFileSync, writeFileSync, existsSync, mkdirSync, realpathSync, readdirSync } from 'node:fs';
import { resolve, relative, sep, join } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { createHash } from 'node:crypto';

const project = resolve(fileURLToPath(new URL('..', import.meta.url)));
const readJson = file => JSON.parse(readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
const config = readJson(join(project, 'Tools/TreeGenPipeline.json'));
const source = realpathSync(resolve(project, config.sourceDirectory));
const cache = join(project, 'Saved/TreeGenImport');
const upstream = join(cache, `ProcThreeTree-${config.commit}`);
const selection = readJson(join(source, 'selection.json'));
if (selection.sourceCommit !== config.commit) throw Error('Selection/upstream commit mismatch. Review the source version before changing the pin.');
const { createTree } = await import(pathToFileURL(join(upstream, 'src/index.js')));
const { enginePack } = await import(pathToFileURL(join(upstream, 'editor/engine-pack.js')));
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
function sourceFiles(folder) {
  return readdirSync(folder, { withFileTypes: true }).flatMap(e => e.isDirectory() ? sourceFiles(join(folder, e.name)) : [join(folder, e.name)]).sort();
}
const pluginHash = sha(sourceFiles(join(project, 'Plugins/TreeGen/Source')).map(p => relative(join(project, 'Plugins/TreeGen'), p).replaceAll('\\','/') + ':' + sha(readFileSync(p))).join('\n'));
const exporterHash = sha(readFileSync(fileURLToPath(import.meta.url)));
const manifest = { schema: config.schema, commit: config.commit, pluginHash, source, options: config.lod, items: [] };
const seen = new Set();
for (const item of selection.items) {
  if (!/^[a-zA-Z0-9_]+$/.test(item.slug) || seen.has(item.slug)) throw Error('Invalid or duplicate recipe slug');
  seen.add(item.slug);
  const recipeFile = realpathSync(resolve(source, item.recipe));
  if (relative(source, recipeFile).startsWith('..' + sep)) throw Error('Recipe outside selected source directory');
  const raw = readFileSync(recipeFile);
  const recipe = JSON.parse(raw.toString('utf8').replace(/^\uFEFF/, ''));
  if (recipe.kind !== 'treegen-plant' || recipe.version !== 1 || recipe.species !== item.species || !Number.isSafeInteger(recipe.seed)) throw Error('Recipe/selection mismatch: ' + item.slug);
  const fingerprint = sha(JSON.stringify({ recipe, commit: config.commit, pluginHash, exporterHash, config }));
  const generation = fingerprint.slice(0,16);
  const folder = join(cache, 'generated', item.slug, generation);
  mkdirSync(folder, { recursive: true });
  const output = join(folder, item.slug + '.treegen');
  const infoFile = join(folder, 'generation.json');
  let result;
  if (existsSync(output) && existsSync(infoFile)) {
    result = JSON.parse(readFileSync(infoFile, 'utf8'));
    if (result.fingerprint !== fingerprint || result.outputSha256 !== sha(readFileSync(output))) throw Error('Cached output failed integrity validation: ' + item.slug);
    if (result.sourceSha256 !== sha(raw)) {
      result.sourceSha256 = sha(raw);
      writeFileSync(join(folder,'recipe.json'),raw);
      writeFileSync(infoFile,JSON.stringify(result,null,2));
    }
    console.log('REUSE ' + item.slug);
  } else {
    const tree = createTree({ ...recipe, resolution: config.textureResolution, barkResolution: config.textureResolution });
    try {
      const bytes = enginePack(tree, config.lod);
      const view = Buffer.from(bytes.buffer, bytes.byteOffset, bytes.byteLength);
      if (view.toString('ascii',0,4) !== 'TGE1') throw Error('Unexpected engine pack format');
      const header = JSON.parse(view.toString('utf8',8,8 + view.readUInt32LE(4)));
      const triangles = header.levels.map(l => l.parts.reduce((n,p) => n+p.i/3,0));
      if (header.levels.length !== config.lod.count || header.materials.length < 2 || header.capsules.length === 0 || !triangles.every(n => n>0)) throw Error('Incomplete generated tree: ' + item.slug);
      writeFileSync(output, view);
      writeFileSync(join(folder,'recipe.json'),raw);
      result = { slug:item.slug, species:recipe.species, seed:recipe.seed, fingerprint, sourceSha256:sha(raw), outputSha256:sha(view), nativeHeightCm:header.height*100, triangles, capsules:header.capsules.length, output, assetPath:`${config.contentRoot}/${item.slug}/g_${generation}/SM_${item.slug}` };
      writeFileSync(infoFile,JSON.stringify(result,null,2));
      console.log('GENERATE ' + item.slug + ' LOD triangles=' + triangles.join('/'));
    } finally { tree.dispose(); }
  }
  manifest.items.push(result);
}
if (!manifest.items.length) throw Error('No recipes selected');
const dest = join(cache,'generated-manifest.json');
writeFileSync(dest,JSON.stringify(manifest,null,2));
console.log('MANIFEST '+dest);
