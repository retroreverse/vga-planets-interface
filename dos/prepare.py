"""Stage the inputs of TSGVGAPI.DLL (VGA Planets Interface 3.3D, Worldgroup 3 DOS) in obj/.

The module is compiled from SRC/.  Compiler and linker options are the OS=DOS MODEL=P options of the Worldgroup
3.00 SDK's GCRULES.MAK; the import libraries are made from that SDK's .DEF files; BCH286.LIB is made as Phar Lap
documents it: MKLIB.BAT puts the modules of TMPH.LIB into Borland's CH.LIB.  It is the TMPH.LIB of the 286 SDK's BC3
directory: the DOS error table of its IOERROR module is the one in the DLL (the BC4 one differs in one byte).  From the release archive only the
message file is used (WGSMSX makes the header of message numbers from it).
"""
from hashlib import sha256
from pathlib import Path
import os, re, shutil, time, zipfile
from dos import MOUNTS, RESEARCH, SDK

HERE = Path(__file__).resolve().parent
SRC, OBJ, REF, OUT = HERE.parent / 'src', HERE / 'obj', HERE / 'ref', HERE / 'out'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/VGA Planets Interface/'
               'VGA Planets Interface - TSGVGAPI 3.3D DOS.zip')
DLL = 'TSGVGAPI.DLL'
SHA = '95fec37bd2725aaf01cabcaf49aa7e6ce961da4c9ba5ce07af54c12be665bb52'
BCLIB, PHLIB = MOUNTS['b'] / 'LIB', MOUNTS['p'] / 'BC4/LIB'
IMPLIBS = ['WGSERVER', 'GALME', 'GALGSBL']
STAGED = {                                               # name in obj/ -> vendor file
    'PHAPI.LIB': PHLIB / 'PHAPI.LIB',
    'MATHH.LIB': BCLIB / 'MATHH.LIB',
    'bch/BC5/CH.LIB': BCLIB / 'CH.LIB',
    **{'bch/' + n: MOUNTS['p'] / 'BC3/LIB' / n for n in ('TMPH.LIB', 'EXTMODS.LBC', 'INSMODS.LBC', 'MKLIB.BAT', 'REMOBJS.BAT')},
    'FTG.H': SDK / 'SRC__SRCDOS2.ZIP/INC/FTG.H',
    'FTF.H': SDK / 'SRC__SRCDOS2.ZIP/INC/FTF.H',
    'FUP.H': SDK / 'SRC__SRCDOS2.ZIP/WGSRC/FUP.H',
    'NODEF.DEF': SDK / 'SRC__DLIBDOS.ZIP/DLIB/NODEF.DEF',
    'WGSMSX.EXE': SDK / 'SRC__TOOLSDOS.ZIP/WGTOOLS/WGSMSX.EXE',
}
# The start-up object of the Worldgroup 3 kit (bc5\lib\c0phdll.obj) is lost; this is the workspace's reconstruction.
C0ASM = RESEARCH / 'dos-gsbl-wg3/src96/c0wgdll.asm'
C0ASM_SHA = 'c587051caa0e38f11fb90a87581c01d3baf27420454e570415761a2f93fed540'
C0ASM_TIME = (2026, 12, 11, 8, 38, 56, 0, 0, -1)         # TASM stores the file time in the object
FARORDER = "FARORDER segment word public 'FAR_DATA'\nFARORDER ends\n"
CFIG = ['-2 -DGCDOS -DGCDOSP -DPACSOFT -P-c -d -DTSC_C -mh! -h -Tt', '-K -c -Ob -Oe -Os -k- -Ol -Op',
        '-w-pro -w-sig -w-par -g0', '-I' + ';'.join('Z:' + str(p).replace('/', '\\') for p in
                         (OBJ, MOUNTS['s'], MOUNTS['b'] / 'INCLUDE', MOUNTS['p'] / 'INC'))]


def put(name, lines):
    (OBJ / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def member(name):
    with zipfile.ZipFile(ARCHIVE) as z: return z.read(name)


def parse_def(src, defined=('GCDOS',)):
    """Resolve the #ifdef blocks of the SDK's .DEF templates (one template serves all systems)."""
    out, live = [], [True]
    for line in src.read_text('cp437').splitlines():
        word = line.split()
        if word[:1] == ['#ifdef']: live.append(live[-1] and word[1] in defined)
        elif word[:1] == ['#ifndef']: live.append(live[-1] and word[1] not in defined)
        elif word[:1] == ['#else']: live[-1] = live[-2] and not live[-1]
        elif word[:1] == ['#endif']: live.pop()
        elif line.startswith('#'): raise ValueError(line)
        elif live[-1]: out.append(line.rstrip())
    assert len(live) == 1
    return out


def put_startup():
    """The start-up source, with the public names of Borland's C0D.ASM that the run-time library refers to."""
    raw = C0ASM.read_bytes()
    assert sha256(raw).hexdigest() == C0ASM_SHA, f'{C0ASM} changed'
    text = raw.decode('ascii').replace('\r\n', '\n')

    def swap(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new)

    text = re.sub(r'\b__cleanup\b', '__checknull', text)
    text = re.sub(r'\b__terminate\b', '__cleanup', text)
    text = re.sub(r'\bdllxit\b', '__terminate', text)
    swap('LibEntry, __GetDGROUP, __cleanup', 'LibEntry, __GetDGROUP, __cleanup, __terminate')
    swap('_FPSEG  segment word', '_FPSEG  segment para')
    swap('        public  LibEntry,', '        extrn   __setupio:near          ; required! (C0D.ASM)\n\n'
         '        public  LibEntry,')
    assert text.count('_TEXT   ends\n') == 2
    put('C0WGDLL.ASM', text.replace('_TEXT   ends\n', '_TEXT   ends\n' + FARORDER, 1).removesuffix('\n').split('\n'))
    os.utime(OBJ / 'C0WGDLL.ASM', (time.mktime(C0ASM_TIME),) * 2)


def main():
    for name, src in STAGED.items():
        (OBJ / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, OBJ / name)
    for f in SRC.iterdir(): put(f.name, f.read_text('ascii').splitlines())
    (OBJ / 'VPMSG.MSG').write_bytes(member('TSGVGAPI.MSG'))
    for lib in IMPLIBS: put(lib + '.DEF', parse_def(SDK / f'SRC__DLIBDOS.ZIP/DLIB/{lib}.DEF'))
    put_startup()
    put('INC.CFG', CFIG); put('TURBOC.CFG', []); put('TLINK.CFG', [])
    put('BUILD.LNK', ['C0WGDLL.OBJ +', 'TSGVGAPI.OBJ', DLL, 'TSGVGAPI.MAP',
                      'PHAPI MATHH WGSERVER GALME GALGSBL BCH286 /m /n /s /Twd', 'NODEF.DEF'])
    put('STAGE1.BAT', ['@echo off', 'WGSMSX VPMSG.MSG nul VPMSG.H > MSX.LOG', 'exit'])
    put('STAGE2.BAT', ['@echo off', 'path t:\\bin'] +
        [f'implib {lib}.LIB {lib}.DEF >> IMPLIB.LOG' for lib in IMPLIBS] +
        ['a:\\tasm /m2 C0WGDLL.ASM > TASM.LOG', 'cd bch', 'call MKLIB.BAT h BC5 > MKLIB.LOG', 'cd ..',
         'copy bch\\BCH286.LIB BCH286.LIB > nul', 'tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto done',
         'echo ok > LINK.OK', ':done', 'exit'])
