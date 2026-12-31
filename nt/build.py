"""Clean build of tsgvgapi.DLL (VGA Planets Interface 3.05N, Worldgroup NT, 1997-05-11) and comparison with the original.

    python3 build.py                 delete ref/, obj/, out/ and .wine/, rebuild everything, compare; exit 0 = identical
    python3 build.py quick           the same, but keep the Wine prefix
    python3 build.py try [options]   only compile, into obj/, with extra compiler options

Borland C++ 5.0 (BCC32, TLINK32) under Wine, in a private prefix of this folder.  libfaketime holds the clock at the
time of the original link, which TLINK32 writes in the PE header.  TLINK32's output is the DLL; nothing is changed
after the link.
"""
import os, re, shutil, subprocess, sys, tempfile, time, zipfile
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / 'src'
OBJ, OUT, REF, PREFIX = (HERE / n for n in ('obj', 'out', 'ref', '.wine'))
INC = HERE / 'vendor/inc'
LIB = Path(os.environ.get('WG3_LIB', os.environ.get('WG3_SDK', str(HERE / 'vendor/lib'))))     # Worldgroup headers; import libraries made by Borland's IMPLIB
DEDOS = Path(os.environ.get('RETRO_WORKSPACE', '.'))
BC = DEDOS / 'research/nt-gsbl/toolchain/BC5'
FAKETIME = DEDOS / 'research/elwynor-rebuilds/ezedmpst/classic/EZEDMPST/libfaketime.so.1'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/VGA Planets Interface/'
               'VGA Planets Interface - TSGVGAPI 3.05N NT.zip')
DLL = 'tsgvgapi.DLL'                                    # the export table has the name in this spelling
MEMBER = 'TSGVGAPI.DLL'
SHA = 'aedcd75e0110655849839365278112e723936c3fa86af770361a480c1607addd'
LINKED = '1997-05-11 19:19:54'                          # PE header

UNITS = ['TSGVGAPI']
FLAGS = '-c -w -w-pro -w-sig -w-par -3 -a8 -WM -D_RTLDLL -DGCWINNT -d -K -k- -N- -Ob -Oe -Ot -Ol -Oc -Z -Om'.split()
LINK_FLAGS = '-Tpd -ap -c -m -V3.10'
TOOLS = {                                               # Borland C++ 5.0, files of 8 August 1996
    BC / 'BIN/BCC32.EXE': '34a8deaee43b94d2',
    BC / 'BIN/TLINK32.EXE': '03d8266d0440887f',
    BC / 'LIB/C0D32.OBJ': '3626425f2b6d1b1a',
    BC / 'LIB/CW32MTI.LIB': '11b4d505c65a933b',
    BC / 'LIB/IMPORT32.LIB': '56cae9cce5fb49f6',
    LIB / 'wgserver.lib': '8b69ca2630fc1287',
    LIB / 'galgsbl.lib': 'f66af0311b9b16c1',
    LIB / 'galme.lib': '34291cfe0442c6a4',
}


def digest(path): return sha256(path.read_bytes()).hexdigest()


def win(path): return 'Z:' + str(path).replace('/', '\\')


def environment(fake=True):
    env = dict(os.environ, DISPLAY='', WAYLAND_DISPLAY='', WINEDEBUG='-all', WINEPREFIX=str(PREFIX), TZ='UTC',
               WINEDLLOVERRIDES='winemenubuilder.exe=d')
    if fake: env.update(LD_PRELOAD=str(FAKETIME), FAKETIME=LINKED, FAKETIME_DONT_FAKE_MONOTONIC='1')
    return env


def run(command, log, env):
    with log.open('wb') as out:                         # a file: Wine's services would keep a pipe open
        rc = subprocess.run([str(c) for c in command], cwd=HERE, env=env, stdin=subprocess.DEVNULL, stdout=out,
                            stderr=subprocess.STDOUT, timeout=300).returncode
    text = log.read_bytes().decode('latin1')
    if rc or re.search(r'^\s*(Error|Fatal)', text, re.M): raise SystemExit(f'{log.name}: exit {rc}\n{text[-3000:]}')
    return [l.strip() for l in text.splitlines() if l.startswith('Warning')]


def stop_wine():
    """End the wineserver of this folder's prefix, and no other."""
    env = environment(False)
    assert env['WINEPREFIX'] == str(PREFIX)
    if PREFIX.exists():
        subprocess.run(['wineserver', '-k'], env=env, stderr=subprocess.DEVNULL)
        subprocess.run(['wineserver', '-w'], env=env, stderr=subprocess.DEVNULL, timeout=60)


def extract(folder):
    """Unpack the DLL and its message file from the release archive; return the folder with them."""
    with zipfile.ZipFile(ARCHIVE) as z:
        (folder / DLL).write_bytes(z.read(MEMBER))
        (folder / 'TSGVGAPI.MSG').write_bytes(z.read('TSGVGAPI.MSG'))
    assert digest(folder / DLL) == SHA, 'not the released DLL'
    return folder


def message_header(msg):
    """The option and message numbers: the position in the .MSG file, not counting LANGUAGE."""
    text, names, pos = msg.read_bytes().decode('latin1'), [], 0
    while (start := text.find('{', pos)) >= 0:
        end = text.index('}', start)
        while text[end - 1] == '~': end = text.index('}', end + 1)          # ~} is a brace in the text
        name = re.search(r'(?m)^([A-Z][A-Z0-9]*)[ \t]*$', text[pos:start])
        if name and name[1] != 'LANGUAGE': names.append(name[1])
        pos = end + 1
    return ''.join(f'#define {n:<8} {i}\r\n' for i, n in enumerate(names))


def check_inputs():
    for path, sha in TOOLS.items(): assert digest(path).startswith(sha), f'{path} is not the expected file'
    for line in (HERE / 'vendor/SHA256SUMS').read_text().splitlines():
        sha, name = line.split()
        assert digest(INC / name) == sha, name
    for path in sorted(SRC.iterdir()):                  # no assembler, no raw bytes
        text = path.read_text('ascii')
        for what, rule in (('assembler', r'\b(_{0,2}asm|__emit__)\b'), ('raw bytes', r'\\x[0-9a-fA-F]'),
                           ('raw bytes', r'\b0[xX][0-9a-fA-F]+\w*\s*,\s*0[xX]')):
            assert not re.search(rule, text), f'{path.name}: {what}'


def main():
    mode, extra = (sys.argv[1] if len(sys.argv) > 1 else ''), sys.argv[2:]
    check_inputs()
    stop_wine()
    for d in [REF, OBJ, OUT] + ([] if mode else [PREFIX]): shutil.rmtree(d, ignore_errors=True)
    for d in (REF, OBJ, OUT): d.mkdir()
    with tempfile.TemporaryDirectory() as tmp:
        files = extract(Path(tmp))
        for name in (DLL, 'TSGVGAPI.MSG'): shutil.copyfile(files / name, REF / name)
    (OBJ / 'VPMSG.H').write_bytes(message_header(REF / 'TSGVGAPI.MSG').encode('ascii'))
    if not (PREFIX / 'system.reg').exists():
        PREFIX.mkdir(exist_ok=True)
        run(['wineboot', '-u'], OUT / 'WINEBOOT.LOG', environment(False))
        stop_wine()
    subprocess.Popen(['wineserver', '-p'], env=environment(), stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                     stderr=subprocess.DEVNULL, start_new_session=True)
    time.sleep(1)
    try:
        for unit in UNITS:
            warnings = run(['wine', BC / 'BIN/BCC32.EXE', *FLAGS, *extra, *('-I' + win(d) for d in
                            (SRC, OBJ, INC, BC / 'INCLUDE')), '-o' + win(OBJ / f'{unit}.OBJ'), win(SRC / f'{unit}.C')],
                           OBJ / f'{unit}.LOG', environment())
            print(f'{unit}: compiled, {len(warnings)} warnings')
            for w in warnings: print('   ', w.replace(win(HERE), '').strip())
        if mode == 'try': return 0
        # galme before galgsbl, as in the original: the order decides the order of the imports
        libraries = [BC / 'LIB/CW32MTI.LIB', BC / 'LIB/IMPORT32.LIB', *(LIB / f'{n}.lib' for n in
                     ('wgserver', 'galme', 'galgsbl'))]
        objects = [BC / 'LIB/C0D32.OBJ', OBJ / 'TSGVGAPI.OBJ']
        (OUT / 'LINK.RSP').write_text(f'{LINK_FLAGS} {" ".join(map(win, objects))},{win(OUT / DLL)},'
                                      f'{win(OUT / "TSGVGAPI.MAP")},+\n' + ' +\n'.join(map(win, libraries)) + '\n')
        run(['wine', BC / 'BIN/TLINK32.EXE', '@' + win(OUT / 'LINK.RSP')], OUT / 'LINK.LOG', environment())
        print('TLINK32: exit 0')
    finally:
        stop_wine()
    return subprocess.run([sys.executable, '-B', str(HERE / 'compare.py')]).returncode


if __name__ == '__main__':
    sys.exit(main())
