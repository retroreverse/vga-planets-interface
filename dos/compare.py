"""Compare out/TSGVGAPI.DLL with the original, taken fresh from the release archive into ref/: the whole file, then
the header, every NE segment and every relocation table.

    python3 compare.py      exit 0 only when byte-identical"""
import subprocess, sys
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import prepare
from ne import NE


def diff(x, y): return sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))


def table(ne, s):
    """The segment's stored relocation table, count word included."""
    p = s['start'] + s['size']
    return ne.b[p:p + 2 + 8 * s['nrel']] if s['nrel'] else b''


def main():
    built, original = prepare.OUT / prepare.DLL, prepare.REF / prepare.DLL
    prepare.REF.mkdir(exist_ok=True)
    original.write_bytes(prepare.member(prepare.DLL))
    same = subprocess.run(['cmp', '-s', str(built), str(original)]).returncode
    A, B = NE(original), NE(built)
    assert sha256(A.b).hexdigest() == prepare.SHA, 'not the released DLL'
    for tag, n in (('original', A), ('built', B)): print(f'{tag:8} {len(n.b)} bytes  sha256 {sha256(n.b).hexdigest()}')
    first = min(s['start'] for s in A.segs if s['size'])
    print(f'header and NE tables: {diff(A.b[:first], B.b[:first])} of {first} bytes differ')
    print('seg kind   size(o/b)    bytes-diff  relocs(o/b)  reloc-diff')
    for a, b in zip(A.segs, B.segs):
        print(f'{a["n"]:3} {"code" if a["code"] else "data"} {a["size"]:6}/{b["size"]:<6} {diff(a["data"], b["data"]):10}  '
              f'{a["nrel"]:5}/{b["nrel"]:<5} {diff(table(A, a), table(B, b)):10}')
    print(f'segments {len(A.segs)}/{len(B.segs)}, relocation records '
          f'{sum(s["nrel"] for s in A.segs)}/{sum(s["nrel"] for s in B.segs)}')
    print(f'cmp -s exit {same}: ' + ('IDENTICAL' if same == 0 else 'DIFFERENT'))
    return same


if __name__ == '__main__':
    sys.exit(main())
