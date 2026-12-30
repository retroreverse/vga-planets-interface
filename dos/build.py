"""Clean build of TSGVGAPI.DLL (VGA Planets Interface 3.3D, Worldgroup 3 DOS), then the comparison with the original.

    python3 build.py        # exit 0 only if the DLL is byte-identical

Deletes obj/, out/, ref/ and .wine/, stages obj/ (prepare.py), then runs WGSMSX in headless DOSBox, BCC under Wine
(BCC.EXE is a Win32 program that writes 16-bit objects; under its DOS loader it runs out of stack on vprou), and
IMPLIB, TASM (start-up object), MKLIB and TLINK in DOSBox.  TLINK's output is the DLL; nothing is changed after the
link."""
import os, shutil, subprocess, sys
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import compare, dos, prepare

OBJ, OUT, REF, DLL = prepare.OBJ, prepare.OUT, prepare.REF, prepare.DLL
TOOLS = {
    dos.MOUNTS['b'] / 'BIN/BCC.EXE': '538956c320d6',
    dos.MOUNTS['b'] / 'LIB/MATHH.LIB': '147253ccf4a8',
    dos.MOUNTS['t'] / 'BIN/TLINK.EXE': '2c08d71aa708',
    dos.MOUNTS['t'] / 'BIN/IMPLIB.EXE': '76bf4f869de3',
    dos.MOUNTS['t'] / 'BIN/TLIB.EXE': '318e8fb27f62',
    dos.MOUNTS['a'] / 'TASM.EXE': '30b5dd70bb8d',
    dos.MOUNTS['p'] / 'BC4/LIB/PHAPI.LIB': '9a3858381611',
}
BCH286_SHA = 'c5298520a9e90e80962f9cac25181750d05838f25df0af7cb2ae51aa363b8d51'


def compile_module():
    prefix = prepare.HERE / '.wine'
    env = dict(os.environ, WINEPREFIX=str(prefix), WINEDEBUG='-all', DISPLAY='', TZ='UTC',
               WINEDLLOVERRIDES='winemenubuilder.exe=d;winedbg.exe=d;mscoree=;mshtml=')
    env.pop('WAYLAND_DISPLAY', None)
    quiet = dict(env=env, stdin=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    subprocess.run(['wineboot', '-i'], stdout=subprocess.DEVNULL, timeout=300, **quiet)
    with (OBJ / 'CC.LOG').open('w') as log:
        subprocess.run(['wine', str(dos.MOUNTS['b'] / 'BIN/BCC.EXE'), '@INC.CFG', 'TSGVGAPI.C'], cwd=OBJ, stdout=log,
                       timeout=300, **quiet)
    subprocess.run(['wineserver', '-k', '-w'], **quiet)
    shutil.rmtree(prefix, ignore_errors=True)
    for p in OBJ.iterdir():
        if p.name.upper() == 'TSGVGAPI.OBJ': p.rename(OBJ / 'TSGVGAPI.OBJ')


def main():
    digest = lambda p: sha256(p.read_bytes()).hexdigest()
    for tool, sha in TOOLS.items(): assert digest(tool).startswith(sha), f'{tool} is not the expected file'
    for d in (OBJ, OUT, REF, prepare.HERE / '.wine'): shutil.rmtree(d, ignore_errors=True)
    OBJ.mkdir(); OUT.mkdir(); REF.mkdir()
    prepare.main()
    dos.run(OBJ, 'STAGE1.BAT', 60)
    compile_module()
    rc = dos.run(OBJ, 'STAGE2.BAT')
    for d in OBJ.glob('xdg-*'): shutil.rmtree(d)
    for log in ('CC', 'TASM', 'LINK'):
        text = (OBJ / f'{log}.LOG').read_text('cp437') if (OBJ / f'{log}.LOG').exists() else 'Error: not run'
        bad = [l for l in text.splitlines() if l.lstrip('* ').startswith(('Error', 'Fatal', 'Undefined', 'Warning'))
               and not l.rstrip().endswith('None')]
        print(f'{log}: ' + ('no errors, no warnings' if not bad else ''))
        for l in bad[:60]: print('    ' + l)
    if rc or not (OBJ / 'LINK.OK').exists(): print(f'DOSBox exit {rc}; TLINK failed'); return 1
    assert digest(OBJ / 'BCH286.LIB') == BCH286_SHA, 'BCH286.LIB is not the expected library'
    shutil.copyfile(OBJ / DLL, OUT / DLL)
    return compare.main()


if __name__ == '__main__':
    sys.exit(main())
