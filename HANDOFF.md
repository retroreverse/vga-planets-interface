# VGA Planets Interface (TSGVGAPI): rebuilt from C, byte-identical

Chris DiGiacomo (The Sourcerors Guild), 1997. Both newest releases build from C to the released DLL. The sources are a
reconstruction: the vendor's source is not in the archives.

| | release | output | bytes | SHA-256 | `cmp -s` |
|---|---|---|---|---|---|
| DOS (Worldgroup 3) | 3.3D | `dos/out/TSGVGAPI.DLL` | 46,084 | `95fec37bd2725aaf01cabcaf49aa7e6ce961da4c9ba5ce07af54c12be665bb52` | 0 |
| NT (Worldgroup NT) | 3.05N | `nt/out/tsgvgapi.DLL` | 40,960 | `aedcd75e0110655849839365278112e723936c3fa86af770361a480c1607addd` | 0 |

- DOS: header and NE tables 0 bytes differ; 7 of 7 segments, 0 bytes differ; 1369 of 1369 relocation records.
- NT: headers 0 bytes differ; CODE, DATA, .idata, .edata, .reloc 0 bytes differ; 1427 of 1427 relocations. TimeDateStamp
  `9a7b22ab` is Borland's DOS form: 1997-05-11 19:19:54.
- The archives have no Elwynor file or text. The 1.3 and 2.0 demos (DEMVGAPI) are older and were not rebuilt.
- **Not tested on a BBS.** Nothing was committed or pushed; the archives were only read.

## Build

    cd dos && python3 build.py        # exit 0 = identical
    cd nt  && python3 build.py        # exit 0 = identical; "quick" keeps the Wine prefix

Each deletes `obj/`, `out/`, `ref/` and `.wine/` first and extracts the original again from its archive. The linker's
output is the DLL: nothing is changed after the link. `compare.py` prints the segment or section table.

## Files

- `dos/SRC`, `nt/src`: `TSGVGAPI.C`, `TSGVGAPI.H`, `LICENSE.H`.
- **`LICENSE.H` is private: do not publish or commit it.** It is the vendor's activation check, with its constants. The
  same goes for `ref/`, `obj/` and `out/`.
- `nt/vendor/`: Worldgroup headers and import libraries, copied from `../gunfighter-nt`, with two exceptions below.
- `tools/`: disassembly and diff helpers. The build does not use them.

## Toolchain

DOS: Borland C++ 5.01 (BCC under Wine: its DOS loader runs out of stack on `vprou`), TLINK 7.1, IMPLIB, TASM and WGSMSX in
headless DOSBox.

- The start-up object is assembled from `research/dos-gsbl-wg3/src96/c0wgdll.asm`, a reconstruction of the SDK's own
  start-up file. It is the only assembly in either build, and it is not part of the module's source.
- `BCH286.LIB` is made by the 286 SDK's `MKLIB.BAT` from Borland's `CH.LIB` and the SDK's **BC3** `TMPH.LIB`. The BC4 one
  differs in one byte of the C runtime's error table.

NT: Borland C++ 5.0 (BCC32, TLINK32, August 1996) under Wine, with libfaketime at 1997-05-11 19:19:54 UTC.

- Library order: `CW32MTI IMPORT32 wgserver galme galgsbl`. With `galgsbl` before `galme`, four runtime imports trade places.
- `vendor/lib/galgsbl.lib` is `../sea-battle-nt`'s: it names the DLL `GALGSBL.dll` in capitals, as the original does.
- `vendor/inc/stdio.h` is the Worldgroup 3.00 SDK's own. Borland's gives other code for `filelength(fileno())`.

## DOS and NT sources differ in four places

- `struct dpkgame`: `SHORT` fields on DOS (1193 bytes), `INT` on NT (1264 bytes).
- `vpdwn()`: on DOS `TSHBEG` falls through into `TSHVIS`; on NT `TSHVIS` is a separate case and comes first.
- `check_batch()`: `digits` has 3 characters on DOS and 104 on NT.
- `expdat` has 618 characters on DOS and 1636 on NT.

## What is inferred

- All names of functions, variables and fields that are not exported or part of the Worldgroup API, and all comments.
- The sizes of `digits` and `expdat`: they put the variables around them at the right addresses. The original may have
  had other, unused variables in that space.
- The shape of `vpdwn()` on DOS: of the forms tried, only this one compiles to the original code.

## Oddities of the original, kept

- `daynam[]` has "Thrusday".
- `set_pointer()` sets `mailbuf=mailbufs+chan`, without the factor `txtlen()`: the edit buffers of the channels overlap.
- `SETTRN` accepts 0 to 200, but its error message says 0 to 100.
- `CHANGE`: the error for a race that is not the user's names the race after it.
- Mail to the game operator (`TO_GAMEOP`, step 13) looks up `userid[12]` to see who is online; there are 11 races.
- `mainpmt()` does not return a value on every path, and `cs_read()` has an unused variable (the compiler's only warnings).
