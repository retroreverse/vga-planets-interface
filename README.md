# VGA Planets Interface (`TSGVGAPI.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | VGA Planets Interface |
| **DLL / Binary ID(s)** | `TSGVGAPI.DLL` |
| **Version(s)** | 3.3D (DOS) / 3.05N (NT) |
| **DOS Platform** | Yes (BC++ 5.0 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32) |
| **DOS Byte-Exact** | Whole-DLL Exact |
| **NT Byte-Exact** | Whole-DLL Exact |
| **Humanization** | Full (terse comments) |
| **Source Unification** | Already unified single `src/` with `#ifdef` (DOS + NT) |
| **Support Utilities** | None |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.

## SDK Prerequisites (NT Build)

Worldgroup 3.x NT SDK import libraries (`wgserver.lib`, `galgsbl.lib`, `galme.lib`) are not redistributed in Git. Set `WG3_LIB` (or `WG3_SDK`) to your local Worldgroup 3.x NT SDK `lib/` directory—or generate them from your own `WGSERVER.DLL` / `GALGSBL.DLL` / `GALME.DLL` using Borland `IMPLIB.EXE`—before running `python3 build.py`.
