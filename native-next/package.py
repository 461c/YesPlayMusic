from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo
import hashlib
exe = 'YesPlayMusic-Next-x64.exe'
package = 'YesPlayMusic-Next-Win64.zip'
with ZipFile(package, 'w') as z:
    for name in (exe, 'service.cjs', 'Start-API.cmd', 'package.json', 'README.md'):
        data = Path(name).read_bytes()
        if name.endswith('.cmd'):
            data = data.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
        item = ZipInfo(name, date_time=(2026, 12, 14, 0, 0, 0))
        item.compress_type = ZIP_DEFLATED
        item.create_system = 0
        item.external_attr = 32
        z.writestr(item, data)
with ZipFile(package) as z:
    assert z.testzip() is None
    assert z.read(exe) == Path(exe).read_bytes()
Path('SHA256SUMS.txt').write_text(''.join(
    hashlib.sha256(Path(f).read_bytes()).hexdigest() + '  ' + f + '\n'
    for f in (exe, package)), encoding='ascii')
