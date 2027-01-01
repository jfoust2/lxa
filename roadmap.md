# lxa Roadmap — Reference-Driven Era

`lxa` follows `AGENTS.md`: no crashes, system libraries fully implemented, third-party libraries never stubbed, **zero failing tests at phase completion**, and a roadmap update on every completed or deferred phase. This roadmap replaces the v0.10 roadmap (Phases 1–159c). That roadmap is archived in `doc/roadmap-legacy.md`; the git history has the full details.

---

## North Star

> **Run unmodified, OS-friendly AmigaOS 3.x applications on Linux so they behave the same as on a real Amiga — what WINE does for Windows.**

"The same" must be measurable, not a matter of opinion:

| Level | Definition |
|---|---|
| **Structural equivalence** | For a scripted scenario, the Intuition tree lxa produces matches real AmigaOS 3.1. The tree covers screens, windows, geometry, flags, gadgets, menus, IDCMP masks and fonts. |
| **Visual equivalence** | Window-relative pixels match the real OS by **pen index** (not RGB), with a per-scenario tolerance budget. |
| **Behavioural equivalence** | stdout, exit codes, files written and the library call/return trace match the real OS. |
| **App rating** | Each app gets a WINE-AppDB-style rating (Platinum / Gold / Silver / Bronze / Garbage), computed from the three levels above over its scenarios. |

**1.0 release criterion**: 25 real applications rated Gold or better, every rating backed by checked-in reference goldens, and no stubbed system-library LVO left that any corpus app calls.

---

### Scope: AmigaOS, not the Amiga's chips (decided 2026-12-29)

lxa replaces the operating system. It is not meant to become a full Amiga emulator.

- **In scope**: files and the Shell, windows, menus, requesters, fonts, printing, ARexx, and drawing and sound through the system libraries and devices.
- **Out of scope**: programs that need the copper, blitter, sound or timer chips directly. Record them as "use an emulator". The chip support that exists (up to 0.17.24) stays and is kept working, but is not extended.
- **Exception**: a specific program the maintainer wants to run, agreed before the work starts.

Items below marked **out of scope** are kept as a record and are not scheduled.

## Why a New Roadmap — Audit Findings (2026-10)

lxa has a strong core: a 68030 CPU, about 150k lines of library code, a host-side test API with window, gadget and menu introspection plus a text hook, 633 GTest cases and a green suite. The way it was being developed, however, had hit a ceiling:

1. **The expected results never came from a real Amiga.** All 225 m68k test programs check themselves (`PASS:`/`FAIL:`), and the same agent wrote both the expectations and the implementation. A misreading of the RKRM therefore ends up in both, and the tests pass anyway. The few FS-UAE screenshots were taken by hand and inconsistently. One of them (taken with overscan) sent Phases 158b/c in the wrong direction.
2. **The clock is non-deterministic.** VBlank comes from `SIGALRM` (`lxa.c:226`), and timer.device and DateStamp read `gettimeofday`. That is the root cause of flaky tests, of the very generous cycle budgets (AGENTS §6.6), and of goldens that cannot be pixel-exact.
3. **Depth-first and symptom-driven.** A single DPaint dialog produced eight phases (153–158). The rendering defects behind it, such as gadget imagery, bevels and ghosting, should have been found all at once by a systematic gallery compared against the real OS.
4. **Facades break the "no stubs" mandate, and nothing tracks them.**
   - commodities.library, rexxsyslib.library and amigaguide.library are entirely stubbed.
   - There are no datatype classes, and the BOOPSI class set is incomplete (frameiclass, itexticlass, frbuttonclass, groupgclass, fillrectclass, pointerclass are missing).
   - These are absent: lowlevel, nonvolatile and bullet libraries; battclock, misc, potgo and disk resources; and trackdisk I/O.
   - `AttnFlags` hides the FPU, and the chip revision is reported inconsistently (`exec.c:5765` says ECS, `lxa_graphics.c:9314` says AA).
5. **The "100% coverage" mandate cannot be checked.** No gcov, lcov or ROM coverage tooling exists.
6. **The app corpus is thin.** There are 19 apps and only 2 manifests. Meanwhile the reference machine already has about 40 apps installed, MUI among them, plus 1002 unpacked Fred Fish disks at `~/media/sys/amiga/pd/unpacked/fish`.

---

## The Method: Reference-Driven Development (RDD)

```
            ┌──────────── scenario.yaml (one script, two backends) ────────────┐
            ▼                                                                  ▼
   lxa backend (liblxa / pylxa)                         reference backend (FS-UAE + AmigaOS 3.1
   deterministic virtual clock                          + lxaprobe guest agent over serial/TCP)
            │                                                                  │
            └──────────────► snapshot bundle (same schema) ◄───────────────────┘
                 screen.png (pen-indexed) · palette.json · tree.json
                 text.jsonl (Text() hook) · stdout.txt · trace.jsonl
                                    │
                                    ▼
         comparator: 1) tree diff → 2) pen-index pixel diff → 3) Claude vision review
                                    │
                 ┌──────────────────┴───────────────────┐
                 ▼                                      ▼
      finding → root-cause cluster →          reference bundle → checked-in golden
      phase TODO / fix                        + generated GTest regression
```

**Principles** (they become AGENTS.md rules in Phase 200):

1. **Real AmigaOS 3.1 is the oracle.** The RKRM and NDK explain *why* something behaves as it does; the reference machine settles *what* it does. Expected values come from the reference backend.
2. **Compare structure first, then pixels, then use vision.** Vision (attaching captures to Claude) is for triage and for explaining a diff. Every vision finding must be turned into a deterministic tree or pixel assertion before the phase closes.
3. **Breadth before depth.** Sweep many apps shallowly, cluster the divergences by root cause, then fix them in order of how often they occur, not in order of which app was looked at most recently.
4. **Goldens are never edited to match lxa.** A golden comes only from the reference backend. If you believe a golden is wrong, re-capture it on the reference.
5. **Clean-room.** Observe AmigaOS only as a black box: run it, probe it, trace it. Never consult leaked AmigaOS source or Kickstart disassembly for implementation (`~/media/sys/amiga/os/` contains such material; it is off limits). Disassembling *applications* to understand what they call remains allowed (AGENTS §6.20).

### Canonical Reference Configuration

lxa and the reference must present the same machine. Otherwise every diff is just noise (see the 158b/c overscan lesson). The reference is a **high-end machine (decided 2026-10-02)**: an A4000/040 with RTG. There are two display profiles, and every scenario declares which one it uses.

| Property | Reference (FS-UAE) | lxa (Phase 240 done) |
|---|---|---|
| Model / CPU | A4000, 68040 + FPU, Kickstart 3.1 r40.70 (A4000) | 68040 with FPU; AttnFlags `AFF_68040\|AFF_FPU40\|AFF_68881\|AFF_68882`, lxa's own `68040.library`; no MMU (Phase 275) |
| Chipset / memory | AGA, 2 MB chip, 8 MB fast at $07800000, 16 MB Zorro III fast | the same chipset and memory map |
| RTG | `uaegfx` (card driver built into FS-UAE) + Picasso96, 4 MB VRAM | own `Picasso96API.library` (Phases 241–242) |
| OS | **Fresh** Workbench 3.1 (40.42) built from the ADFs in `~/media/sys/amiga/os/3.1/` + `68040.library` + Picasso96 | lxa ROM + `share/lxa/System` |
| Profile `aga` | Workbench on PAL Hires 640×256, 4 colours, OSCAN_TEXT, topaz 8, WB 3.1 default palette and prefs | identical defaults |
| Profile `rtg` | Workbench on a uaegfx mode (e.g. 800×600×8; final mode fixed in Phase 210) | identical defaults once M4 lands |
| Drives | `SYS:` refsys · `APPS:` `../lxa-apps` (read-only) · `LXAREF:` exchange dir | `APPS:` same layout |
| Control | `serial_port = tcp://127.0.0.1:<port>`, Xvfb, warp mode | — |
| Time | real time (warp only skips idle) | deterministic virtual clock, 25 MHz virtual CPU (Phase 201) |

The daily-driver system at `~/media/emu/amiga/FS-UAE/hdd/system` is **not** the reference. Its patches (MuForce, KingCON, SetPatch variants, MUI prefs) would contaminate the results. It stays useful for manual exploration.

**Picasso96 source for the reference**: `/mnt/dagobert-home/media/sys/amiga/apps/Picasso96 Install v1.33 (1997)(T.Abt A.Kneer).adf`. It provides `rtg.library`, `Picasso96API.library`, the `Picasso96` monitor driver and `picture.datatype`. Phase 210 verifies that this version works with FS-UAE's uaegfx; if it does not, the user supplies a newer Picasso96 (2.x).

### AROS code is a reference only (decided 2026-10-10, replaces the 2026-10-02 porting decision)

AROS code must **not** be copied or ported into lxa: its licence (AROS Public License 1.1, MPL-based file-level copyleft) does not fit lxa's MIT licence. AROS may be read to understand a component, but every lxa implementation is lxa's own code, written from the RKRM/NDK and verified against the reference with probes. The earlier ports (BCPL support from Phase 239, the colorwheel/gradientslider/tapedeck classes from Phase 238) are replaced by Phase 245.
- **LGPL code is allowed** (decided 2026-10-10; e.g. the vendored BGUI in `src/bgui`, Regina for ARexx). It keeps its licence headers in its own directory, and `doc/third-party-code.md` plus the README's License section must name every such part as not MIT licensed.
- **Source**: the local snapshot `others/AROS-20231016-source` (`rom/`, `arch/`, `compiler/`) is the reading copy.

---

## Milestone Overview

| Milestone | Theme | Priority class | Phases |
|---|---|---|---|
| **M0** | Foundations: determinism, measurability, docs | Quality | 200–204 |
| **M1** | The Reference Oracle: FS-UAE twin harness | Quality (infrastructure) | 210–216 |
| **M2** | Ground-truth the existing suite + conformance gallery | Quality → Compatibility | 220–224 |
| **M3** | Breadth: app corpus, compat DB, sweeps, trace diff | Compatibility | 230–239, 244 |
| **M4** | RTG / Picasso96 (complete) | Compatibility (reclassified, see M4) | 240–243, 246 |
| **M5** | Close the facades: system-library completeness (own implementations; AROS as a reference only) | Compatibility | 250–259 |
| **M6** | WINE-like desktop integration | New features | 260–265 |
| **M7** | Dev platform, toolkits, performance | New features / Performance | 270–276 |

M0 and M1 are on the critical path: nothing in M2 and later is efficient without them. From M3 on, the milestones form a feedback loop. M3 sweeps show which gaps actually matter, M4 and M5 fix them, and the fixes are verified by re-running the M3 sweeps. M4 and M5 may run in parallel in separate worktrees.

---

## Next Phase

> **M5 — Close the Facades**: Phases **255**, **256** and **259** (in that priority order; they may run in parallel worktrees), then 253, 254 and 257. M0–M4 are complete; in M5, Phase 250 (rexxsyslib.library + ARexx) closed with v0.13.0, Phase 251 (commodities/Exchange, input.device task) with v0.13.1 Phase 252 (BOOPSI class completeness) with v0.14.0 and Phase 258 (asl.library requesters) with v0.17.18.

---

## M0 — Foundations

Complete (Phases 200–204, v0.11.3); see the summary table.

---

## M1 — The Reference Oracle

Complete (Phases 210–216, v0.11.9); see the summary table.

---

## M2 — Ground-Truth the Existing Suite

Complete (Phases 220–225, v0.11.28); see the summary table.

---

## M3 — Breadth: Corpus, Compat DB, Sweeps

Complete (Phases 230–239, 244, v0.11.88); see the summary table.  The Fred Fish residue (`doc/sweeps/2026-10-11-fish-residue3.md`) is owned by Phases 251, 255, 256 and 264.

---

## M4 — RTG / Picasso96 (was legacy 164–166)

**Reclassified from "new feature" to "compatibility"**: PPaint and FinalWriter fail without it, and so does DPaint's "Choose Display Mode" list. The reference profile `rtg` provides the ground truth.

**API reference: PrismRTG** (https://github.com/lainejones/PrismRTG, GPL-3.0-only). It is an independent, from-scratch RTG stack for AmigaOS 3.x with its own `Picasso96API.library` (v2: bitmaps, mode lists, screens, pixel arrays, board data) and `cybergraphics.library` (v41). Its README states that it reproduces P96 function and tag numbers for compatibility, while the implementations are its own. Rules for using it (same as AROS, AGENTS.md §1a rule 5):
- **Read it as documentation only**: LVO layout, tag IDs, structure layouts (`RenderInfo`, RGBFTYPE), and which functions and tags real apps use (MultiView, AWeb). **Never copy or port its code**, because GPL-3.0 does not fit lxa's MIT licence. Every implementation is lxa's own.
- **It is not an oracle.** Where PrismRTG and Picasso96 2.0 on the `rtg` reference profile disagree, the reference wins (rule 1). PrismRTG's documented gaps, such as no picture-in-picture, are not hints about P96 behaviour.
- Its `src/p96sdk` card-driver headers (Individual Computers et al., CC-BY) describe the `.card` and board interface. lxa does not need that interface, because lxa's display backend is the host.

**M4 is complete** (Phases 240–243, 246, v0.12.54): 240 (the A4000/040 with AGA as the reference has it), 241 (RTG display), 242 (Picasso96API.library and cybergraphics.library), 243 (RTG apps and the `rtg` Workbench) and 246 (the P96/CGX residue and the two screen mode requesters); see the summary table.  The remaining RTG divergences recorded in goldens are owned by Phase 256.  RTG is enabled per run (`lxa --rtg`, `LXA_RTG=1`, `lxa_config_t.rtg`); probes marked `rdd: profile rtg` (`tests/probes/rtg/`) run on the `rtg` reference profile.


---

## M5 — Close the Facades (System-Library Completeness)

The order below is provisional. After Phase 231/232 it is re-sorted by how often corpus programs hit each item. AROS may be read as a reference for every item, but the code is lxa's own (see "AROS code is a reference only"). Every phase is verified with conformance probes against the reference (the Phase 222 pattern).

### Phase 253 — datatypes: real class dispatch + WB 3.1 classes
- [ ] C:AddDataTypes (needs the descriptor list; deferred from Phase 221).
- [x] Real class dispatch (`datatypesclass` in the library, classes in `LIBS:datatypes/`) and DataTypes descriptors (`DEVS:DataTypes`) (0.17.31). Open: descriptors with a comparison routine (chunk `DTCD`) are skipped.
- [x] picture and ilbm classes, `AddDTObject`, `RefreshDTObjectA`, `RemoveDTObject`, `DoAsyncLayout` (0.17.31, probes `datatypes/*`).
- [x] text and ascii classes (0.17.32, probes `datatypes/text`, `textwin`, `textmouse`, `textwrap`, `bytes`, `redraw`). A text file is `ascii.datatype` < `text.datatype` < `datatypesclass`.
- [ ] sound, 8svx, animation and anim classes, and printing (`PrintDTObjectA`, `DTM_PRINT`). On 3.1 memory objects of the groups text, sound and animation are `ascii.datatype`, `sound.datatype` and `animation.datatype`; an unusable 8SVX file fails with 2008. Extend probe `datatypes/types` with them.
- [ ] (from Phase 252) MaxonCPP's about window "Über MaxonDev4.0" opens since groupgclass exists, but at 298x163 instead of 3.1's 462x204 and it closes before the snapshot: its size comes from the picture datatype object it adds (`AddDTObject`). Promote `tests/scenarios/apps/maxoncpp-about.yaml` as a golden once it matches.
- [ ] Gate: MultiView-equivalent scenarios (ILBM, text) match the reference. Workbench 3.1's MultiView shows a text and an ILBM as on 3.1 (0.17.32, compared by hand); make it a golden with `wb31: true`. Open there: three short clicks on an arrow scroll a picture 6 rows on lxa and 9 on 3.1.

### Phase 254 — amigaguide.library + amigaguide.datatype
- [ ] Open, display and navigate guides; synchronous and asynchronous APIs. AROS as a reference only, own code.
- [ ] Gate: an app's Help menu opens its guide, matching the reference.

### Phase 255 — Missing libraries, resources & exec/dos slots
- [ ] C:Mount and DOS handler loading (deferred from Phase 221).
- [ ] Libraries: lowlevel, nonvolatile. mathieeesingtrans (0.17.28) and rexxsupport (0.17.29, probe `rexx/support`) are done.
- [ ] ARexx failure level: 3.1 takes it from the Shell's `FailAt` (with `FailAt 9999` a command returning 30 prints no trace), lxa always starts at 10; find out whether RexxMast's or the caller's Shell counts.
- [ ] ARexx rests of 0.17.30 (1,841 scripts compared): `TRACE` does not show `ELSE`, shows an `INTERPRET` clause instead of its text, and `TRACE I` leaves out `>C>` of an assigned stem and the steps of a `DO` index; a `SIGNAL` into a `DO` without `END` is error 30 instead of running on; `LEAVE x y` is error 35 instead of 22; `RANDOM()`/`RANDU()` have another sequence; `PUSH` and `QUEUE` keep their lines when the input is `NIL:`, where 3.1 drops them.
- [ ] An ARexx program takes about 400 KB against 55 KB on 3.1, and a nested function call 3.7 KB against 0.6 KB. Hosts that leave little memory free (Art Department Professional: 2 MB of 10) have room for about three programs at a time.
- [ ] Starting a program takes much longer than on 3.1 in emulated time: `System("Echo 1")` 92 ms against 8 ms, `RX` with a one-line program 233 ms against 19 ms (A4000/040 reference). Find where the time goes.
- [ ] `SER:` and `PAR:` discard what is written and read as empty; connecting them to a host port or file is open. `AUX:` is not there.
- [ ] Transcendental functions against 3.1, 3,000 pseudo-random arguments per function (2026-12-31): mathieeedoubtrans differs in the last bit of up to 4 % of the values, IEEEDPPow in two thirds of them by up to 29 units (3.1 on an FPU is the less exact one). mathtrans: 3.1's software routines are less exact than lxa's (SPSinh, SPTanh, SPSincos and SPAtan from the third digit on for small arguments); decide whether a program needs their errors. SPFieee() gives 0 for values near 1e-20 whose FFP exponent is 0; 3.1 keeps the mantissa.
- [ ] 3.1's own mathieeesingtrans.library runs wild on the Copperline reference without a 68881/68882 (error 8000000B, also on the 68040 without 68040.library): find out whether that is the emulator; its software results are not compared.
- [ ] Resources: battclock, battmem, FileSystem (misc.resource since 237b, disk.resource since 237c, potgo.resource since 237d). SysInfo needs these (Phase 234). Fish 535 SetBatt (A3000 SCSI settings in battery RAM) exits with 'Failed to open "battmem.resource"' where 3.1 on the A4000 reads and prints the bits: probe Read/WriteBattMem of each documented bit range on the reference first.
- [ ] (from Phase 237d) cia.resource timers and ICR interrupts with running CIA timers (Fish GurusGuide cia waits for 10 CIA-B timer A interrupts).
- [ ] exec: `RawIOInit`/`RawMayGetChar`/`RawPutChar` (routed to `lxa.log`), `Child*`, `ObtainQuickVector`, plus `Alert` (logged guru plus host dialog) and the `Cache*` functions (flush the CPU core).
- [ ] dos: `FindSegment`, `AbortPkt`, the remaining `AllocDosObject` types (the DosList and real FileLocks exist since 237c).
- [ ] (from Phase 237) Input() handles with a real `fh_Buf` buffer that Read/FGetC/FGets consume first: Manx `fexecv` copies the command line into `BADDR(fh_Buf)` (Fish Pdc make wrote it over address 0). Probe `dos/inputbuf` first.
- [ ] (from Phase 237) A `workbench.task` resident (FindResident(); GoWB starts it with `CreateProc(.., (rt+42)>>2, ..)`, a seglist at RomTag+42 on 3.1). Probe `exec/residents` first.
- [ ] (from Phase 237) 1.3 BCPL `Run` copies lose the rest of their command line: the background CLI reads only "\n" (Fish YachtC3's `loadproc SOUNDPROC` never starts SOUNDPROC; on 3.1 `loadproc Echo >file hello` writes hello). `lxa_bcpl_cli_start`/`CliInitRun` current input.
- [ ] translator.library: lxa's ROM has a stub (Translate copies the English text) that 3.1 does not have (no translator.library and no narrator.device on WB 3.1: `Version translator.library` says "object not found"). Fish 841 AniMan opens it and runs on, where 3.1 shows "AniMan Requires AmigaDOS 3.0 / Copy voice.library ... translator.library ... narrator.device". Decide: OpenLibrary fails as on 3.1 (ROM space back), or a real translator with narrator.device for 1.x/2.0 speech programs.
  (0.17.23) Programs that have Commodore's originals on their disks now get them, and they speak. Still to decide: without originals, fail as on 3.1 or keep the silent stand-ins. AROS has an own translator and narrator (`workbench/libs/speechcore`, voice and rules from narrator-ts); its licence does not allow the code in lxa.
- [ ] (Fish round 13) Fish 153 HPMan (1988) detaches with `CreateProc("menu", 0, <a hunk of its own seglist>, ..)` and returns 0; the child does `CurrentDir(DupLock(..))` and opens its window. On 3.1 the child never opens a window (no crash, `$RC` 0, nothing on screen after 4 s or 25 s); on lxa it runs. Find out whether the shell's UnLoadSeg of the parent frees the child's hunk on 3.1 (the MemChunk header overwrites its first instructions) and in which order 3.1 runs parent and child after CreateProc; match the order, not the program's bug.
- [ ] (Fish round 14) Fish 435 Labeler `Label`er_V3.0` (M2Amiga Modula-2): 3.1 stops at once with the runtime requester "Runtime Fehler 5 / in module ASC" and lxa runs it (LOAD/SAVE/EDIT/PRINT/QUIT screen). Some call answers differently on the two systems: compare a relay trace (`python3 -m rdd tracediff`, exec+dos first) up to the requester.
- [ ] `Lock("NIL:")` fails on 3.1 with ERROR_DEVICE_NOT_MOUNTED (218; NIL: is no DosList device, only Open() knows it) and returns a lock on lxa (vfs maps NIL: to /dev/null). Check on the reference whether 3.1 also shows the "Please insert volume NIL" requester with a normal pr_WindowPtr before changing it; add the case to probe `dos/lockcon`.
- [ ] commodities.library VOID functions leave values in D0 on 3.1 that lxa does not reproduce yet: EnqueueCxObj (a pointer), InsertCxObj (pred + 20), RemoveCxObj (6), SetFilterIX (2), SetTranslate (5); identify what they are and extend probe `commodities/voidret` (AttachCxObj and ClearCxObjError are done).
- [ ] Fish 646 KCommodity on 3.1 installs its preferences hotkey from the string "timer.device" ("User Preferences-HotKey timer.device could not be installed"), on lxa from "ALT SHIFT P": find on the reference where that string comes from (ReadArgs/tooltype/ENV result, or a program bug) before treating it as an lxa divergence.
- [ ] Deterministic test for MakeScreen()/MakeVPort() loading a replaced `ViewPort.ColorMap` (fixed for Fish 163 Bankn's readme, which matches 3.1 pixel for pixel in a twin capture): a minimal sample (GetColorMap(), ColorTable, swap, MakeScreen(), RethinkDisplay(), four pen bars) never showed its screen in the 3.1 capture even without the swap, MakeScreen() returning 0 and the screen in front; find out why, then add the sample with a GTest of the bar colours.
- [ ] bullet.library (outline fonts) as a separately scoped sub-phase. (from Phase 237e) Fish NewPop opens CGTriumvirate.font 15 (an outline font of WB 3.1) with OpenDiskFont() and quits without it.
- [ ] (from Phase 237e) Open("*") goes to the console task (`pr_ConsoleTask`, a FINDINPUT/FINDOUTPUT packet with the name "*"): with `RUN >file` the console task is the file system, and Open("*") fails (Fish Sushi's SAS/C startup exits with rc 20). Under `LXA_STDIO_FILE` the output handle's fh_Type must then be the file system port. Probe `dos/openstar` first.

- [ ] (from Phase 222) CON:/RAW: options WAIT and SCREEN are ignored (`LXA_UNIMPLEMENTED`); AUTO done in 0.17.8 (probe `dos/conauto`).
- [ ] (from Phase 244) vim-5.3: check whether the CON:/RAW: handler ports of 237d (`dos/conpkt`) let it find its window (`SetWindowTitles("VIM -")`); Open("*") must share the window.
- [ ] (from Phase 240) SysInfo shows "Ramsey rev $F" and "Gary rev $0" on the A4000 reference, "N/A" on lxa: the A4000 gate-array registers are not emulated. Find the registers SysInfo reads with a relay/bus trace of lxa (clean-room: observe, never read Kickstart code), then probe their values on the reference.
- [x] Fred Fish `less` 1.1, 1.2 and 1.3 (`c/less` on many disks) stop with a bus error: not an lxa bug. The program builds its RAW: window name in an 80 byte stack buffer; the name is 80 characters (1.1, 1.2) or 84 (1.3) long, so the closing 0 byte lands on the top byte of the saved frame pointer (1.1, 1.2) or of the return address (1.3). Below 16 MB that byte is 0 already and nothing happens; with fast RAM at $07xxxxxx the address is destroyed, on AmigaOS 3.1 on an A4000 too (Software Failure 8000 0006, 8000 000B). With `lxa --classic` all three versions run. (The earlier note here about reads from unmapped memory was wrong.)
- [ ] (from Phase 234) Re-enable `SysInfoTest.DISABLED_{Memory,Boards,Libraries,Speed}Gadget…` (`sysinfo_gtest.cpp`): SysInfo busy-waits for 60 ticks of CIA-A's time-of-day counter ($BFE801-$BFEA01) and its DRIVES scan walks the DOS device list (exists since 237c - re-check); battclock.resource is missing. Golden `SysInfo/sysinfo-gadgets` records the divergence: SysInfo busy-waits for the TOD counter inside `Forbid()`, so since input.device runs as a task (Phase 251) its page clicks are not processed at all (the main window stays inactive).
### Phase 256 — intuition / graphics / gadtools remaining stubs
- [ ] **Out of scope.** (from Phase 237d) Real copper lists: ActiView and the cprlists MakeVPort()/MrgCop() build (Fish CopDis, GurusGuide copper list them; RadBoogie patches the BPL2PTL/COLOR01 moves of its LOFCprList). GfxBase->copinit exists since Phase 251 (3.1's 192-byte table, probe `graphics/copinit`) but nothing executes it.
- [x] User copper lists that change colours partway down a screen: done in 0.17.13 (`graphics_gtest` `UserCopperList*`, probes `graphics/ucopnoinit`, `graphics/freeucop`; Photon Paint pixel-identical). Only colour registers $180-$1BE are shown; other registers and copper lists written by hand are ignored.
- [ ] SuperBitMap windows outside the visible part: Publisher 1000 opens a WFLG_SUPER_BITMAP|GIMMEZEROZERO window; `ReadPixel()` right of the inner layer's width (x 618..639 of a 640-wide bitmap) returns 0 on 3.1 (the super bitmap) and -1 on lxa. Probe reads and drawing beyond the layer bounds of a SuperBitMap layer, then make graphics clip to the super bitmap instead of the layer.
- [ ] Scribble! 1.0 (2026-12-23): gadget list and scroll bars equal 3.1 after the SetWindowTitles() fix (probe `intuition/titleborder`); left over: the top row of its bottom-border prop gadget (row Height-BorderBottom) is the frame's shine line on 3.1 and the gadget's own row on lxa, and one row of its right-border arrow differs. Its border gadgets are also absent in some 3.1 captures taken a few seconds later: capture both systems at the same event (after a click into the window) before changing the draw order.
- [ ] InstantSlideShow 1.07 (Deluxe Video III bonus disk, custom old-look screen): its two list scroll bars (15x123 AUTOKNOB|FREEVERT prop gadgets, VertBody 0xffff) show a 3-pixel frame and a 1-pixel container gap on lxa, 2 and 2 on 3.1 (screen dump of 2026-12-23). The same gadget drawn by RefreshGList(), NewModifyProp() and ModifyProp() is pixel-identical (probe `intuition/propfull`), so the difference comes from how the program gets it drawn (its requester is open at that time): find the call sequence.
- [ ] System requesters: the trailing empty gadget's image has PlanePick 2 and a non-NULL ImageData on 3.1 (lxa: 0 and NULL); seen in the window dumps of ToolMaker, 3D Options and the 1.x IconEd (collection round 2026-12-23). Private fields, no program known to read them.
- [ ] Twin harness: with `LXA_WB_WINDOW=1` lxa always has a Workbench screen, the reference opens it only when a window needs it. Programs that send their own screen to the back (1985 Boing! demo) or open a Workbench window after their screen (Robo-City) then show a different front screen on the two systems. Make the reference boot open the Workbench first, or compare without the backdrop window.
- [ ] NTSC machine (`lxa --ntsc`, 2026-12-23) leftovers: SUPERHIRES modes of the monitor that is not installed report MaxOScan/VideoOScan MaxX 1295 on 3.1 (lxa: 1303/1327); the host window keeps square pixels (an NTSC 640x200 screen is shown 640x400, as PAL 640x256 is shown 640x512). Run the gallery goldens on an NTSC reference profile.
- [ ] `HOME:` and `CWD:` are mounted read-write on the user's home and launch directory for every run (upstream behaviour). A file manager started on lxa can delete host files there. Add a switch (config and environment) to leave them out or point them elsewhere; the lxa-play launchers remap both to private folders.
- [x] Written `rp->minterms` in the other primitives: done in 0.17.12 (probe `graphics/mintermprims`).
- [ ] Disabled text separators in menus ("-------------", ITEMTEXT|HIGHNONE, not enabled) are text on 3.1, ghosted; lxa draws them as GadTools bars (`_is_separator_menu_item`). The size and place of the Amiga key and check mark are done (0.17.25, probes `intuition/menusym`, `intuition/menubox`).
- [ ] With no window active on the screen under the pointer, lxa opens the menus of the first window that has some; 3.1 opens none. Kept on purpose for programs that forget `WFLG_ACTIVATE`. `IDCMP_MENUVERIFY` does not wait for the reply, so `MENUCANCEL` has no effect.
- [ ] `DisplayAlert` overscan: lxa draws the alert on a 640x256 screen of its own (black, frame and text in $FA2, red for dead-end alerts, blinking frame; test `IntuitionTest.DisplayAlert`); 3.1 draws the frame into the overscan area beyond 640 pixels and shows nothing else on the display. Seen with Aladdin 4D 3.0's "Cannot Locate Hardware Site License".
- [ ] `DisplayBeep` (screen flash plus optional host bell), `MoveScreen` of a screen taller than the display (autoscroll; 3.1 keeps TopEdge >= 0 for screens up to display height, probe `intuition/movescreen`), `ScreenPosition`'s SPOS_MAKEVISIBLE, `ModifyProp` refresh, `RethinkDisplay`, `GT_FilterIMsg`/`GT_PostFilterIMsg`, `LoadView`, `RPTAG_DrawBounds`, layers SuperBitMap sync.
- [ ] Whatever else is in the stub inventory (Phase 203) for these libraries.
- [ ] Screen stacking beyond what the host shows now (a front screen below the top of the display is composed with the screens behind it, `lxa_capture_view()`, `screenstack_gtest`): dragging a screen by its title bar, Left-Amiga+M/N (host key clash: Win+M, Cmd+M), the composed view in rootless mode (the Workbench screen has no host window there), and the gap between screens of other resolutions (measured: two lines for lores non-interlaced, `screenstack_gtest`).
- [ ] Host keyboard: Help has no key on PC/Mac keyboards (only the rare SDL Help key maps; `src/lxa/sdl_keys.c`, `unit_sdl_keys`). The numeric keypad, including `(` `)`, is reachable on keyboards without one through Control+Alt (Control+Option) with the digit row and `- = . / \ [ ]` and Return. Needs an agreed key for Help.
- [ ] (from Phase 237e) Fish AmigaCOMAL (demo and Install) quits after its first OpenWindow() on lxa (BltClear()'s registers are 3.1's since 237e): find the next call whose registers or flags it tests (relay traces change the flags - compare with a probe).
- [ ] (from Phase 237e) Fish vt100 2.6: on the reference it stays with its windows after OpenDiskFont("j132.font") fails, apparently blocked in CloseWindow() after RemTask() of its iconify task; on lxa it closes and exits. Find out what 3.1 does there (probe RemTask() of a task waiting on a window's port, then CloseWindow()).
- [x] (from Phase 240) GTLV_ShowSelected: the string gadget below a listview shows the selected label, set at creation, by GT_SetGadgetAttrs() and by clicks (probe `gadtools/lvclick`). A list hands out no GADGETDOWN and reports the item under the pointer on the GADGETUP, also when the program reset the selection while the button was down: LightRAVE 3.1 recreated its gadgets on the GADGETDOWN lxa passed on and lost every display choice.
- [ ] Ghost pattern phase of a disabled GadTools checkbox: LightRAVE's "Quantize" box (window top 11, gadget at window y 80) starts with 0x1111 on 3.1 and 0x4444 on lxa, whose `lxa_ghost_rect()` aligns the pattern to the screen (Phase 251, Exchange). Probe a disabled checkbox and button in windows at odd and even tops to find what 3.1 aligns it to. (2026-12-25: probe `gadtools/ghostphase`, checkbox, button, string and cycle gadgets at odd and even places in borderless Workbench windows, equals 3.1 in all 32 cases, so the cause is something else in LightRAVE's window or screen.)
- [ ] (from Phase 240) A screen's `RastPort.BitMap` is not `&screen->BitMap` on 3.1 (probe `graphics/bmattr` prints neither; lxa uses the screen's BitMap). Probe what the RastPort's bitmap is (a copy? the same planes?) and match it.
- [ ] (from Phase 240) `palette pen` sweep diffs (`doc/sweeps/owners.yaml`): re-run the sweep after Phase 240's AGA palette and 256-colour pen sharing and fix what remains, per app (ObtainPen/ObtainBestPen order, LoadRGB32 on custom screens).
- [ ] Gate: the stub inventory for intuition, graphics, gadtools and layers is empty.

- [ ] (from Phase 244) DPaintV's Settings/History sub-items ("#?") are 37 wide on 3.1, 21 on lxa (LayoutMenusA with the same labels and font; the reference measures 16 more pixels - find the input with a probe that copies DPaint's NewMenu flags/command strings).
- [ ] Menu box edges in two rare layouts (measured with a variant of probe `intuition/subbox`): sub-items left of their item (LeftEdge -60, width 50) get a box that ends at x 103 on 3.1, where the menu's box begins (lxa: 96); a menu whose items all start at LeftEdge 30 has its box start at x 207 on 3.1 (lxa: 203, the menu's left edge). Sub-menus to the right of or overlapping their item match 3.1 (probe `intuition/subbox`).
- [ ] (from Phase 244) FinalWriter_D's buttons carry GFLG_IMAGEDISABLE on 3.1 (`gadget.flags` 6 vs 0x806); Intuition does not set it (probe `intuition/imagedisable`) - trace which call makes FinalWriter set it.
- [ ] (from Phase 244) SnoopDos: Hotkey title `<invalid>` (commodities `ParseIX`), window 0/256 vs 12/244, the checked "Task priority" item, sub-item width 36 vs 37; AmiBlitz3's window keeps WFLG_WINDOWTICKED at the snapshot.
- [ ] (from Phase 244) A system requester measures its body with the screen RastPort's current font on 3.1 (probe `intuition/reqfont`); with a font other than the screen font its height differs on lxa (+3/+5 instead of +2 for topaz 9) - the probe prints widths only for that case.
- [ ] (from Phase 222) residual divergences recorded in goldens and sweep clusters (`doc/sweeps/owners.yaml`): SimpleGad window title, DevPac Settings gadget texts, AutoRequest `WFLG_VISITOR`, Typeface's BGUI scroller knob, DirectoryOpus pixels; re-promote as they are fixed.
- [ ] (from Phase 222) `BitMapScale()` leaves its own DDA values in `bsa_XDDA`/`bsa_YDDA` on 3.1 (X 1:2 -> -3, 3:5 -> -5, 300:301 -> -342; Y 3:1 -> -5, 7:4 -> -8); another window moving off a GimmeZeroZero window's border redraws all its gadgets on 3.1, not on lxa.
- [ ] (from Phase 243) ProWrite 3.3 (goldens `ProWrite/prowrite-rtg`, aga `apps/prowrite`, ~13 800 px): on lxa its screen title bar and the "Untitled #1" window frame and scroll gadgets are painted over. The relay trace (`graphics:RectFill,SetRast,...`) shows lxa running a different drawing path: SetRast()/RectFill() on a RastPort that later belongs to the window, where 3.1 draws small gadget images into a 20x9 offscreen RastPort. Find the call whose result sends ProWrite down the other path.
- [ ] (from Phase 243) PPaint (golden `ppaint/ppaint-rtg`): its WDRAGGING gadget has GACT_BORDERSNIFF (0x8000) on 3.1, and its paint backdrop window has WFLG_RMBTRAP; 3.1 returns 7 for ReadPixel(0,0) on PPaint's private RastPort (the 1 px brush-cursor diff).
- [ ] (from Phase 243) System requesters (EasyRequest/AutoRequest) on the 1:1 800x600 RTG Workbench are 8 px wider and 9 px higher on 3.1 (goldens `Req/gallery-rtg-*`); asl's screen-mode info window menu (`Asl/gallery-rtg-asl-screenmode-info`, 1159 px vs 583 on aga).
- [ ] (from Phase 243) FinalWriter's toolbar images use other pens on the RTG Workbench (golden `FinalWriter_D/finalwriter-rtg` editor, ~36 000 px), plus the menu item widths (+4) and sub-menu lefts (+1/+2) seen on aga.
- [ ] (from Phase 246) Menus of a window on the 8-bit RTG Workbench (goldens `RtgReq/gallery-rtg-*req` menu0, ~3 400 px): 3.1 highlights the selected title as black on white where lxa complements all 8 planes (green/blue), and the classic-look bar separator of a GTMN_NewLookMenus=FALSE strip is pen 0 on 3.1, black on lxa; the Workbench icons are missing in lxa's screen snapshot.  Probe the complement (title and item highlight) on an 8-bit screen.
- [x] Bold-italic console text (Fish 597 FloatIcon): done in 0.17.12 (probe `console/styleedge`).
- [ ] VP_HIDE of native screens: 3.1 sets it on a screen when a screen in front starts at or above its top (a 320x200 screen opened in front at TopEdge 0 hides a 640x256 one behind it) and clears it when the screen comes forward; lxa sets it only for SCREENBEHIND/SA_Behind and for RTG. Recompute it for every native screen after OpenScreen, CloseScreen, ScreenToFront/Back, ScreenDepth and MoveScreen; extend probe `intuition/screenbehind` (the case was left out of it in the Fish round-11 fix).
- [ ] Fish 702 A-Gene (GFA-Basic): pen 3 is (6,E,B) on 3.1 and stays at the Workbench's (6,8,B) on lxa; a relay trace of the run shows no colour, text or drawing call at all (only OpenScreen/OpenWindow/ClearScreen/RefreshWindowFrame), so GFA-Basic reaches graphics without going through the library vectors or pokes the ColorMap/copper. Find the write (watch the screen's ColorMap and $DFF186), then probe it.
- [x] (Fish round 23) GadTools PALETTE_KIND layout: done in 0.17.5 (probe `gadtools/palettegrid`).
- [x] (Fish round 23) GadTools LISTVIEW_KIND joined to a string gadget: done in 0.17.5 (probe `gadtools/lvstring`).
- [x] (Fish rounds 21, 23, 40) TRAP handlers written straight into the vector table at $80: done in 0.17.15 (probe `exec/trapvector`; Fish 937 Knit pixel-identical). Fish 324 Tetris and Fish 617 Revenge now run theirs and go on to drive the hardware directly, which is out of scope.
- [x] (Fish rounds 38-40) Swapped screen bitmaps, screen buffers, `RemakeDisplay()`, backdrop windows, string gadgets with a StringExtend, GadTools arrows: done in 0.17.15 (see README).
- [x] (Fish round 39) Fish 90 PrtDrvGen reads a 41 KB file byte by byte: `lxa --fast-disk` since 0.17.16; its Workbench colours (`SetPrefs()`, probe `intuition/setprefs`) too.
- [ ] (Fish round 39) The default cost of a one byte `Read()` (1.8 ms, measured on the FS-UAE directory drive, probe `dos/iotime`) is too high for a hard disk partition: PrtDrvGen's index takes over a minute, on the Copperline A4000 less than 25 s. Measure it on a partition.
- [ ] (Fish round 40) Fish 180 NoVirus draws a line into its title bar right after OpenWindow(): 3.1 activates the window later (input.device) and redraws the title over it, lxa activates it inside OpenWindow().
- [x] (Fish rounds 38, 41) Fish 739/853 IconAuthor and Fish 761 InstallMaster stop on 3.1 because it cannot create some gadgets. 3.1 refuses STRING_KIND and INTEGER_KIND when the font of `ng_TextAttr` is not available, and every kind without a VisualInfo (measured; not proven to be the reason for these two). lxa creates them on purpose, so that such programs run.
- [x] (Fish rounds 41-43) `LoadView()`, VSprites, double-buffered Bobs, `Flood()` without TmpRas, `MatchNext()` into a plain directory, tasks without a type, console RastPort: done in 0.17.17 (see README).
- [x] (Fish rounds 44-46) reqtools' requester frames, requesters on interlaced screens, title lengths, `SPOS_MAKEVISIBLE`, `*` and CONSOLE: in CON: windows, blits past the source's edge, the speed of `Text()` and `Draw()`: done in 0.17.19 (see README).
- [x] (Fish rounds 43, 44) The emulated speed of pens, dots, `RectFill()`, patterns, masks, `AreaEnd()` and `Flood()`: done in 0.17.20 (probe `graphics/filltime`).
- [ ] (Fish round 42) VSprites in a View of the program's own are placed relative to the first ViewPort only, and are always in front of the simple sprites.
- [ ] **Out of scope.** (Fish round 42) Programs that write their copper list straight to $DFF080 (Fish 835 plasma.dark, Fish 269 RadBoogie) show nothing: the host could run that list the way it runs a View's (`display_view_field()`).
- [ ] (Fish round 41) Fish 106 FuncKey: "Resident" says YES on lxa, NO on 3.1.
- [x] (0.17.21) System calls the AROS test programs make and no probe did, first part: variables, dates, file handles, notification, task exceptions, software interrupts, `MakeLibrary()`, clip regions, backfill hooks, `WeighTAMatch()` (see README).
- [x] (0.17.22) The same, second part, with ideas from the vamos change log: file system packets, record locks, hard links, CLI names, layer locks, `SortLayerCR()`, pointers, device and library lists, timer commands (see README). `DrawIconState()` is not in 3.1.
- [ ] (0.17.22) Links as 3.1 shows them: a hard link has its own entry type (-4, directories 4) and a lock on it names the original; hard links to directories; soft links on Windows (`MakeLink()` answers `ERROR_NOT_IMPLEMENTED`). lxa makes links of the host.
- [ ] (0.17.22) `Relabel()` of a disk (`ACTION_RENAME_DISK`) and `SetOwner()` on a FastFileSystem disk answer "not known" in lxa; both work on 3.1.
- [ ] (0.17.22) `InternalLoadSeg()` ignores the overlay table and stack arguments (programs with overlays load through `LoadSeg()`), and no probe compares it, `Alert()` and `GetSegListInfo()` with 3.1. Then AROS' `arch/m68k-amiga`, for ideas.
- [ ] **Out of scope.** (0.17.24) Sound: ADKCON modulation and AUDxDAT are ignored; audio.device ends a sound at the next vertical blank, up to 20 ms late. CIA: the ports, the serial register and the TOD alarm are not emulated.
- [ ] **Out of scope.** (0.17.24) Fish 269 RadBoogie: searches the copper list of the front screen (`ViewPort`/`View` LOFCprList) for the BPL2PTL and COLOR01 moves to patch them, and quits with "couldn't get copper": lxa's copper lists do not hold the display's own instructions.
- [ ] (0.17.21) `realtime.library` (a disk library of 3.1) does not exist in lxa.
- [ ] (0.17.21) Layer backfill hooks: lxa passes a copy of the layer's RastPort, 3.1 the RastPort itself (probe `layers/hooks` does not print it). A successful `Write()` through a MODE_OLDFILE handle of a FastFileSystem disk leaves `IoErr()` -1 on 3.1, 0 on lxa.
- [ ] (0.17.20) The time charged for copies (`BltBitMap()`, `ClipBlit()`, `ScrollRaster()`, `SetRast()` without a layer) was measured on FS-UAE, whose blitter finishes at once. On the cycle-exact Copperline A4000 a call has a smaller fixed cost and about 1.2 us per plane word: `ClipBlit()` 16x16 248 us (lxa 791), 160x50x4 2.9 ms (0.8), `ScrollRaster()` 240x110x4 8.1 ms (1.3); probe `graphics/rptime` gives 8-16 ms there for 320x200x2 instead of 0.5-1. Decide which machine is the reference for it.
- [ ] (0.17.20) Mask corners of `BltPattern()` on 3.1 that lxa does not have: a mask with fewer words than the rectangle covers in the bitmap is not cut off at xMax (its last word is drawn whole); a dot or two differ where a ClipRect ends inside a word (probe `graphics/fillmix` with other window edges, `-DSTEP`).
- [ ] **Out of scope.** (Fish round 40) Fish 937 WhereK (AMOS) shows only an empty title bar: AMOS programs build their own copper list. Same class as the programs that drive the chips directly.
- [x] (Fish round 25) Hardware sprites 1-7 on the display: done in 0.17.14 (`graphics_gtest` `Sprites*`, probes `graphics/spritepos`, `graphics/spriteslots`; Fish 268 SpriteAdjust pixel-identical).
- [ ] Sprites leftovers: rootless windows of the Workbench show none; a sprite that starts three or more lines above the display shows the data that follows it in memory on 3.1 (lxa: its own image); the Copperline reference ignores the half-pixel bits 3.1 writes into the control word, lxa honours them (check on a real AGA machine).
- [ ] (Fish round 26) GadTools slider level with `GTSL_Justification` but without `GTSL_MaxPixelLen` (probe `gadtools/sliderlevel` measured it before those cases were taken out): 3.1 keeps the field as wide as the text, takes the justification offset from `GTSL_MaxLevelLen` x font width and clips at the field's right end - GTJ_CENTER with length 5 shows "14" at -11..-3, GTJ_RIGHT shows nothing left of the slider, PLACETEXT_RIGHT + GTJ_RIGHT shows it at 152..165. lxa draws the text unjustified. (Fish 928 MiserPrint itself is pixel-identical since 0.17.11.)
- [ ] **Out of scope.** (Fish round 25) Fish 958 Test Maker: `SetRGB4(vp, 0, 1, 1, 0x80000001)` gives (17,17,25) on the 3.1 screen although the ColorMap reads back 0x111/0x11111111 (probe `graphics/setrgb4wide`): the copper list's low-nibble word takes bits from above the low byte. lxa shows (17,17,17). Only matters with a copper-level display.
- [x] (Fish round 24) console.device cursor of an inactive window: done in 0.17.5 (probe `console/inactivecursor`).
- [x] (Fish round 35) Fish 668 Textra, scroll bar knobs without a free axis: done in 0.17.11 (probe `intuition/propnofree`).
- [x] (Fish round 34) Fish 421 EZAsm `window`, plain Workbench bitplanes in classic mode: done in 0.17.11 (`graphics/bmattr.classic.ref.out`).
- [x] (Fish round 24) Fish 346 CassEti, Intuition's clock and the console's bitplanes: done in 0.17.11 (probes `intuition/basetime`, `console/planes`).
- [x] (Fish round 29) Fish 514 GearCalc, border lines over gadgets: done in 0.17.6 (probe `intuition/borderorder`).
- [x] (Fish round 29) Fish 40 Ahost, cursor when console.device opens: done in 0.17.6 (probe `console/opencursor`).
### Phase 257 — Locale catalogs & non-English apps
- [ ] Real `OpenCatalog` with `LOCALE:` catalogs and language prefs, verified with German-language apps (MaxonBASIC, FinalWriter_D) on a reference with a German locale.


### Phase 259 — Gadget-class and window-chrome pixel parity
**Class**: Compatibility (residue of Phase 252; event sequences already match 3.1).
- [ ] colorwheel.gadget: the hue lxa computes from a pointer position differs from 3.1 by up to 0x11 per 16 bits (golden `GadClassInput/interactive-gadclass_input`, stdout: 0x2243 vs 0x224C, 0x970B vs 0x970A, 0xDA3A vs 0xDA4B); lxa's wheel rendering and knob erase differ by 71/182 pixels (snapshots start/after). Probe the hue of a grid of points on the reference (`WHEEL_Hue` after a click) and fit the mapping.
- [ ] Old-look window size gadget: on 3.1 the leftmost column of the image (rows 1-8) shows the border pen in a window, while the image drawn alone (probe `intuition/sysiscaled`) has pen 0 there (golden `Screen/gallery-screen-old`, 8 pixels at x = Width-18). Probe a sizing window on an old-look screen with several BorderRight values to find out what draws over the column.
- [ ] Re-sweep ACE, AmiBlitz3, MaxonCPP and SnoopDos (`python3 -m rdd compat`): the Phase 244 clusters `gadget.(type|count)` and "Text() strings missing" (`doc/sweeps/owners.yaml`, `apps/compat.yaml`) were caused by the BOOPSI classes Phase 252 completed; fix what remains or re-own it.
- [ ] Screen depth gadget on a 16-colour custom screen (VistaPro, 640x400x4 with its own palette, start screen): 3.1 draws the gadget's front box filled black, lxa outlines it (~100 pixels, the only difference left on that screen since the CUSTOMBITMAP and SELECTED-imagery fixes of 2026-12-23). Probe the screen depth gadget's pens on custom screens of depth 2..4 with non-default palettes.
- [ ] `GACT_ACTIVEGADGET`: 3.1 sets this bit in the `Activation` of the active gadget and clears it afterwards; lxa never sets it (masked out in the asl probes).
- [ ] Check marks of scaled checkboxes that are not 26 pixels wide are stretched from the 26 pixel ones; 3.1 draws each width from a polygon (`gadtools/checkscale` covers 26 only).
- [ ] Gate: both goldens without pixel or stdout budget.
---

## M6 — WINE-like Desktop Integration (New Features)

### Phase 260 — Launch UX & app prefixes
- [ ] Register `binfmt_misc` for hunk executables (magic `0x000003F3`), so `./MyAmigaApp` just runs.
- [ ] `.desktop` launcher generation.
- [ ] Layered environments (decided 2026-12-22): a shared base of standard Amiga files (Workbench fonts, the 3.1 disk libraries a user owns, prefs) used by every program, plus a per-app overlay - the app's folder, optionally with a manifest - that adds or overrides fonts, libraries, assigns, devices and prefs and can preserve a complete original environment (e.g. a whole Video Toaster tree for LightWave). The overlay is searched first. This is the per-app "prefix" (the counterpart of `WINEPREFIX`) built from manifests.
- [x] Log of missing things: libraries (not found, too old, refused to open, not a library), devices (not found, unit refused), fonts (not found, other size used) and unknown volumes/assigns are recorded with a count and the task that asked first, the first time in `lxa.log`, as a summary at the end of the run, and through `lxa_get_missing_log()` / pylxa `Lxa.missing()` (`src/lxa/lxa_missing.c`, `EMU_CALL_MISSING`; test `MissingLogTest`, sample `Tests/Exec/MissingProbe`). Use it to build an app's install folder iteratively.
- [x] A program's own `fonts/` drawer is added to `FONTS:` like its `libs/`, `c/`, `s/`, `devs/`, `l/`, `gadgets/` drawers.
- [x] Application manifest, step 1 (decided 2026-12-22): each run's missing list is merged into the app's manifest (`app.json`, schema `lxa-app/1`, a `missing` list kept across runs) by `tools/rdd/appmanifest.py` (`merge`, `show`, `set` - tests `tests/rdd/test_appmanifest.py`). Items are `open`, `ignored` (optional things a program probes for, with a note) or `resolved`; decisions survive later runs, a resolved item that is missing again is reopened, and `seen_last_run` tells which items the last run asked for (an item is never resolved automatically: the run may not have reached the code that asks). lxa writes a run's list as JSON (`lxa-missing/1`) with `LXA_MISSING_JSON=<file>` or `lxa_write_missing_json()` / pylxa `Lxa.write_missing_json()`.
- [ ] Step 2: where an application's layer lives on disk (its folder, the manifest, the overlay drawers `Libs/`, `Fonts/`, `Devs/`, `C/`, `S/`, `Prefs/`) and the shared base folder; lxa sets both up from the manifest (entry point, assigns, extra drives) instead of launcher scripts.
- [ ] Step 3: a GUI over the manifest: for each open item locate the file in folders the user registers (their disk copies), copy it into the app's layer or the shared base, mark it ignored or resolved. Fonts only: an optional substitute or a scaled topaz, always reported. Third-party libraries are never imitated (AGENTS.md section 1): the GUI finds and copies the real file.
- [ ] Step 4: the launchers (and later `lxa` itself) start an application from its manifest.
- [ ] Installing into a layer (learned from Caligari24, 2026-12-22): an application's own installer (Commodore Installer 1.6 here, run under lxa from its disks) shows what the application needs from the shared system - it put three libraries into `LIBS:`, a font into `FONTS:` and twelve assigns into `S:user-startup`, next to 135 files in its own drawer. Run installers with the app's layer as the writable top of `LIBS:`, `FONTS:`, `DEVS:`, `S:` (and `C:`, `L:`), so those files land in the layer instead of the shared base, and turn the `S:user-startup` block into the manifest's `assigns`. `Stack` and similar CLI settings an app's documentation demands go into the manifest too (Caligari24 refuses to start with less than 30000 bytes on 3.1). Prototype: `C:\code\lxa-play\app.py` with the layer `apps\caligari` (made by hand from one install run).
- [ ] Missing files that are not libraries, fonts or volumes (a drawer such as `VT35:TIO/Converters`, a prefs file): report the failed Open/Lock of names inside known assigns without flooding the log with the probes programs make on purpose.
- [ ] Volume model: every host path must belong to a volume. Today `ParentDir()` from an assign that lies outside all drives walks up to a bogus `home:` volume (FinalWriter builds its font path this way), so `HOME:` cannot simply be pointed elsewhere. Add a fallback root volume and isolate `HOME:` in test prefixes.

### Phase 261 — Host clipboard bridge
- [ ] C:ConClip (console copy/paste through clipboard.device), ruled out of Phase 221 until the console has clipboard support.
- [ ] clipboard.device unit 0 ↔ host clipboard (IFF FTXT ↔ UTF-8, with Latin-1 mapping).

### Phase 262 — Disk images
- [ ] Mount ADF/HDF read-only as DOS volumes on the host side, then trackdisk.device on top of ADF images (it does no I/O today).

### Phase 263 — Rootless polish
- [ ] Host window decorations policy, HiDPI integer scaling, AppWindow drag-and-drop from the host file manager, AppIcon → host tray.

### Phase 264 — Workbench
- [ ] C:LoadWB (deferred from Phase 221). The harnesses already open LoadWB's backdrop window (`LXA_WB_WINDOW`, Phase 238); its desktop icons are missing. (from Phase 237e) Fish Dk x2 scan the Workbench screen's pixels for the disk icons and quit without them.
- [ ] Drawer icons (`.info`) for lxa's system partition: the reference's SYS: root holds 8 (DOpus lists them; `dopus-startup`/`dopus-select` scroller-knob ignore regions).
- [ ] (from Phase 240) DOpus' status line: the free CHIP/FAST/TOTAL amounts and the clock differ by what the reference's Workbench and lxaprobe hold and by its boot time (`dopus-startup`/`dopus-select` status-line ignore regions). Decide with the harness Workbench whether these become comparable or stay ignored with this phase as owner.
- [ ] Decide the scope: a hosted `LoadWB` desktop versus relying on the host desktop. If a desktop is in scope, write lxa's own (AROS Wanderer as a reference only).

### Phase 265 — Audio validation (was legacy 169)
- [ ] Observable audio output (a captured sample buffer), checked against an audio-using app scenario on the reference.

---

## M7 — Dev Platform, Toolkits, Performance

### Phase 270 — External process emulation + DOS output capture (was legacy 167)
- [ ] Real m68k subprocesses for `CreateProc`/`Execute`/`SystemTags` with output capture, for the compile and run workflows of DevPac, ASM-One, BlitzBasic and KickPascal. Each workflow is validated against the reference.

### Phase 271 — MUI hosting (was legacy 170)
- [ ] The real `muimaster.library` (present on the reference machine; the user supplies the binary). Audit BOOPSI against MUI's needs. Gate: an MUI app's main window matches the reference tree.

### Phase 272 — ReAction / ClassAct hosting (was legacy 171)
- [ ] Needs an OS 3.9 reference profile (the user has AmigaOS 3.9 media). Add a second refsys profile.

### Phase 273 — OS 3.2 / 3.9 API levels
- [ ] Decide one rule for post-3.1 (V44-V47) extensions lxa already has: Phase 220 removed input.device `IND_ADDEVENT` (V47) to match 3.1, but kept console scrollback, icon/workbench V44, layers V45 and diskfont V45 calls as `lxa_only` tests. Either all stay (gated by version) or all go.
- [ ] Per-version reference profiles. Decide which V44+/V47 functions lxa exposes; the gadtools V47 stubs are an early instance.

- [ ] (from Phase 222) diskfont, locale, icon and workbench report V44-V47 where 3.1 has V40; 3.1 ships older mathtrans/mathieeedoub*/rexxsyslib (V36-V38): decide per API level. rexxsyslib (Phase 250) implements the 3.1 function set only; the V45 additions (`LockRexxBase`/`UnlockRexxBase` already exist) belong to this decision.
### Phase 274 — Performance (was legacy 163)
- [ ] With deterministic time, wall time becomes measurable per scenario. Profile host overhead with `--profile` and set budgets per scenario.
- [ ] **Emulated-cycle cost of ROM rendering** (found in Phase 201; every ROM cycle is now emulated time): an open menu re-renders all items on every VBlank (~80–500 K cycles per item); `RectFill`/`SetPixelDirect` and `Text()` still work pixel by pixel (~37 K cycles per character including menu overhead). Make rendering row/word based and repaint only the changed highlight. Measure with `lxa_get_idle_cycles()` and PC sampling (`tools/rom_symbolize.py`).

### Phase 275 — CPU core evaluation (was legacy 172)
- [ ] Moira or JIT, considered only once host overhead is no longer dominant.
- [ ] (from Phase 240) The 68040 MMU: on the reference 68040.library/SetPatch enable it (TC = $8000, SysInfo "68040 (IN USE)", VBR at $07820CA4 allocated then); lxa reports TC 0 and keeps its VBR at the start of fast RAM. Musashi has no 68040 MMU; the probe `exec/machine` leaves TC out until a core has one.

### Phase 276 — Developer experience
- [ ] Host-side debugging of m68k apps: a gdb stub on Musashi, and symbol loading from hunk debug info.
- [ ] Together these make lxa the "viable development platform" from the original vision.

---

## Scoreboard (updated at every milestone)

| Metric | Baseline (v0.10.13) | M1 target | 1.0 target |
|---|---|---|---|
| Apps catalogued / rated Gold+ | 19 / unrated | 19 / measured | 40 / 25 |
| Scenarios with reference goldens | 0 | 4 | 300+ |
| Test programs validated on real OS | 0 / 225 | — | 225 / 225 |
| Stubbed system-library LVOs (Phase 203 inventory) | 85 stub + 39 partial + 117 without implementation (v0.11.1) | measured | 0 used by the corpus |
| Line coverage (host + ROM) | ROM 82.9 % / host 40.8 % (v0.14.0, Phase 252; v0.11.0: 77.3 % / 32.6 %) | measured | never decreasing |
| Flaky-test rate (20× runs) | 0 / 20 under load (v0.11.0) | 0 | 0 |
| Full-suite wall time `-j16` | 22 s (v0.11.0; was 110 s) | ≤145 s | ≤120 s |

---

## Roadmap Policy (unchanged in spirit)

1. **Priority order**: Quality → Amiga compatibility → Performance → New features. RDD infrastructure counts as Quality.
2. **No pooling sections.** Every issue is either a TODO in an existing phase with the same root cause or a new numbered phase with a test gate. The compat DB links divergences to phase numbers; it is not a backlog.
3. **`DISABLED_` tests and failing goldens** must each be the objective of a scheduled phase.
4. **Completed phases** collapse to one row in the summary table below.
5. **Length budget**: about 600 lines. Put deep detail in skills and `doc/`.
6. **Decisions for the user** stay marked in their phase until the user decides.

---

## Completed Phases (Summary)

| Phase | Title | Version |
|---|---|---|
| 1–159c | Legacy era: core emulator, exec/dos/graphics/intuition/layers/gadtools/etc., host test API, 19-app driver suite. See `doc/roadmap-legacy.md` and git history. | ≤ v0.10.14 |
| 200 | Roadmap & agent-docs reset: AGENTS.md for Claude Code + RDD/clean-room rules, workflow skill de-pooled, stale stub comments removed, `apps/README.md` manifest rule. | v0.10.15 |
| 201 | Deterministic virtual time: cycle-derived VBlank/timer/DateStamp (`lxa_vclock.c`, 25 MHz virtual CPU, idle skipping), emulated-time timeouts (`EmuDeadline`), real `WaitTOF`, ReadEClock overflow fix, host stdin detached under liblxa, 38 hot-path LPRINTFs demoted, ROM built for 68020, faster `Text`/`memset`/`CopyMem`. Suite 110 s → 22 s, 20/20 runs under load green. | v0.11.0 |
| 202 | Measurable coverage: ROM PC-bitmap coverage + disk-library vector coverage (`LXA_ROM_COVERAGE`), host gcov (`-DLXA_COVERAGE=ON`), `make coverage` → merged lcov + HTML, per-LVO table `doc/coverage/lvo-coverage.md`. Baseline: ROM 77.3 %, host 32.6 %, 787 LVOs tested. | v0.11.0 |
| 203 | Stub telemetry: `LXA_UNIMPLEMENTED` → EMU_CALL_UNIMPLEMENTED for every stub/partial/private slot/empty exec vector (173 sites), `lxa_get_unimplemented_log()`, `lxa.log` summary, `--strict-unimplemented` (exit 125, stubs only), `tools/stub_inventory.py` → `doc/stub-inventory.md` (+117 LVOs without implementation); empty vectors/private slots no longer halt the emulator; console unknown commands return IOERR_NOCMD. | v0.11.1 |
| 204 | Menu/input scripting API: `lxa_select_menu_path()`, `lxa_find_menu_path()`, `lxa_get_menu_rect()` (live MenuStrip geometry), non-atomic `lxa_inject_drag_begin/_step/_end`, `lxa_get_qualifier_state()`; Intuition now opens menus on a menu-button press over the screen bar with no window under the pointer; MaxonBASIC/KickPascal/ASM-One menu tests migrated; `MenuPixelStateDuringDrag`. | v0.11.3 |
| 210 | Reference system builder: `tools/refsys/` (`build_refsys.sh` fresh WB 3.1 + 68040.library, profiles `aga`/`rtg` with Picasso96 2.0 + uaegfx; `refctl` boot/ping/shot/stop with per-instance Xvfb, TCP serial, fresh SYS copy). Boot to Workbench 1.6 s, 10/10 boot+ping, 8 parallel instances. | v0.11.2 |
| 211 | `lxaprobe` guest agent (`tools/refsys/agent/`): serial line protocol (PING, RUN, WAIT_WINDOW, WAIT_IDLE, DUMP_TREE lxa-tree/1, SNAP pen-index, MOVE/CLICK/PRESS/RELEASE/KEY/TYPE/MENU via input.device, Text() hook, SetFunction TRACE relay, MODES, QUIT with survivor/memory check, SETCLOCK); `rtg` profile Workbench on uaegfx 800×600×8; `refsys_selftest` ctest (Clock scenario). | v0.11.4 |
| 212 | Snapshot bundle schema & lxa parity: `doc/rdd-snapshot.md` (lxa-bundle/1, lxa-tree/1, LXASNAP1) with JSON Schemas; liblxa `lxa_dump_tree_json`, `lxa_capture_{screen,window}_indexed`, `lxa_text_log_*` (NDK offsets generated by `tools/gen_ndk_offsets.py`); `liblxa.so` + `tools/rdd/pylxa.py`; `tools/rdd/bundle.py`; host objects crossed into emulated memory as 32-bit handles (fixes PIE processes); ctest `rdd_python`. | v0.11.5 |
| 213 | Scenario DSL & twin runner: `tools/rdd` (`python3 -m rdd run … --backend lxa\|ref\|both`), YAML steps launch/wait_window/wait_idle/frames/click/menu/type/key/snapshot/quit, gadget clicks resolved from each backend's own tree, reference instance pool + result cache, manifests moved into `apps/<App>.json`; starter scenarios cli-helloworld, simplegtgadget, dpaintv-startup, dopus-startup on both backends. Fixes found on the way: lxa idle detection ignored the running task, `ActiveScreen` not updated by `ActivateWindow`, agent RUN command name, TRACE string arguments. | v0.11.6 |
| 214 | Comparator, report & vision review: `tools/rdd/compare.py` (tree diff with ignore list and GadgetID pairing, pen-index pixel diff with 16 px heat-map regions, palette/Text()/stdout), `python3 -m rdd report` (composite lxa \| reference \| diff ×2 with grid, HTML, `compare-summary.json`), `findings.yaml` format + validator, skill `rdd-review`; dry run `doc/findings/2026-10-02-starter.yaml` (7 findings, routed to Phases 222–224). | v0.11.7 |
| 215 | Golden promotion: `python3 -m rdd promote <scenario> --phase N` copies reference bundles to `tests/golden/<app>/<scenario>/` with a ratchet (known tree diffs + pixel budget + known size, each owned by a phase); `rdd golden` replays on lxa (fail on new divergence, `tighten` on improvement); one CTest per golden (label `golden`, DISABLED only via `golden.json`, `golden_lint` checks owning phases). 6 goldens (HelloWorld, SimpleGad, SimpleGTGadget, GadToolsGadgets, DOpus, DPaint V); an injected 1 px GadTools label shift fails `gadtoolsgadgets`. Python goldens instead of generated GTests: the scenario replay lives in pylxa. | v0.11.8 |
| 216 | RDD skills & loop: skills `rdd-reference`, `compat-sweep` (parallel per-app triage in worktrees, coordinator clustering); `python3 -m rdd cluster` (mechanical tree-diff clusters with bit-level flag signatures and folded geometry + reviewed findings; owners from golden ratchets, findings and roadmap text; phase stubs for unowned clusters in ≥ 2 scenarios); `python3 -m rdd loop` (run → report → goldens → cluster → sweep report, non-zero on golden regression or unowned cluster). First loop: `doc/sweeps/2026-10-02-loop.md`, 6 scenarios, 6/6 goldens pass, 0 unowned multi-app clusters (no stubs). Compat-DB refresh moved to Phase 230. | v0.11.9 |
| 220 | All m68k test programs run on real AmigaOS 3.1 (`python3 -m rdd suite-ref`: batched reference runs with `WAIT_EXIT`, `SYS:Tests` overlay, crash/hang detection, per-binary cache): 236 programs → 197 identical on both, 26 `lxa_only` and 13 `interactive` (owned by Phase 224) in `tests/ref_suite.yaml`; 196 `expected.ref.out` captured from the reference and checked by CTest `ref_expected_outputs_*`. Six parallel triage agents fixed the tests that encoded lxa guesses and the lxa behaviour they hid (dos: error codes, locks, Seek/Close, ParsePattern, ReadArgs, IoErr rules, Execute/C:Execute, AddSegment; exec: signals, RawDoFmt, vblank servers, CIA, trap convention + held tasks; graphics: InitBitMap/RastPort flags, draw modes, regions, sprites/GELs, display database; intuition/gadtools/BOOPSI/icon/iffparse/datatypes; devices: timer, clipboard, gameport, ramdrive, parallel/printer, console CSI/SGR, layers scrolling/damage). | v0.11.13 |
| 221 | C: commands & Shell parity: 11 shell scripts (`tests/shell_parity/`, runner `SYS:Tests/ShellParity/Run`) produce output identical to WB 3.1's commands (`.ref.out` from the reference, checked by `ref_expected_outputs`). Shell rewritten after the 3.1 shell (commands run in-process via `RunCommand`, vars/backticks/aliases/redirection, internal commands, If/Skip/Lab/FailAt); dos `ReadArgs` rewrite, in-process `RunCommand`/`System`, `MatchFirst` recursion, date strings, 3.1 fault texts, `NameFromLock` volume names, protection bits in xattrs; List/Dir/Type/Copy/Delete/Rename/Protect/Filenote/MakeDir/Join/Search/Sort/Eval/Wait/Date/Version/Status/Avail/Info/Assign/Execute rewritten to 3.1 output; new Which, SetDate, AddBuffers, CPU, DiskChange, IconX, LoadResource, Lock, Relabel, RequestFile, SetFont, SetKeyboard, SetPatch, version.library 40.42. Decision table `doc/c-commands.md` (Ed/Edit/hardware tools out of scope; ConClip/AddDataTypes/Mount/IPrefs/LoadWB owned by Phases 261/253/255/236/264). | v0.11.14 |
| 222 | API conformance probes ("WINE tests"): ~60 reference probes over exec, dos, utility, graphics, layers, intuition, gadtools, locale, keymap, iffparse, icon, diskfont, clipboard (ReadArgs, dos buffering, GELs/copper, PaletteExtra, VideoControl, Text/areas/blits/flood, ClipRects/damage/backfill, window/screen/requester geometry, every GadTools kind, CON: options, InitResident, library versions), interactive programs validated by scenario; `rdd suite-ref` binary-safe. Leftovers owned by 238/255/256/273. | v0.11.28 |
| 223 | Rendering conformance gallery: starter cluster fixed (Workbench `WBorTop` 2, pen 3 = 102,136,187, FILLPEN title bars with full borders, display ID = requested mode, MenuH/VBorder 4/2, system gadget types/order/geometry/imagery incl. drag gadget, menu drop-down position and rendering, EasyRequest layout, sysiclass/frameiclass/DrawBevelBox imagery, GadTools 3.1 geometry/imagery per kind, NewScreen/NewWindow extension tags, public-screen and visitor rules, default window placement); 7 gallery samples (`tests/gallery/`), 15 gallery goldens, `python3 -m rdd gallery`; existing goldens re-promoted (DirectoryOpus 64157→25245 px with an owned ignore region, SimpleGad 10843→1057). Remaining text-only diffs owned by Phase 225, internals by 222d/e, old-look images by 252. | v0.11.15 |
| 224 | Legacy app tests reference-validated: goldens for DPaint (startup after its 4 s ownership splash, Screen Format), Devpac (startup, typing, Settings), DOpus, Typeface (main + Preview); five pixel-count heuristic tests retired; interactive test programs replayed on AmigaOS 3.1 through lxaprobe input (console key/raw-event input incl. new `idcmp_console`, IDCMP Menu/SizeVerify) - findings fixed: `pr_SegList` segment array (DOpus detach), console.device no longer takes over the window's IDCMP; remaining findings moved to 222d/222e/222f/238/240. Suite: 121 tests, 24 s wall at -j16. | v0.11.20 |
| 225 | ROM font fidelity: topaz 8 (all 224 glyphs, strip layout, TextFont fields) and a new ROM topaz 9 generated from a reference dump (`tests/probes/graphics/romfont.c` → `tools/gen_romfont.py` → `src/rom/romfont_data.h`, ctest `romfont_data_check`, `doc/rom-fonts.md`); OpenFont nearest-size rules; soft styles and Workbench disk fonts identical (`diskfont/wbfonts`); layout offsets the old glyphs hid fixed (window titles, GadTools labels, menu shortcut and ghost pattern). 15 goldens now at 0 diffs; remaining owners moved to 222/252. | v0.11.24 |
| 230 | App corpus & compat DB: 36 apps catalogued (`apps/<App>.json`; 20 added from the user's FS-UAE disk, with provenance and their real third-party libraries; DOPUS/SYSINFO/KP2 are `alias_of` symlinks), `tools/rdd/corpus.py --check` (CTest `corpus_check`), one launch scenario per app (`tests/scenarios/apps/`), `python3 -m rdd compat` derives ratings from a twin run into `apps/compat.yaml` (no free-text issues; divergences linked to phases), `rdd dashboard`, `rdd loop` fails when a rating drops. First run: 1 platinum, 22 silver, 2 bronze, 6 garbage, 5 untested (3 crash the reference too). | v0.11.11 |
| 231 | Shallow sweep & divergence ranking: scenario step `menus` (open every menu, snapshot, cancel) on both backends, `python3 -m rdd sweep gen|run|rank` (36 app sweep scenarios generated from the Phase 230 launch scenarios; ranking crash > no window > tree diff > pixel diff; clustering + phase stubs), explicit cluster ownership map `doc/sweeps/owners.yaml` (checked by golden_lint). Report `doc/sweeps/2026-10-03-sweep.md`: 31 clusters in >= 2 apps, all owned; per-app failures moved to Phase 238. | v0.11.17 |
| 232 | Fred Fish mass run: `python3 -m rdd massrun crawl|lxa|ref|report` (9932 executables from 993 disks; lxa side in a private system copy; reference batched per instance with crash/hang detection). Emulator-level failures (host segfaults, Musashi `exit()`, wall-clock stalls) driven to zero: 32-bit address wrap in RAM/ROM fast paths, copper self-jump recursion, FPU/PMMU fatal errors, Read/Write buffer clamping, `WaitForChar` real-time select, runaway PCs (now a bus error), AmigaOS trap convention with held tasks / Guru for faulting interrupt code, sane stack for held tasks, bounded fault logging, console handles never close host fds; `Open("*")` and the CLI stack-size entry convention fixed. Report `doc/sweeps/2026-10-03-fish-massrun.md`; remaining lxa-only crash classes owned by Phase 237. | v0.11.16 |
| 233 | Relay-trace differential: `src/lxa/lxa_relay.c` traces calls through library jump tables (`LXA_TRACE`, `lxa_trace_start`, return detection by return address + SP, library list refreshed after `OpenLibrary`, ROM-internal calls skipped, `LXA_TRACE_INJECT` fault injection); scenario step `trace:`; reference side via lxaprobe `TRACE`; `python3 -m rdd tracediff` (NDK .fd names, clib-prototype typing, top-level calls only, first divergence in order or return value). Gate: an injected `Seek` return bug is located (`tests/rdd/test_tracediff.py`). Found and fixed: `Close()` returned 1 instead of DOSTRUE, `Seek()` returned the new position and allowed seeking past EOF; `ExecBase->ChkBase` was never set. | v0.11.10 |
| 234 | Legacy app items re-validated with reference goldens: BlitzBasic 2 ted (prop gadgets from a `propgad` probe, old-look screen pens, window re-activation), Cluster2 EXIT (screen MouseX/Y on every input path; blitter masks/shift/descending fixed), DOpus (`DirectoryOpusCopiesFile` re-enabled, PaletteExtra for every screen, string gadget Amiga-X/Q, `.uaem` hidden), SysInfo (beam position registers, address 0); goldens `blitzbasic2-ted`, `cluster2-exit`, `dopus-select`, `sysinfo-gadgets`. SysInfo page gadgets moved to Phase 255. | v0.11.29 |
| 235 | Library override mode: `LXA_OVERRIDE=asl,iffparse` (+ `LXA_OVERRIDE_DIR`, default the reference system's `Libs/`) keeps the built-in library private to the ROM and maps `LIBS:<name>` to the user's AmigaOS 3.1 binary (`src/lxa/lxa_override.c`, `EMU_CALL_LIB_OVERRIDDEN`); only 3.1 disk libraries accepted; `tests/exec/libident`; gate `tests/rdd/test_override.py` (Tests/IffParse/Basic runs on the real iffparse 40.1). Debug-only workflow: AGENTS §6.26. | v0.11.12 |
| 236 | Prefs fidelity: `C:IPrefs` (input, locale, overscan, font, palette, pointer, icontrol, screenmode from `ENV:Sys/*.prefs`, run at boot), `OpenLocale()` reads locale prefs, 3.1 defaults (ColorMap, overscan, Preferences, Workbench/pointer colours), fonts/palette/pens applied as on 3.1; goldens `Prefs/gallery-prefs-{default,fontpal,sys}` (scenario keys `prefs:`, `keymaps: wb31`). Open: wbpattern and icon font (264), live prefs changes, pointer image drawing. | v0.11.27 |
| 237 | Fred Fish crash classes: of the 299 Phase 232 lxa-only crashes 9 remain (owned by 237b/238/240/255; `doc/sweeps/2026-10-09-fish-crashlist.md`). Fixed, each with a 3.1 probe: entry registers, any-a6 dos, signed OpenLibrary versions, exec I/O returns and scratch registers, `pr_ReturnAddr`, ParentDir at assign roots (v0.11.21-26); address 0 = 0 and a full vector table (`exec/lowmem`, `exec/vectors`), CreateNewProc runs only higher-priority children first (`dos/newprocrun`), `dl_UtilityBase`/`dl_IntuitionBase`, OpenLibrary from the current directory (`exec/libpath`), FPU reported and the coprocessor core completed with task-switch context (`exec/fpu`), CIA-A buttons (`exec/buttons`), WaitBlit/OwnBlitter keep registers (`graphics/blitregs`), custom gadgets via the MutualExclude hook (`intuition/customhook`), PRT: (`dos/prt`), SuperState/UserState (`exec/superstate`), DisplayAlert waits for a button, ViewAddress' ViewPort list (`intuition/viewaddress`), console unit font (`console/conunit`), input handlers keep the writer's registers (`input/handlerregs`), InitResident of any type (`exec/initresident`); harness: `LXA_PROGDIR_ASSIGNS=0`, WB 3.1 fonts, `LXA_REF_POOL`, bounded invalid-write logging. | v0.11.31 |
| 237b | Full Fred Fish mass re-run (`doc/sweeps/2026-10-10-fish-massrun.md`, first complete reference side: 9943 programs, instances 0-7): lxa-only crashes 299 -> 13, largest class 4 (gate < 5). Harness: lxa budget from program load + WAIT_EXIT margin, "running" = program not returned on both sides, reference retries, memory-dependent list. Fixed with 3.1 probes: VBR in fast RAM (`exec/superstate`, `exec/vectors`), misc.resource (`exec/miscres`), registers saved around foreign library/device vectors and InitSemaphore (`exec/initregs`, `exec/preserveregs`), GetCC from user mode (`exec/getcc`), unknown ILLEGAL = illegal instruction (`exec/illegal`), SPCmp/IEEE Tst condition codes (`math/cmpccr`), BltBitMap() call cost + byte-wise host blits (`graphics/blittime`), WaitForChar host SIGBUS. Residue owned by 237c/255. | v0.11.34 |
| 237c | Fred Fish residue (`doc/sweeps/2026-10-10-fish-residue.md`): lxa-only hangs and missing windows 194 -> 68, lxa-only crashes 13 -> 6 (largest class 2, was CHK 4). With 3.1 probes: overlaid executables and HUNK_NAME/DREL32/RELOC32SHORT/RELRELOC32 (`dos/overlay`, `dos/hunks`), dos results in D1 (`dos/retd1`), the DosList at boot with LockDosList/NextDosEntry/FindDosEntry, real FileLocks and a file system port (`dos/devlist`, `dos/lockfields`), disk.resource (`exec/diskres`), WBENCHSCREEN OpenScreen (`intuition/wbtype`), AllocTrap (`exec/alloctrap`), WaitPort/GetMsg(NULL) (`exec/waitport`, `exec/getmsgnull`), TextFit & co. keep A0 (`graphics/textregs`), Paula audio interrupt requests (`exec/audioirq`), BltClear pattern/words on the host (`graphics/bltclear`), D0 after PrintIText/DrawBorder/DrawImage (`intuition/drawd0`), disk libraries found by name after init (`exec/libinit`), OpenWindow ignores NewWindow.Screen for WBENCHSCREEN (`intuition/nwscreen`); DEVS: drawers of WB 3.1; commodities.library written as lxa's own complete implementation (7 probes; input.device timer events). Mass-run lxa side without the third-party LIBS: the reference lacks. Residue owned by 237d/251/255/262. | v0.11.64 |
| 237d | Fred Fish residue II and twin-runner timing (`doc/sweeps/2026-10-10-fish-residue2.md`): lxa-only hangs and missing windows 68 -> 32, lxa-only crash classes at most 1 program (was 2), `cluster2-exit` without ignore region (blink-safe lxaprobe `WAIT_PIXEL ... SNAP`). With 3.1 probes: Delay() tick rounding (`dos/delayticks`), file-operation times (`dos/iotime`) during which the task sleeps and others run, System() sleeping until its child ends, Execute() with one shell, internal Run (`dos/runload`), AllocMem() registers and flags (`exec/allocregs`, `exec/allocflags`), file and CON:/RAW: handler ports (`dos/filepkt`, `dos/conpkt`, `dos/nilread`), Info() volume node (`dos/infovol`), asynchronous System() through the shell (`dos/sysasync`), potgo.resource (`exec/potgores`), ReadArgs() defaults (`dos/readargsdef`), AllocRemember() with a NULL key (`intuition/remnull`), two floppy drives with trackdisk tasks and DF0:/DF1: nodes (`exec/tdunits`), RawDoFmt() registers (`exec/rdfregs`), SetTaskPri() byte (`exec/taskprilow`), shell variables of a command (`dos/procvar`). Mass runs: the reference's 12 s run time, its batches (fresh system directory per 25 programs) and names (`LXAREF:p/<id>/<name>`). Residue owned by 237e/240/251/255/256. | v0.11.77 |
| 237e | Fred Fish residue III (`doc/sweeps/2026-10-11-fish-residue3.md`): lxa-only hangs and missing windows 32 -> 14, lxa-only crash classes at most 1 program; the suite flakes found: a write to an unmapped address started the interactive debugger, which read the shared stdin (`tests/rdd/test_stdin.py`), and a second emulator run in one process inherited CPU registers, FPU state, host fds and host tables from the first. With 3.1 probes: RastPort blit times (`graphics/rptime`), the "Please insert volume" requester and AutoRequest() as BuildSysRequest() (`dos/volreq`), Lock(NULL) and Lock(":") (`dos/locknull`, `dos/lockcolon`), WA_PubScreenName NULL (`intuition/pubnull`), serial mn_Length (`exec/serlen`), ExNext() after the end (`dos/exnextend`), pr_WindowPtr 0 (`dos/winptr`), BltClear() registers (`graphics/bltclearcc`), fh_Port as the interactive flag and the CLI's standard handles (`dos/fhport`), DF0:/DF1: handlers (`dos/dfhandler`), DoIO() D0 to BeginIO and gameport standard commands (`exec/gpstd`), trackdisk status without a disk (`exec/tdstatus`). | v0.11.88 |
| 238 | Corpus app failures: every corpus app reaches its window, none `garbage`/`untested` (`doc/sweeps/2026-10-09-sweep.md`, compat 2 platinum / 15 gold / 19 silver, was 6 garbage + 5 untested). Scout, Oberon, ADPro, Asm-One, AQB, BTII, SIGMAth(2) (v0.11.30: memory handlers, pools, 2 MB chip + fast RAM, AROS colorwheel/gradientslider/tapedeck, scenario `stack:`/`writable:`); AmiBlitz3: Disable/Enable/Forbid/Permit and the semaphore calls preserve all registers (`exec/preserveregs`; relay traces record the caller's `ra`); asl screen-mode requester identical to 3.1 (full display database, Control menu, Mode Properties, all ASLSM tags; goldens + probes `asl/smalloc`, `graphics/modedb`); volume names: boot volume "System", RAM: = "Ram Disk" with T:/ENV: (`dos/volnames`), twin-runner SYS: laid out like the 3.1 partition; harness Workbench backdrop window `LXA_WB_WINDOW` (`intuition/wbwindow`, Fish ISAM no longer crashes); ExAll no longer overruns small buffers; lxaprobe `MENU` reaches sub-items. Residue owned by 244/258/264. | v0.11.32 |
| 244 | Corpus residue (`doc/sweeps/2026-10-10-sweep.md`): compat 2 platinum / 25 gold / 9 silver (was 15 gold / 19 silver), sweep tree-diff apps 19 -> 9. OpenWindow widens borders around GACT_*BORDER gadgets, GACT_BORDERSNIFF rules, AddGadget = AddGList (`intuition/bordersniff`; SIGMAth(2), BTII); LayoutMenusA moves items/sub-menus inside the screen and continues long menus in columns (`gadtools/menufit`; ADPro, MaxonBASIC, Scout); GT_Underscore underline IntuiTexts (`gadtools/underscore`); tag windows take the screen pens (`intuition/scrpens`; ReSource); "input.device"/"ramlib" system tasks (`exec/systasks`); IntuiTextLength/PrintIText use ITextFont (`intuition/itextfont`; FinalWriter); BuildSysRequest opens the Workbench before measuring, ownerless requesters are visitors (`intuition/reqfont`; ACE); fillrectclass (`intuition/fillrect`; reqtools/FontView); GetScreenData ignores the screen for WBENCHSCREEN, negative screen sizes fail (`intuition/screenzero`; GFA-BASIC); BOOL entry points return clean 32-bit D0 (`dos/boolret`; AmiBlitz3); scenarios: BTII waits for its menus, MaxonBASIC/ProWrite use WB 3.1 fonts; tracediff maps renamed app tasks. Residue owned by 237c/243/252/255/256 (`doc/sweeps/owners.yaml`). | v0.11.45 |
| 239 | BCPL programs: AROS m68k BCPL support ported (`src/rom/bcpl/`, `doc/third-party-code.md`); every command gets a2 = global vector, a5/a6 = BCPL call/return, a1 = BCPL stack (as 3.1, verified with `dos/entryregs`); ROM console segment for 1.3 Run/NewCLI; probe `dos/bcpl`. All six BCPL programs of the Fish corpus exit like on 3.1. Remaining BCPL stubs (coroutines, longjump, requesters) are in the stub inventory. | v0.11.27 |
| 240 | Machine identity of the A4000/040 reference: Musashi 68040 with AFF_68040/FPU40, CACR/VBR as after boot, CINV/CPUSH, FPU starting in its null state (FSAVE frames as a 68040, `exec/fpu`; SIGMAth2 fine), lxa's own `68040.library` open from boot (`exec/machine` field dump); AGA GfxBase/ChipRevBits/MonitorInfo/View (`graphics/mntrdb`, `graphics/modedb` incl. the 24-bit palette); interleaved bitmaps (AllocBitMap, Workbench, SA_Interleaved/SA_LikeWorkbench, `graphics/bmattr`); 256-colour screens sharing pens as on 3.1 (`graphics/rgb32`); the memory map (2 MB chip, 8 MB fast at $07800000, 16 MB Zorro III, MemHeaders in their regions; programs and stacks above the ROM). GoldED Recover timing disproved (the reference is slower: a fixed ReadEClock-timed loop takes 4.3-6.3 s there, 0.7-0.8 s on lxa). Residue owned by 255 (Ramsey/Gary), 256 (ShowSelected, screen RastPort), 264 (DOpus status line), 275 (MMU). | v0.11.97 |
| 241 | RTG display: with `--rtg`/`LXA_RTG=1`/`lxa_config_t.rtg` the display database lists the 57 uaegfx modes of the `rtg` profile after the native ones (DisplayInfo/DimensionInfo/MonitorInfo/NameInfo, MonitorList, BestModeIDA; `rtg/modes`); chunky RTG bitmaps (Picasso96 layout, pad tag + host descriptor) for AllocBitMap with an RTG friend or BMF_SPECIALFMT, rendered by the host (`src/lxa/lxa_rtg.c`); screens of RTG modes open at their depth and `display_update_rtg()` shows them (`rtg_gtest`); layers keep backing store in the screen format, backfill pen 0 in the ColorMap colour, ClipBlit reads obscured SMART_REFRESH parts from backing store (`rtg/rtglayers`). Residue: Phase 246. | v0.12.6 |
| 242 | `Picasso96API.library` (v2) and `cybergraphics.library` (v41) as lxa's own disk libraries (`src/rom/lxa_p96.c`, `lxa_cgx.c`, shared `lxa_rtglib.c`; open only with RTG): bitmaps, locks, pixel arrays in every RGBFTYPE/RECTFMT, TrueColorData, RectFill/WritePixel/ReadPixel with the reference's CLUT/planar semantics, mode lists and BestModeID, screens (p96OpenScreenTagList), PIP (none on uaegfx), board data, CGX mode queries, GetCyberMapAttr, LockBitMapTagList, DoCDrawMethod, Fill/Invert/Move/ScalePixelArray; probes `rtg/p96lib`, `rtg/p96modes`, `rtg/p96pixels`, `rtg/p96screen`, `rtg/cgx` from the `rtg` reference. Requesters (asl-based) and undocumented colours: Phase 246. | v0.12.4 |
| 243 | RTG apps and the `rtg` Workbench: OpenWorkBench takes the screenmode prefs (an RTG Workbench is HIRES, has View offsets 0, GfxBase MaxDisplayRow/Column of the board, a DisplayClip of the prefs mode; probe `rtg/wbscreen`); SA_LikeWorkbench copies the prefs mode/size/depth; the screen bar is a layer in front of backdrop windows, ShowTitle moves it, window MouseX/Y follow the pointer (`intuition/showtitle`, `mousepos`); GetDisplayInfoData prefers the handle over the ID; RDD indexed snapshots read RTG bitmaps. FinalWriter reaches its editor on the 800x600 Workbench (`FinalWriterRtgTest.AcceptDialogOpensEditorWindow` replaces the DISABLED test; swshell.library centres dialogs in the DisplayClip); goldens ppaint-rtg, dpaintv-rtg (uaegfx modes in Screen Format), finalwriter-rtg, prowrite-rtg (Wordsworth/Amiga Writer are not in the corpus) and 19 `gallery-rtg-*`; residue owned by 246/256. | v0.12.11 |
| 246 | Picasso96 / CyberGraphX residue (M4 complete): p96BestModeIDTagList equals all reference queries (`rtg/p96best`); undocumented colours (BMF_CLEAR, CLUT arrays via the board's default table, ReadPixelArray from CLUT/R5G6B5PC, ScalePixelArray, R5G5B5 alpha bit; `rtg/p96pixels`, `rtg/cgx`; CLUT RGB reads stay out of the probes because 3.1 returns undefined memory); only the front RTG screen is shown (VP_HIDE, Flags 0x2000, DHeight 0 until first in front; `rtg/screenorder`), RTG Modes = ID low word \| SPRITES; GetColorMap's default pens 32–255 and SA_LikeWorkbench ⇒ SA_FullPalette (`rtg/colormap`); GadTools lays out menus by SCREENHIRES on RTG screens; p96RequestModeIDTagList/CModeRequestTagList open the board's own GadTools requester (goldens `RtgReq/gallery-rtg-p96req`, `-cgxreq`, `-p96reqtags`, window and pixels equal to 3.1). Residue owned by 256. | v0.12.54 |
| 245 | AROS code replaced by lxa's own (licensing: AROS is a reference only): BCPL support (`doc/bcpl.md`) and colorwheel/gradientslider/tapedeck gadget classes (`doc/gadget-classes.md`) rewritten, both APL LICENSE files and third-party rows gone; audit of every "based on AROS" site (`doc/aros-audit.md`): 10 rewritten (area vector collection, AddFont/RemFont, FontExtent, InitBitMap, DrawBorder, DoubleClick, MakeFunctions + dead `__AROS_*` macros, ReleaseSemaphore hand-over, Exception, WaitIO), 13 comments reworded to cite NDK/RKRM/3.1, 2 interface facts kept (`LA_*` tag values, SetIPrefs codes). Suite and `suite-ref --lxa-check` (338 programs) green. | v0.11.62 |
| 250 | rexxsyslib.library + ARexx: rexxsyslib as lxa's own disk library (RexxMsg and argstring functions, Lock/UnlockRexxBase, the `rl_*` base fields and lists as on 3.1; probe `rexx/syslib`); Regina REXX 3.9.6 (LGPL, `src/regina/`, `README.lxa`) vendored as the ARexx interpreter `SYS:System/ARexx` with an ARexx personality (ARexx error numbers/texts, the 1.15 built-in set, Library List and function hosts, clip list, RC/FAILAT/RESULT, PARSE SOURCE, REXX: search, HI/TS/TE); `SYS:System/RexxMast` (the REXX port, one interpreter process per program from a pool of restored seglists) and `SYS:Rexxc` (RX, RXC, RXSET, RXLIB, HI, TS, TE, TCO, TCC, WaitForPort); `REXX:` assign; dos.library `dl_TimeReq`; LoadSeg reads reloc tables in blocks; probe `rexx/rexxmast` (results, builtins, conditions, error texts, host commands, function hosts, clips, script files, `rx` to a program's port) equal to 3.1. | v0.13.0 |
| 251 | commodities.library + input.device task: input.device runs its handler chain in its own task (priority 20), woken by the level-3 interrupt only when there is work (input, IntuiTick, IECLASS_TIMER), and IND_WRITEEVENT is processed there (probe `input/handlertask`: handlers and custom objects may AllocMem, custom objects run with interrupts enabled); Intuition honours handlers that swallow mouse buttons and moves (golden `InputSwallow/interactive-input_swallow`); commodities' reserved vectors (-24, -108, five trailing slots) are one `moveq #0,d0` routine as on 3.1 (probe `commodities/reserved`); CXCMD_LIST_CHG to Exchange on CxBroker, broker ActivateCxObj and deletion, BrokerCommand(NULL) to the broker "Exchange" (probe `commodities/listchg`); GfxBase->copinit is 3.1's 192-byte table (probe `graphics/copinit`; Fish KCommodity scanned it from NULL inside Forbid and hung); a GadTools cycle gadget posts one GADGETUP per click; gadget ghosting is aligned to the screen bitmap; an interrupt that cannot reschedule (Forbid, supervisor code) sets SFF_SAR for Permit()/Enable() (probe `exec/systasks`); scenario option `wb31: true` (`WB31:` = the Workbench 3.1 partition on both sides). Gate: WB 3.1 Exchange lists, hides/shows, disables/enables and removes a broker (golden `ExchangeGate/exchange-gate`, identical to 3.1). | v0.13.1 |
| 252 | BOOPSI class completeness: itexticlass, frbuttonclass, groupgclass, pointerclass and a complete sysiclass; buttongclass/propgclass objects as 3.1's GTYP_CUSTOMGADGETs (probes `intuition/gclassnew`, `iclassnew`, `btnrender`); Intuition drives custom gadgets with GM_HITTEST/GM_GOACTIVE/GM_HANDLEINPUT incl. timer events (goldens `CustGadInput`, `GadClassInput`: colorwheel/gradientslider/tapedeck events as on 3.1); ObtainGIRPort hands out a RastPort copy (Typeface's preview window keeps its font); system requesters with frbuttonclass buttons on the caller's IntuiTexts plus 3.1's trailing gadget whose image draws the body (probe `intuition/sysreq`); old-look window images and pens, title position per resolution (`intuition/wintitle`), sysiclass images scaled to the screen font: MENUCHECK/AMIGAKEY (`sysiscaled`) and window/screen gadgets stretched to IA_Height by row maps from the reference (`sysiheight`, `tools/rdd/sysitable.py`). Gallery goldens screen-lores/menus-old/menus-topaz11/prefs-fontpal/Typeface at 0 pixels; residue (colorwheel hue precision, one old-look size-gadget column) to Phase 259, the MaxonCPP about window size to 253. | v0.14.0 |
| 258 | asl.library as on 3.1: the file requester (0.17.9: probes `asl/filereqlayout`, `filereq`, `filereq2`; asl.library became a disk library) and the font requester (probes `asl/fontreqlayout` with pen checksums of 58 layouts, `fontreq`, `fontreq2`, `fontreq3`); with it GadTools palettes with `GTPA_NumColors`/`GTPA_ColorTable`, scaled check marks (`gadtools/checkscale`) and the order of `GfxBase->TextFonts` (`graphics/addfont`). The stub inventory has no asl entry. lxa still opens where 3.1's `AslRequest()` fails because a palette of 32 or more colours does not fit. | v0.17.18 |
