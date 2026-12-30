"""Disassemble a code segment of a Worldgroup 3 DOS DLL, with relocations by name.  Used by fdiff.py.

objdump (16-bit) does the decoding.  Imported ordinals are named from the SDK's .DEF files."""
import re, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from ne import NE
DEFS = Path.home().joinpath('agent/wgmod/wg312-recovery/older-cd/dos/unpacked/GALSRC/SRC__DLIBDOS.ZIP/DLIB')


def imports_wg3():
    names = {}
    for mod in ('WGSERVER', 'GALGSBL', 'GALME'):
        live = [True]
        for line in (DEFS / (mod + '.DEF')).read_text('cp437').splitlines():
            w = line.split()
            if w[:1] == ['#ifdef']: live.append(live[-1] and w[1] == 'GCDOS')
            elif w[:1] == ['#ifndef']: live.append(live[-1] and w[1] != 'GCDOS')
            elif w[:1] == ['#else']: live[-1] = live[-2] and not live[-1]
            elif w[:1] == ['#endif']: live.pop()
            elif live[-1]:
                m = re.match(r'\s*([^\s;]+)\s.*?@\s*(\d+)', line)
                if m: names[mod, int(m[2])] = m[1]
    return names


def listing(path, seg, start=0, end=None):
    ne, names = NE(path), imports_wg3()
    s = ne.segs[seg - 1]; d = bytearray(s['data']); at = {}
    for r in ne.rels:
        if r['seg'] != seg: continue
        w = NE.WIDTH[r['type']]; plus = ''
        if r['add']: plus = f"+{d[r['off']] | d[r['off'] + 1] << 8:X}"
        for i in range(w): d[r['off'] + i] = 0
        t = r['target']
        if t[0] == 'int': n = f'S{t[1]}:{t[2]:04X}' if r['type'] != 2 else f'seg S{t[1]}'
        elif t[0] == 'imp': n = names.get((t[1], t[2]), f'{t[1]}.{t[2]}') + (' seg' if r['type'] == 2 else '')
        elif t[0] == 'impname': n = t[2]
        else: n = 'fixup'
        at[r['off']] = n + plus
    end = end or len(d)
    def decode(lo, hi):
        with tempfile.NamedTemporaryFile() as f:
            f.write(d); f.flush()
            out = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i8086', '-M', 'intel', '-z', '-w',
                                  f'--start-address={lo}', f'--stop-address={hi}', f.name],
                                 capture_output=True, text=True).stdout
        for line in out.splitlines():
            m = re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(.*)', line)
            if not m: continue
            a = int(m[1], 16); n = len(m[2].split())
            notes = [at[a + i] for i in range(n) if a + i in at]
            yield a, n, re.sub(r'\s+', ' ', m[3]).strip(), ' '.join(notes)

    rows, pos, tables = [], start, {}
    while pos < end:
        for row in decode(pos, end):
            a, n, text, note = row
            if a in tables: break
            rows.append(row); pos = a + n
            m = re.match(r'jmp WORD PTR cs:\[(?:bx|di|si)([+-])0x([0-9a-f]+)\]', text)
            if m: tables[int(m[1] + m[2], 16) & 0xffff] = a
        if pos in tables:       # a switch table: words that point back into the function
            jump, low = tables[pos], pos
            word = lambda p: d[p] | d[p + 1] << 8
            while pos + 1 < end and jump - 0x800 < word(pos) < low and pos - low < 256 \
                    and not (d[pos] == 0xC8 and d[pos + 3] == 0) and d[pos:pos + 3] != b'\x55\x8b\xec':
                rows.append((pos, 2, f'dw 0x{word(pos):x}', '')); pos += 2
            if pos == low: rows.append((pos, 1, f'db 0x{d[pos]:x}', '')); pos += 1
        elif pos < end: pos = end
    return rows

