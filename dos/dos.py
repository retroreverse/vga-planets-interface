"""Headless DOSBox Staging runner for the DOS build of TSGVGAPI.DLL.

Mounts  B: Borland C++ 5.01 (BCC, headers, libraries)   T: Borland C++ 5.0 of January 1996 (IMPLIB, TLIB, TLINK 7.1)
        A: TASM 4.0   P: Phar Lap 286|DOS-Extender 3.12   S: Worldgroup 3.00 DOS SDK headers   C: the work directory
No window, no sound; nothing but the batch file runs.
"""
import os, subprocess
from pathlib import Path

RESEARCH = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research'
SDK = Path.home().joinpath('agent/wgmod/wg312-recovery/older-cd/dos/unpacked/GALSRC')     # Worldgroup 3.00 DOS SDK
MOUNTS = {
    'b': RESEARCH / 'elwynor-rebuilds/DialSoft-HotKeys/I/BC5',
    't': RESEARCH / 'elwynor-rebuilds/toolchains/borland-5.0-jan96-dod/BC5',
    'a': RESEARCH / 'dos-ico/toolchain/BC50/BIN',
    'p': RESEARCH / 'dos-ico/toolchain/PHAR312',
    's': SDK / 'SRC__INCDOS.ZIP/INC',
}
CONF = '[sdl]\noutput=surface\n[dosbox]\nmemsize=32\n[cpu]\ncore=normal\ncpu_cycles=max\n[mixer]\nnosound=true\n'


def run(work, batch, timeout=600):
    work = Path(work).resolve()
    conf = work / 'dosbox.conf'
    conf.write_text(CONF)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    env.pop('DISPLAY', None); env.pop('WAYLAND_DISPLAY', None)
    for kind in ('CONFIG', 'STATE', 'CACHE', 'DATA'):
        q = work / ('xdg-' + kind.lower()); q.mkdir(exist_ok=True); env['XDG_' + kind + '_HOME'] = str(q)
    args = ['timeout', str(timeout), 'dosbox-staging', '-conf', str(conf), '-noprimaryconf']
    for d, p in MOUNTS.items(): args += ['-c', f'mount {d} "{p}" -ro']
    args += ['-c', f'mount c {work}', '-c', 'c:', '-c', batch, '-c', 'exit']
    with (work / 'dosbox.log').open('w') as f:
        return subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
