"""Compare the code of the built DLL with the original, function by function, addresses masked.

    python3 -B tools/fdiff.py              the functions that differ
    python3 -B tools/fdiff.py NAME ...     the differing instructions of these; NAME+ shows all instructions
For chk_reg() (LICENSE.H) no constant and no text is shown."""
import bisect, difflib, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from pe import PE
from find import publics

HIDDEN = {'_chk_reg'}


def listing(pe):
    """[(address, text, jump target)] of CODE, imports and strings named, and the places that are called or stored."""
    _, va, vs, _, rs = pe.section('CODE'); _, dva, dvs, drp, drs = pe.section('DATA')
    low, high = pe.base + va, pe.base + va + rs
    stubs = pe.thunks(); out, calls = [], set()

    def one(m):
        v = int(m[1], 16)
        if v in stubs: return stubs[v]
        if v in pe.imp: return '&' + pe.imp[v]
        if pe.base + dva <= v < pe.base + dva + dvs:
            if v >= pe.base + dva + drs: return f'BSS{v:x}'
            s = pe.cstr(v - pe.base)[:30]
            return repr(s.decode('cp437')) if len(s) > 1 and all(c >= 32 or c in b'\x1b\r\n\t' for c in s) else f'DATA{v:x}'
        return 'CODE' if low <= v < high else m[0]
    for a, _, t in pe.disasm(low, high):
        m = re.match(r'(j\w+|call) 0x([0-9a-f]+)$', t); to = None
        if m and int(m[2], 16) not in stubs:
            to = int(m[2], 16)
            if m[1] == 'call': calls.add(to)
            t = m[1] + (' FUNC' if m[1] == 'call' else ' L')
        out.append((a, re.sub(r'0x([0-9a-f]{6})\b', one, t), to))
    for r in pe.relocs():                               # pointers to functions
        v = pe.u32(r)
        if dva <= r < dva + dvs and low <= v < high: calls.add(v)
    return out, calls


def exported(pe):
    """The addresses of the export table, those in CODE."""
    _, va, _, _, rs = pe.section('CODE'); t = pe.section('.edata')[1]
    count, table = pe.u32(t + 20), pe.u32(t + 28)
    return {pe.base + a for a in (pe.u32(table + 4 * i) for i in range(count)) if va <= a < va + rs}


def split(rows, starts):
    starts, out = sorted(starts), {}
    for row in rows:
        i = bisect.bisect_right(starts, row[0]) - 1
        if i >= 0: out.setdefault(starts[i], []).append(row)
    return out


def key(text): return re.sub(r'(BSS|DATA)[0-9a-f]+', r'\1', text)


def main():
    new, ref = PE(HERE.parent / 'out/tsgvgapi.DLL'), PE(HERE.parent / 'ref/tsgvgapi.DLL')
    if new.d == ref.d: print('identical'); return
    (b, _), (a, calls) = listing(new), listing(ref)
    base = new.base + new.section('CODE')[1]
    pub = {base + o: n for (s, o), n in publics(HERE.parent / 'out/TSGVGAPI.MAP').items() if s == 1}
    text = lambda rows: [key(t) for _, t, _ in rows]
    # Both have the functions in the same order: pair them up, best match first in line.
    ours = [(pub[x], r) for x, r in sorted(split(b, pub).items())]
    exports = exported(ref)
    theirs = [r for _, r in sorted(split(a, calls | exports | {base}).items())]
    n, m = len(ours), len(theirs)
    ratio = {}
    for i in range(n):
        for j in range(max(0, i - 14), min(m, i + 15)):
            x, y = text(ours[i][1]), text(theirs[j])
            s = difflib.SequenceMatcher(None, x, y, False)
            ratio[i, j] = s.ratio() * 2 - .4 if s.real_quick_ratio() > .3 else -1
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1], best[i + 1][j + 1] + ratio.get((i, j), -1))
    pairs, i, j = [], 0, 0
    while i < n and j < m:
        if best[i][j] == best[i + 1][j + 1] + ratio.get((i, j), -1): pairs.append((ours[i], theirs[j])); i += 1; j += 1
        elif best[i][j] == best[i + 1][j]: print(f'{ours[i][0]}: no counterpart'); i += 1
        else: print(f'original {theirs[j][0][0]:x}: no counterpart'); j += 1
    want = {w.rstrip('+'): w.endswith('+') for w in sys.argv[1:]}
    bad = 0
    for (name, x), y in pairs:
        s = difflib.SequenceMatcher(None, text(y), text(x), False)
        ops = [o for o in s.get_opcodes() if o[0] != 'equal']
        if ops: bad += 1
        if not want:
            if ops: print(f'{name:26} {len(ops):3} places  original {y[0][0]:x}, {len(y)} instructions; built {x[0][0]:x}, {len(x)}')
            continue
        if name not in want: continue
        hide = (lambda t: re.sub(r'0x[0-9a-f]+|\'.*\'', '#', t)) if name in HIDDEN else str
        show = lambda r: f'{r[0]:x} {hide(r[1])}' + (f' {r[2]:x}' if r[2] and ' L' in r[1] else '')
        print(f'==== {name}  original {y[0][0]:x}, built {x[0][0]:x}')
        for op, i1, i2, j1, j2 in s.get_opcodes():
            if op == 'equal':
                if want[name]: rows = y[i1:i2]
                else: rows = y[max(i1, i2 - 2):i2]
                for r in rows: print('      ' + show(r))
            else:
                for r in y[i1:i2]: print('  org ' + show(r))
                for r in x[j1:j2]: print('  our ' + show(r))
    if not want: print(f'{bad} of {len(pairs)} functions differ; {len(a)} / {len(b)} instructions')


if __name__ == '__main__': main()
