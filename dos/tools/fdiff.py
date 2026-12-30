"""Compare the module code of out/TSGVGAPI.DLL with the released DLL, function by function.

    fdiff.py              table: every function with differing instructions
    fdiff.py NAME ...     listing of the differences in those functions (all: every function)

The operands of the activation check (chk_reg) are never shown."""
import difflib, re, sys
from pathlib import Path
sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(Path(__file__).resolve().parent), str(ROOT)]
from dis import listing
from ne import NE
import prepare


def norm(row, start):
    off, n, text, note = row
    m = re.match(r'^(j\w+|call|loop\w*|dw) 0x([0-9a-f]+)$', text)
    if m: text = m[1] + ' @'
    text = re.sub(r'(WORD PTR|DWORD PTR|BYTE PTR) (ds|es):0x[0-9a-f]+', r'\1 \2:#', text)
    return text + (' ; ' + re.sub(r'S2:[0-9A-F]+', 'S2:#', note) if note else '')


def names(ne):
    out = {}
    h = ne.h; w = lambda p: int.from_bytes(ne.b[p:p + 2], 'little')
    p = h + w(h + 0x26)                                          # resident names
    tables = [p, int.from_bytes(ne.b[h + 0x2c:h + 0x30], 'little')]
    for p in tables:
        while ne.b[p]:
            n = ne.b[p]; name = ne.b[p + 1:p + 1 + n].decode('latin1'); o = w(p + 1 + n); p += 3 + n
            e = ne.entries.get(o)
            if e and e[0] == 2: out[e[1]] = name
    return dict(sorted(out.items()))


def main():
    wanted = sys.argv[1:]
    ref, own = prepare.REF / prepare.DLL, prepare.OUT / prepare.DLL
    a, b = NE(ref), NE(own); na, nb = names(a), names(b)
    x, y = listing(ref, 2), listing(own, 2); total = 0
    order = list(na.values())
    if order != list(nb.values()): print('exports in other order:', [(p, q) for p, q in zip(order, nb.values()) if p != q][:4])
    def part(rows, table, name):
        starts = list(table); i = list(table.values()).index(name)
        lo, hi = starts[i], starts[i + 1] if i + 1 < len(starts) else 1 << 16
        return [r for r in rows if lo <= r[0] < hi], hi - lo
    for name in order:
        p, lp = part(x, na, name); q, lq = part(y, nb, name)
        np, nq = [norm(r, 0) for r in p], [norm(r, 0) for r in q]
        ops = [o for o in difflib.SequenceMatcher(None, np, nq, autojunk=False).get_opcodes() if o[0] != 'equal']
        if not ops: continue
        n = sum(i2 - i1 + j2 - j1 for _, i1, i2, j1, j2 in ops); total += n
        print(f'{name:18} {n:4} lines in {len(ops)} places, size {lp}/{lq}')
        if name not in wanted and 'all' not in wanted: continue
        if name == '_CHK_REG' or 'chk_reg' in name.lower(): print('    (not shown)'); continue
        for _, i1, i2, j1, j2 in ops:
            for k in range(max(i1 - 3, 0), i1): print('      ' + np[k])
            for r in p[i1:i2]: print(f'    - {r[0]:04x} {r[2]} ; {r[3]}')
            for r in q[j1:j2]: print(f'    + {r[0]:04x} {r[2]} ; {r[3]}')
            print('      --')
    print('total', total)
    return total != 0


if __name__ == '__main__':
    sys.exit(main())
