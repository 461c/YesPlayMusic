"""Build the standalone player with a versioned, authenticated payload."""
from pathlib import Path
import os, hashlib, subprocess, tarfile, gzip, sys
def digest(data): return hashlib.sha256(data).hexdigest()
runtime = Path(sys.argv[1])
assert hashlib.sha1(runtime.read_bytes()).hexdigest()=='894dbd584b55ef2da8e5b4a8769c4ff2e1723861'
files={'node.exe':tarfile.open(runtime).extractfile('package/bin/node.exe').read(),
       'api.cjs':Path('api.cjs').read_bytes(),'NOTICES.txt':Path('NOTICES.txt').read_bytes()}
import io
with gzip.GzipFile('api.gz','wb',compresslevel=6,mtime=0) as stream, tarfile.open(fileobj=stream,mode='w|',format=tarfile.USTAR_FORMAT) as arc:
    for name,data in files.items():
        entry=tarfile.TarInfo(name)
        entry.size=len(data)
        arc.addfile(entry,io.BytesIO(data))
payload=Path('api.gz').read_bytes()
header='#define PAYLOAD_SIZE %d\n#define RUNTIME_DIR L"runtime-%s"\n'%(len(payload),digest(payload)[:16])
for name,data in [('PAYLOAD',payload),('NODE',files['node.exe']),('SERVICE',files['api.cjs'])]:
    header+='#define '+name+'_SHA L"'+digest(data)+'"\n'
Path('payload.h').write_text(header)
if '--prepare' in sys.argv: sys.exit()
subprocess.run(['sh','check.sh'],check=True,env=dict(os.environ,WITH_RUNTIME='1'))
exe=Path('YesPlayMusic-Next-x64.exe')
with exe.open('ab') as out: out.write(payload)
assert exe.read_bytes()[-len(payload):]==payload
print(digest(exe.read_bytes()),exe)
