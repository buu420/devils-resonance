"""Build a fresh Windows setup folder from a Release build. Run after Restore-Assets."""
from pathlib import Path
import hashlib
import json
import shutil
import sys

root = Path(__file__).resolve().parents[1]
out = Path(sys.argv[1]).resolve()
out.mkdir(parents=True, exist_ok=False)
files = out / 'files'
mod = 'Tekken7Access/Reloaded-II/Mods/Tekken7.Access/'
loader = 'Tekken7Access/Reloaded-II/Loader/X64/'
components = json.loads((root/'tools/assets.json').read_text(encoding='utf8'))['files']
manifest = {}

def copy(source, target):
    p = out / target
    p.parent.mkdir(exist_ok=True, parents=True)
    shutil.copyfile(root / source, p)
    return p

def payload(source, target):
    p = copy(source, 'files/' + target)
    manifest[target] = hashlib.sha256(p.read_bytes()).hexdigest()

for source, spec in components.items():
    if hashlib.sha256((root/source).read_bytes()).hexdigest() != spec['sha256']:
        raise SystemExit('Check build asset ' + source)
    payload(source, spec['path'].removeprefix('files/'))
for p in (root/'assets').rglob('*'):
    if not p.is_file() or p.relative_to(root).as_posix() in components:
        continue
    rel = p.relative_to(root/'assets').as_posix()
    if rel in ('descriptions.tsv','minhook-LICENSE.txt') or rel.startswith('prism-notices/') or p.suffix=='.wav':
        payload(p,mod+rel)
payload('LICENSE','Tekken7Access/Reloaded-II-LICENSE.txt')
payload('loader/ModConfig.json',mod+'ModConfig.json')
payload('build/Release/Tekken7Access.dll',mod+'Tekken7Access.dll')
payload('build/Release/Tekken7ReloadedHost.dll',loader+'Tekken7ReloadedHost.dll')
for name in ('Tekken7.Reloaded.dll','Tekken7.Reloaded.deps.json'):
    payload('build/reloaded-managed/'+name,loader+name)
payload('build/Release/dinput8.dll','TekkenGame/Binaries/Win64/dinput8.dll')
if len(manifest)!=43:
    raise SystemExit('Unexpected payload size')
(files/'Inventory.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
copy('release/Prepare.ps1','files/Prepare.ps1')
for name in ('Install.cmd','Uninstall.cmd','START-HERE.txt','Manage.ps1'):
    copy('release/'+name,name)
for path in ('README.md','LICENSE','THIRD_PARTY_NOTICES.md','narration/scenes.md','audio/demos/distance.wav',
             'audio/demos/health.wav','narration/bank/OPENING_1170.wav','narration/bank/CH01_01_1300.wav'):
    copy(path,path)
print('Staged',len(manifest),'installation files at',out)
