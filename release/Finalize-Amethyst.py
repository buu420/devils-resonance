"""Keep setup files in staging. Make the manager verify every installed file."""
import hashlib
import json
import sys
from zipfile import ZipFile, ZIP_DEFLATED

source, output = sys.argv[1:]
with ZipFile(source) as src:
    manifest = json.loads(src.read('manifest.json').decode('utf-8-sig'))
    inventory = json.loads(src.read('files/Inventory.json'))
    if manifest['gameId'] != 'tekken-7' or len(inventory) != 43:
        raise ValueError("Not the expected Tekken package")
    expected = {'manifest.json', 'files/Inventory.json', 'files/Prepare.ps1'}
    expected.update('files/' + path for path in inventory)
    if sorted(src.namelist()) != sorted(expected):
        raise ValueError('Unexpected package members')
    manifest['installActions'] = []
    manifest['verify'] = []
    for path in sorted(inventory, key=lambda p: (p.endswith('/dinput8.dll'), p)):
        digest = hashlib.sha256(src.read('files/' + path)).hexdigest()
        if digest != inventory[path]:
            raise ValueError('Checksum mismatch on ' + path)
        manifest['installActions'].append(dict(type='copyFile', source=path, target=path))
        manifest['verify'].append(dict(type='hashEquals', path=path, sha256=digest))
    with ZipFile(output, 'x', ZIP_DEFLATED, compresslevel=5) as dst:
        dst.writestr('manifest.json', json.dumps(manifest, ensure_ascii=False, indent=2).encode('utf8'))
        for path in src.namelist():
            if path != 'manifest.json':
                dst.writestr(path, src.read(path))
