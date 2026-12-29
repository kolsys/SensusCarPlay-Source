"""Builds the ARM package. Needs the Python packages ziglang and PySide6. The package goes to
out/package. With `vbf <AA> [--part 31667039]`, also packs a USB-installable VBF into out/vbf.
The last part makes a store repository of it, if repo-tool.py of
https://github.com/aaayd/SPAppstore-SampleRepo is in the folder next to this one."""
from pathlib import Path
import os, re, subprocess, sys, shutil, tempfile

USAGE = 'usage: python3 build.py [vbf <AA> [--part 31667039]]'
args = sys.argv[1:]
vbf_sw = None
vbf_part = '31667039'
if args:
    if len(args) not in (2, 4) or args[0] != 'vbf':
        sys.exit(USAGE)
    vbf_sw = args[1]
    if not re.fullmatch(r'[A-Z]{2}', vbf_sw):
        sys.exit(USAGE)
    if len(args) == 4:
        if args[2] != '--part' or not re.fullmatch(r'\d{8}', args[3]):
            sys.exit(USAGE)
        vbf_part = args[3]

root = Path(__file__).resolve().parent
os.chdir(root)
out = root / 'out'
out.mkdir(exist_ok=True)
os.environ.setdefault('ZIG_GLOBAL_CACHE_DIR', str(out / 'zig-cache'))
sys.dont_write_bytecode = True
ihu = root/'ihu'
shared = root/'host'
sys.path.insert(0, str(ihu))
import toolchain

tc = toolchain.Ihu(str(ihu/'openihu'), str(out))
tc.imports('coredll', [ihu/'openihu/spec/coredll.spec'])
tc.cxx_imports('qt', shared/'qt.imports')
obj = str(out/'main.o')
subprocess.check_call(tc.cxx + tc.cflags + tc.cxxflags +
                      ['-I', str(shared), '-c', 'src/main.cpp', '-o', obj])
exe = tc.link('SensusCarPlay.exe',[obj],['coredll','qt'])
from concurrent.futures import ThreadPoolExecutor
br = root/'third_party/bearssl'
flags = ['-I',str(br/'inc'),'-I',str(br/'src'),'-I',str(ihu/'libc'),'-w','-DBR_USE_WIN32_RAND=0','-DBR_USE_WIN32_TIME=0','-DBR_USE_UNIX_TIME=0',
         '-DBR_USE_URANDOM=0','-DBR_USE_GETENTROPY=0','-DBR_LE_UNALIGNED=0','-DBR_BE_UNALIGNED=0']
(out/'br').mkdir(exist_ok=True)
sources = [f for d in ('int','hash','kdf','mac','codec','symcipher','ec','rand') for f in sorted((br/'src'/d).glob('*.c'))]+[root/'src/crypto.c']
def compile_one(f):
    o = out/'br'/(f.stem+'.o')
    if not o.exists() or o.stat().st_mtime < f.stat().st_mtime:
        subprocess.check_call(tc.cc+tc.cflags+flags+['-c',str(f),'-o',str(o)])
    return str(o)
with ThreadPoolExecutor(8) as pool:
    objects = list(pool.map(compile_one, sources))
# Opus, for voices over Wi-Fi (src/speech.h)
op = root/'third_party/opus'
opus_flags = ['-include',str(root/'src/opus-port.h'),'-w','-I',str(ihu/'libc')]+[x for d in ('include','celt','silk','silk/fixed') for x in ('-I',str(op/d))]
(out/'op').mkdir(exist_ok=True)
def compile_opus(f):
    o = out/'op'/(f.parent.name+'-'+f.stem+'.o')
    if not o.exists() or o.stat().st_mtime < max(x.stat().st_mtime for x in (f,root/'src/opus-port.h',root/'src/speech.h')):
        subprocess.check_call(tc.cc+tc.cflags+opus_flags+['-c',str(f),'-o',str(o)])
    return str(o)
with ThreadPoolExecutor(8) as pool:
    objects += list(pool.map(compile_opus, sorted(op.rglob('*.c'))+[root/'src/speech.c']))
# AAC, for music over Wi-Fi (src/music.h)
fa = root/'third_party/faad2'
faad_flags = ['-include',str(root/'src/music-port.h'),'-w','-I',str(ihu/'libc'),'-I',str(fa)]
(out/'fa').mkdir(exist_ok=True)
faad_heads = [*fa.rglob('*.h'),root/'src/music-port.h',root/'src/music.h']
def compile_faad(f):
    o = out/'fa'/(f.stem+'.o')
    if not o.exists() or o.stat().st_mtime < max(x.stat().st_mtime for x in [f]+faad_heads):
        subprocess.check_call(tc.cc+tc.cflags+faad_flags+['-c',str(f),'-o',str(o)])
    return str(o)
with ThreadPoolExecutor(8) as pool:
    objects += list(pool.map(compile_faad, sorted(fa.glob('*.c'))+[root/'src/music.c']))
helper = str(out/'receiver.o')
subprocess.check_call(tc.cxx+tc.cflags+tc.cxxflags+['-Wall','-Wframe-larger-than=3900','-c','src/receiver.cpp','-o',helper])
helper = tc.link('SensusCarPlayReceiver.exe',[helper]+objects,['coredll'])
tester = str(out/'bluetooth.o')
subprocess.check_call(tc.cxx+tc.cflags+tc.cxxflags+['-Wall','-Wframe-larger-than=3900','-c','src/bluetooth.cpp','-o',tester])
tester = tc.link('SensusCarPlayBluetooth.exe',[tester],['coredll'])
hud_c = str(out/'hud_helper.o')
hud_s = str(out/'hud_guard.o')
subprocess.check_call(tc.cc+tc.cflags+['-Wall','-Wextra','-c','hud/helper.c','-o',hud_c])
subprocess.check_call(tc.cc+['-c','hud/guard.s','-o',hud_s])
hud_dll = tc.link('SensusCarPlayHud.dll',[hud_c,hud_s],['coredll'],'hud_arm_entry')
def make_icons(pkg):
    sizes = [('icon', 84), ('app_pane', 84), ('mini', 80), ('tile', 176)]
    try:
        sys.path.insert(0, str(root))
        import icon
    except ImportError:
        src = root/'qml/logo.png'
        shutil.copy(src, pkg/'qml/logo.png')
        try:
            from PIL import Image
            img = Image.open(src)
            for name, size in sizes:
                img.resize((size, size), Image.LANCZOS).save(str(pkg/(name+'.png')))
        except ImportError:
            if not shutil.which('sips'):
                sys.exit('need PySide6-Essentials or Pillow (or macOS sips) to generate icons')
            for name, size in sizes:
                subprocess.check_call(['sips', '-z', str(size), str(size), str(src), '--out', str(pkg/(name+'.png'))],
                                      stdout=subprocess.DEVNULL)
        print('icons: scaled from qml/logo.png (PySide6 not installed)')
        return
    if not icon.draw(106).save(str(pkg/'qml/logo.png')):            # 72 without the clear edge
        raise RuntimeError('logo')
    for name, size in sizes:
        if not icon.draw(size).save(str(pkg/(name+'.png'))):
            raise RuntimeError(name)

with tempfile.TemporaryDirectory(dir=out) as tmp:
    pkg = Path(tmp)
    shutil.copy(exe, pkg)
    shutil.copy(helper, pkg)
    shutil.copy(tester, pkg)
    shutil.copy(hud_dll, pkg)
    for name in ['LICENSE','LICENSE-host.txt','LICENSE-sdk.txt','NOTICE.txt']:
        shutil.copy(name,pkg/(name if name.endswith('.txt') else name+'.txt'))
    shutil.copy(br/'LICENSE.txt',pkg/'LICENSE-bearssl.txt')
    shutil.copy(op/'COPYING',pkg/'LICENSE-opus.txt')
    shutil.copy(fa/'COPYING',pkg/'LICENSE-faad2.txt')
    (pkg/'qml').mkdir()
    for name in ['main.qml', 'problem.qml', 'devices.png']:
        shutil.copy(root/'qml'/name,pkg/'qml')
    make_icons(pkg)
    subprocess.check_call([sys.executable,root/'tools/ihu-manifest.py','app.conf',pkg])
    shutil.rmtree(out/'package', ignore_errors=True)
    shutil.copytree(pkg, out/'package')
    print('package:', out/'package')
    if vbf_sw:
        conf = (root/'app.conf').read_text(encoding='utf-8')
        m = re.search(r'^VersionName\s*=\s*([^\s;]+)', conf, re.M)
        if not m:
            sys.exit('app.conf: no VersionName')
        app_ver = m.group(1)
        lzss_src = root/'tools/lzss.c'
        lzss = out/('lzss.exe' if os.name == 'nt' else 'lzss')
        if not lzss.exists() or lzss.stat().st_mtime < lzss_src.stat().st_mtime:
            subprocess.check_call(toolchain.zig('cc') + ['-O2', '-w', '-o', str(lzss), str(lzss_src)])
        vbf_out = out/'vbf'
        shutil.rmtree(vbf_out, ignore_errors=True)
        subprocess.check_call([sys.executable, str(root/'tools/deploy-vbf.py'), 'pack',
                               str(out/'package'), str(vbf_out), '--lzss', str(lzss),
                               '--part', vbf_part, '--sw-version', vbf_sw, '--app-version', app_ver])
        print('vbf:', vbf_out)
    tool = root.parent/'SPAppstore-SampleRepo/repo-tool.py'
    if not tool.exists():
        sys.exit(0)
    repo = out/'repo'
    def run(action,*args):
        subprocess.check_call([sys.executable,tool,action,repo,*args])
    if not (repo/'spappstore.json').exists():
        run('init','--name','SensusCarPlay')
    run('add',pkg,'--ihu','3.2')
    run('check')
