# Programs known to work on lxa

Last updated 2026-12-29 (Windows port, branch `windows-port`).

This page lists programs that have been run on lxa, grouped by how strong the evidence is. "Works" is
never a guess here: each entry names what was checked. AmigaOS 3.1 on an emulated A4000 is the reference
for every comparison.

| level | meaning |
|---|---|
| **A - used** | A person worked with the program on lxa (loaded files, used menus and tools, saved or rendered), or its output files were compared byte for byte with a real Amiga's. |
| **B - tested** | An automated test drives the program on every build and compares windows, gadgets and pixels with a capture from AmigaOS 3.1 (`apps/compat.yaml`, `tests/golden/`). |
| **C - starts** | The program was started without input, opened its screen or window without a crash, and the picture was compared with 3.1 by eye. Nothing beyond start-up was exercised unless the notes say so. |

A program that is missing here is untested, not known to fail. Programs that fail the same way on
AmigaOS 3.1 are listed at the end, so nobody chases them as lxa bugs.

Not in scope: games and demos that drive the hardware directly, and anything that needs a Video Toaster or
other hardware lxa does not emulate.

## Commercial applications

### Level A - used by hand or checked by output

| program | version | what was done | notes |
|---|---|---|---|
| InterChange Plus (Syndesis) | 1.x | Loads and converts 3D objects between Sculpt, VideoScape, LightWave and Turbo Silver formats; every converted file is byte-identical to the one written on a real Amiga. Re-run on each verification. | File requesters, list scrollers and window dragging were compared screen by screen. |
| Sculpt 3D (Byte by Byte) | - | Tri-view editing, vertex creation, menus and sub-menus, dialogs, Observer window. | Menus are on the right mouse button; a vertex is left button held plus a right click. |
| VideoScape 3D (Aegis) | 2.0 | Loads objects and motions, renders wireframe and solid animation frames; camera values after keypad moves equal 3.1's. | The render screen is driven from the numeric keypad (keypad 0 leaves it); without a keypad hold Control+Alt and use the number row. Open report: some buttons drawn white (not reproduced yet). |
| Aladdin 4D (Adspec) | 2.1 | Installed under lxa with its own installer; loads `.4d` scenes and renders them as on 3.1. | Version 3.0 needs its hardware dongle on 3.1 as well. |
| Professional Draw (Gold Disk) | 1.0 | Tool box, menus and sub-menus, About window, text with disk fonts. | Needs the Workbench disk fonts it asks for in `FONTS:`. |

### Level B - automated tests against AmigaOS 3.1

These 36 applications are the upstream corpus (`apps/*.json`, ratings in `apps/compat.yaml`, generated
2026-10-18 on Linux). Their test drivers and goldens also pass on the Windows build, with the two
exceptions marked below. Rating: *platinum* = every snapshot identical to 3.1, *gold* = same windows and
gadgets, pixel differences only, *silver* = every test step passes, structural differences remain.

| program | version | rating |
|---|---|---|
| AQB | 0.9.0a1 | platinum |
| Aztec C | 5.x | platinum |
| AmigaBASIC | 1.2 | gold |
| Art Department Professional | 2.5.1 | gold |
| ASM-One | 1.48 | gold |
| Asm-Pro | 1.17 | gold |
| BeckerText II | 2.x | gold |
| Blitz Basic 1 | 1.x | gold |
| Blitz Basic 2 | 1.x | gold |
| Cluster 2 | 2.x | gold |
| Devpac | 3.18 | gold |
| Directory Opus | 4.16 | gold |
| EdWord Professional | 6.0 | gold |
| FontView | 3.1 | gold |
| GadToolsBox | 3.0 | gold |
| GFA-BASIC | 3.x | gold |
| KickPascal 2 | 2.0 | gold (1) |
| MaxonBASIC | 3.00 | gold |
| AmigaOberon (OEd) | 3.10 | gold |
| ProWrite | 3.3 | gold |
| ReDit | 2.0 | gold |
| ReSource | 6.06 | gold |
| Scout | 37.290 | gold |
| SIGMAth (demo) | 2.2 | gold |
| SIGMAth 2 | 2.0 | gold |
| Sonix | 2.0 | gold |
| Typeface | 1.24 | gold |
| ACE BASIC (AIDE) | 2.4b / 2.04 | silver |
| AmiBlitz 3 | 3.7.4 | silver |
| Deluxe Paint V | 5.2 | silver |
| Final Writer (German) | 4.x | silver |
| MaxonDevelop (Maxon C++ 4 Pro) | 4.0 | silver |
| Personal Paint | 6.x | silver |
| SnoopDos | 3.11 | silver |
| SysInfo | 4.4 | silver (1) |
| Vim | 5.3 | silver |

(1) The GTest driver passes; the start-up probe of this program (`Tests/Apps/KickPascal2`,
`Tests/Apps/SysInfo` in `ref_expected_outputs`) currently hangs on both Linux and Windows.

### Level C - start-up checked

Started headless on lxa (classic mode) and on AmigaOS 3.1 from the same copy of the program's drawer,
screenshot after start-up, compared by eye (2026-12-23). None crashed or hit a missing system function
that stopped it.

| program | start-up picture vs 3.1 | notes |
|---|---|---|
| Deluxe Paint II | same | "Choose Screen Format" dialog; after Ok the paint screen opens and a freehand stroke draws (lxa only, not compared). |
| Deluxe Paint III | same | as above |
| Deluxe Paint IV | same | as above |
| VistaPro | same | dctv.library is optional and absent on both. |
| Professional Draw 1.0 | same | also in level A |
| Pixel Pro (PixProXL) | same | |
| M3D Modeler | same | |
| DigiPaint (HAM) | same content | Palette strip and tool box equal; the captures differ in scale only. |
| Photon Paint (HAM) | same | Its tool box frame (title bar label and arrows) is pixel-identical after the fixes of probes `intuition/oldlookpens` and `intuition/titlegad`. With a picture loaded it is pixel-identical too: tool box and picture have palettes of their own (user copper list, 0.17.13). |
| DiskMaster | same | Scroll bars and frames are pixel-identical after the fix of probe `intuition/oldlookpens`. |
| Art Department Professional | not comparable | Opens its panel on lxa; the reference stops at "Couldn't open req.library" (lxa ships req.library, the reference has none). ADPro 2.5.1 is level B. |
| MorphPlus | not comparable | as ADPro; needs `adpro.library` from the ADPro drawer. |
| FRED 1.2.2 (ADPro frame editor) | same | With req.library added to the reference too: the same 640x400 8-plane interleaved screen, title bar and backdrop window after start-up. Needs the `ADP_FRED:` assign on its drawer. Not driven further. |
| Aegis Draw Plus | not comparable | Opens its drawing window on lxa; did not start on the reference within the capture time (not investigated). |
| DynaCADD 2.00.01 (Ditek, 68000 and 68030 builds) | same | Screen, window and gadget dump identical to 3.1. On lxa the opening requester, the "No Part currently active" alert and "Activate Part" were clicked through. Needs `PROGDIR:` to follow the program's own drawer (probe `dos/progdir`). |
| DigiPaint 3 (NewTek) | same | Dump identical to 3.1. |
| Turbo Silver (Impulse) | same | Dump identical to 3.1. |
| Directory Master 1.0a | same | Differs only in the free-memory figure it prints. |
| Sculpt-Animate 4D 2.09c (68020 build) | same | Stops at its manual-word copy protection requester on both; the title bar arrows match after the fix of probe `intuition/titleover`. The requester window is 300 wide on 3.1 and 348 on lxa (not investigated). |
| Publisher 1000 | same | By eye. SuperBitMap reads outside the window differ (roadmap). |
| Scribble! 1.0 | same after fix | Scroll bars in the window border survive the title change after the fix of probe `intuition/titleborder`; one frame row differs (roadmap). |
| Analyze! | same | Its "Enter memory to partition (K)" requester. |
| PageSetter 1.0 (Gold Disk) | same | Own screen with tool box. |
| Animation: Apprentice (director) | same | |
| Imagine 2.0 (NTSC version, integer build) | same | On the NTSC machine (`lxa --ntsc`) it opens its 640x400 title screen; screen dump and picture identical to 3.1 on an NTSC A4000. On a PAL machine both stop with "You have an incorrect NTSC/PAL version of Imagine". |
| PageStream 2.2 | same | Both ask for volume `Drivers:` when only the program disk is mounted. With the Drivers and Fonts disks mounted it starts on lxa and reports the optional third-party `hotlinks.library` missing. |
| ProWrite 1.0 | not comparable | Opens its document window on lxa. The reference asks for volume `PRINTERS:` first: lxa has the `PRINTERS:` assign of the Workbench 3.1 startup-sequence, the reference boot does not. ProWrite 3.3 is level B. |
| InstantSlideShow 1.07 | differs slightly | Same screen and gadgets; the two list scroll bars have a frame one pixel thicker on lxa (roadmap). |
| ExpressCopy restore 1.17 | same layout | The drive list has a different length (lxa mounts more volumes). |
| 3-D Professional 1.50 | same | "Not enough memory for GS" on both in the 2 MB + 8 MB (lxa classic) and 2 MB + 4 MB (reference) machines: it wants about 9.3 MB. Opens its editor on lxa's default 26 MB machine (not comparable). |
| Cinema 4D 2.1 (German, 68020 build) | not compared | Opens its editor windows on lxa; its own optional `cinemaausgabe.library` (graphics board output) is reported missing. No usable 3.1 capture yet. |
| Aegis Draw Demo 1.00A | same after fix | Window and gadget dump identical to 3.1 on the NTSC machine after `ModifyProp()` redraws the scroll bars (probe `intuition/modprop`). |
| ToolMaker, and its example Calculator 1.14 | same after fix | The Calculator's `WA_ScreenTitle` shows in the screen bar (probe `intuition/wascrtitle`). |
| Project D Supervisor 1.2 (Fuller Computer Systems) | same after fix | It re-points `LIBS:` by writing a lock into the DosList to load its own `Project_D.library` (probe `dos/assignpatch`). The colour gradient of its screen (user copper list) is missing on lxa (roadmap Phase 256). |
| ConcertCraft | same after fix | Custom knob images of its sliders sit where 3.1 puts them (probe `intuition/propknob`). On the reference its keyboard picture is garbage (image data in fast memory); lxa draws it. |
| Musicraft 1.0 | same dump | As ConcertCraft: clefs and note palette are drawn on lxa and missing on the reference with fast memory. |
| Graphicraft 1.1, Aegis Animator player 1.05, Icon Editor 1.1 (1.x Workbench) | same | Dumps identical to 3.1 (NTSC). |
| SuperBack (MKSoft), Quarterback (evaluation), Flow 1.02, Scribble! 2.00, Sculpt 3-D 1.100, 3D Options | same | Dumps identical to 3.1 (NTSC) apart from the volume lists and the items in the roadmap. |
| EDLP 3.00 slide show | not comparable | Runs its sample edit decision list on lxa; no capture from the reference. |
| CygnusEd Professional (1992 binary from the A2000 hard disk image) | not comparable | Opens its editor screen on lxa (req.library ships with lxa; the reference has none). The 1988 floppy copy (collection disk 0160) is damaged and fails on 3.1 too. |
| Butcher 2.0 (Eagle Tree) | same | Menus, file requester, and a picture loaded from its disk: same as 3.1 (0.17.25). |
| GoldSpell 1.0 (Gold Disk) | same | Menus and the Check Word window same as 3.1; no document checked. |
| A-Talk 1.1, OnLine! (terminal programs) | same after fix | Menus same as 3.1. The menu bar stayed on their windows after use (0.17.25). No serial connection made. |
| Professional Page 1.31 (Gold Disk) | same | Tool box and page on its interlaced screen; no document loaded. |
| Aztec C 5.2, with make, sdb 5.0 and its tools (Manx) | same after fix | Five example projects built with `make`: every object, program, debug file and tool output identical to 3.1. The programs run. `sdb` stops at `main` and steps (0.17.26). `db` 3.6a crashes on 3.1 too. |
| Aztec C 3.6a (1987) and SDB 3.6a | same after fix | 16 examples built with `make`, identical to 3.1. |
| Aztec C 3.20a (1986) | same | Compiled objects identical to 3.1. The floppy's `c.lib` is damaged, so no program could be linked; `make` fails on both. |
| SAS/C 5.10a (1990) | same | `lc1` and `lc2`: messages and objects identical to 3.1. `lc` and `blink` are damaged on the floppy (`lc` crashes on 3.1 too); linked with Blink 7.2 of Lattice C 4.0. |
| MetaComCo Macro Assembler 11.00, Linker 2.30 (BCPL) | same after fix | Example assembled and linked, identical to 3.1. The link map shows symbol names where 3.1 prints numbers (`doc/bcpl.md`). |
| AmigaTeX 2.0 and Preview (Radical Eye) | same | The sample story typeset and shown; the prime number sample as far as 3.1 got in the test time. |
| Gizmoz 2.0 (Digital Creations) | same after fix | FreeList, SetPriority, Encrypt, Terminal, IconMaker, the three calculators (computed with), Black Book, Calendar, Rollodex, MemoPad (typed into), HotKey, SuperLife. Graph and CuckooClock crash on 3.1 too. |
| The Calligrapher 1.0 | same | Its opening screen. |
| TransNet (TranSoft terminal program) | same | Language and dialling prefix menus. No connection made. |
| FontEditor 1.19 | same after fix | It hung and drew no grid (probe `graphics/drawregs`). The reference misses some gadget pictures: the 1986 program keeps them in fast memory. |
| Video Page, PrintScript 1.0 | same | |
| MetaScope 1.16 (debugger) | same after fix | Loads a program and stops at its first instruction; menus, Symbol and Memory windows, single steps and running to the end are identical to 3.1 (0.17.27; its breakpoints were lost before). |
| Express Paint 2.0 | same after fix | Set-up window, paint screen, menus, tool panels and font list are pixel-identical to 3.1 apart from the pointer (0.17.27: palette, border fill). A brush was stamped twice; one stamp was 4 pixels further left than on 3.1, not explained. Loading, saving and printing untested; 488 bytes of the program are unreadable on the floppy. |
| Lattice C 4.0 (1987) | same after fix | The `lc` driver, Blink 7.2, `omd`, `fd2pragma`, `LCompact`, start-up code and `lc.lib`: messages, objects, libraries and the programs' output (a floating point and stdio test among them) are identical to 3.1's; linked programs and one `omd` listing differ only in bytes the tools never set, link maps in the date. `lc1`, `lc2`, `asm`, `oml`, `amiga.lib` and `lcm.lib` are damaged on the floppy: those of Lattice C 3.10 (and SAS/C 6.0's `asm`) stood in, so 4.0's own compiler passes are untested (0.17.27). |
| Lattice C 3.10 | same | Compiles, links and runs a program; compiler messages and object file are identical to 3.1's, the linked program differs in ten bytes and runs the same. |
| ChartMaster | same | Both stop with a requester: its third-party `iff.library` is not on the disk copy. |
| SaxonScript | same | Both stop with "Can't Open Preferences!": it is not installed. |

## Public domain: AMICUS and Fred Fish disks

### AMICUS

The five "Best of AMICUS" disks (79 programs) are run on every verification: 43 open a window, 16 exit 0,
5 keep running without a window, the rest stop with a usage message or an error code they also return on
3.1. Three end in a CPU exception: two are the crash demonstrations of a guru catcher (GOMF), the third (Solve)
has not been compared with 3.1. The status list must not change between
runs.

### Fred Fish

Forty-three random samples of twelve disks each were run on the Windows build between 2026-12-20 and
2026-12-28: 549 disks, 5,067 programs, each started without arguments and left alone for about 12
emulated seconds.

| status | programs |
|---|---|
| window open | 1,840 |
| exit 0 | 1,557 |
| running without a window | 302 |
| exit 1-20 (usage message, missing argument or file) | 592 |
| other exit code | 289 |
| CPU exception | 121 |
| load error | 3 |

The full list, disk by disk, is in [sweeps/2026-12-23-fish-programs.md](sweeps/2026-12-23-fish-programs.md).
That is level C evidence at best (most programs were not looked at individually), but it is where to
check whether a particular Fish program has been seen running.

The programs below were compared with AmigaOS 3.1 individually (screenshot, output and return code, or a
library call trace) and behave the same; the ones marked *fixed* found an lxa bug that now has a test.

| program | Fish disk | notes |
|---|---|---|
| ADoc, TKEd's installer | 747, 781 | *fixed*: the frame in reqtools' requesters; pixel-identical |
| Angie 3.6, BCount 1.12, Alert 3.6 | 964, 716, 417 | *fixed*: screen position, clipped text, title length; pixel-identical |
| AUSH 1.52 | 747 | *fixed*: its shell window waits for input |
| MoG, AudioScope, MED 2.00, Klondike, Rubik, BattleForce | 599, 543, 349, 491, 362, 205 | opening screens as on 3.1 |
| RainBench | 90 | as on 3.1 since 0.17.17 |
| dbuf.gels, bigmap, memview | 33 | *fixed*: sprites and double-buffered moving objects; a display of the program's own |
| Spin3 | 32 | *fixed*: the same; slower than on 3.1 |
| HandShake 2.20c | 449 | *fixed*: hung at the start; opening screen as on 3.1 |
| PPMC, WatcherPrefs, Imperium Romanum | 812, 879, 474 | *fixed*: frames, underlines, filled boxes; pixel-identical |
| MapTrix, VirusZ II 1.00 | 853, 948 | *fixed*: missing gadgets; window size |
| Du, PhxAss 3.00 (its usage text) | 701, 853 | *fixed*: walking directories; formatted output |
| Knit | 937 | *fixed*: trap handlers of Blitz Basic 2 programs; pixel-identical |
| Designer, AllKindsDemo, ToggleDemo, ButtonDemo, MenuDemo | 922 | *fixed*: string gadget text, small arrows, highlighted gadgets; pixel-identical |
| Sizzlers, YatZ, JEd, ColorTEST, Kpri | 90, 498, 776, 257, 563 | *fixed*: replaced colour map; text at address 0; window frame; backdrop window; list without a selection |
| TypeSmith demo, HamLab demo, HamLab Plus demo | 920, 466, 726 | opening screen pixel-identical |
| TurboText and TTXCalc, XDME, Jed, HyperGuide `Hyper` | 445, 776, 180, 739 | editors and reader open pixel-identical |
| ImageLab, bBase II, GALer, PcRestore, VZBE, KFAST, Hextract, SuperDuper 3 | 452, 563, 882, 920, 902, 683, 726, 590 | same as 3.1 with the same req, reqtools and arp libraries |
| MandelPAUG, IMandelVroom, CSquared, HP-10C, VoiceFiler, DQua, Deft, EquiLog, TapeCover | 452, 90, 38, 988, 739, 590, 498 | same as 3.1 |
| SpriteAdjust | 268 | *fixed*: hardware sprites are shown; pixel-identical |
| EditKeys | 642 | *fixed*: the file requester of 3.1 |
| Hex, CWToy | 517 | *fixed*: screen title after ShowTitle(FALSE); string gadget clears MaxChars characters |
| TplEdit | 480 | *fixed*: list with a labelled string gadget |
| CloseWD | 742 | *fixed*: underlined labels of mutual exclude gadgets |
| MDPalette | 929 | *fixed*: the selected colour of a palette gadget |
| HD_Frequency | 924 | *fixed*: opened its window on the wrong screen |
| ReqTools preferences | 875 | *fixed*: zoom gadget, button texts |
| TrueED, DiskPrint | 804, 461 | *fixed*: scroll bar look; requester position |
| PolyFit | 1000 | *fixed*: slider knob one pixel off |
| DirUtil, SpriteMaker, MacView | 35 | DirUtil *fixed*: centred text |
| AmiGazer, GALer, SoftLock, Run68010 | 619, 633, 638 | |
| DiskZap, Sizzlers, MandelVroom, Solitaire | 50, 215, 512 | |
| MuchMore | 470 and others | *fixed*: asl file requester without a drawer |
| StopWatch | 581 | *fixed*: CIA resource vectors |
| Bankn (ckbook, readme, reports ...) | 120, 163 | *fixed*: a colour map swapped into the screen is shown |
| KCommodity | 646 | *fixed*: commodities return values; hotkeys, title-bar clock and window work |
| BrainRun (ZeroVirus) | 242, 287 | *fixed*: `Lock()` on a console name |
| SoftSpan | 374 | *fixed*: `Open()` on a missing volume, standard assigns |
| BEAV | 862 | *fixed*: console cursor |
| FloatIcon | 597 | *fixed*: console line-feed mode, italic text at the border; pixel-identical |
| MyCLI | 4 | *fixed*: "No disk present" text |
| ALook | 769 | *fixed*: screens opened behind |
| PicBase | 527 | *fixed*: console line feed after a full line |
| NewZAP | 574 | *fixed*: `ActivateGadget()` message, super-bitmap window contents |
| JIStoJi | 943 | *fixed*: a system requester brings its screen to the front |
| Leggi | 669 | *fixed*: colours of a scroll bar in the window border |
| GadToolsBox `Oberon/AllInOneTest` | 731 | *fixed*: `CloneTagItems()` of an empty list, `SA_Colors`; needs reqtools.library; palette and joined-listview layout still differ (roadmap Phase 256) |
| WaveMaker, DPFFT, MC_Master, FishCat | 481, 324, 943, 705 | same as 3.1 |
| AIB, AmiGantt, Hanoi | 623, 248, 54 | same as 3.1 |
| FMsynth, D110 editor demo, GfxMem, Eaters, Powerpacker Patcher | 956, 515, 14, 660, 515 | same as 3.1 |
| Arq, ToolManager 1.4, AutoCLI, IR-Runner | 527, 567, 943 | same as 3.1 (no window when started without the Workbench) |
| Convert | 801 | *fixed*: predrawn requester |
| MRBackup 2.1 | 129 | *fixed*: colours loaded through a copy of the ViewPort |
| TextPaint | 346 | *fixed*: bold and underlined IntuiText (needs its own xcolor.library) |
| The Gallows | 586 | *fixed*: Bobs in a window |
| MiserPrint | 928 | *fixed*: slider level text; pixel-identical |
| Test Maker | 958 | *fixed*: `SetRGB4()` with wide values |
| Az, Glib, Heart3d, MegaBall, MineClearer, P-Compress, P-Writer, P-Animate Editor, EraseDisk, Luna, Steal, PhoneBill, Minesweeper | 228, 236, 477, 541, 595, 650, 801, 917, 960 | same as 3.1 |
| CassEti | 346 | *fixed*: hung after the first list (Intuition's clock), frame lines; now pixel-identical |
| CloseMe, DSM, BlitLab, Pz15, IFSLab, MemSnap, ABackup, BioRhythm | 167, 191, 346, 696, 759 | same as 3.1 |
| MandelMountains, Pcopy, Maths Adventure, HDClick, K4 Editor, Annotate, PriMan | 383, 602, 605, 657, 928 | same as 3.1 |
| SunClock | 704 | same as 3.1 |
| LandScape | 521 | same as 3.1 |
| Larn | 63 | same as 3.1 |
| Snip (SnipDemo) | 199 | same as 3.1 |
| MultiUser commands | 905 | same as 3.1 (exit silently without the multiuser file system) |
| VirusZ, BootX, FastLife, YAMFG | 786, 641, 802, 941 | run on lxa with the reqtools.library lxa ships; 3.1 without reqtools cannot run them |
| SeePix, VLT, LSlab | 785, 410, 478 | same, with arp.library |
| Columns, FontConv `fc` | 900, 528 | same, with arp.library |
| IR-Editor | 943 | same, with req.library |
| Contour 4D, Tree 4D | 586 | same, with req.library |
| DefPubScreen, AZap | 928, 759 | same, with reqtools.library |
| Post | 468 | same, with arp.library |
| PowerPlayer | 960 | runs with the powerpacker.library in its own Libs drawer |
| DirMaster | 108 | same as 3.1 |
| Tek | 108 | same as 3.1 |
| AIBB 2 | 439 | same as 3.1 |
| DeluxeChanger | 439 | same as 3.1 |
| GuruSettings | 542 | same as 3.1 |
| VCLI | 542 | same as 3.1 |
| ReflexFinal | 793 | same as 3.1 |
| SOUNDEffect 1.30 | 793 | *fixed*: outline mode left in the window reached its gadgets |
| Scypmon 1.7 | 878 | same as 3.1 |
| Logic Shop 1.1 | 890 | same as 3.1 |
| SltChr | 890 | *fixed*: its characters were painted over by the buttons |
| Turbo Imploder 4.0 | 984 | start screen |
| WindowDaemon 1.6.10 | 984 | same as 3.1 |
| MemoPad 1.2 | 160 | same as 3.1 |
| Enigmas | 367 | same as 3.1 |
| DirUtil II 1.4 | 40 | same as 3.1 |
| DOSHelper 1.60 | 40 | same as 3.1 |
| Amiga Monitor 0.21 | 40 | title screen |
| SpriteEd | 40 | *fixed*: its requesters were too wide for the screen and never appeared |
| GearCalc 2.0 | 514 | *fixed*: its window border lines were missing |
| AmigaHost 0.9 | 40 | *fixed*: no cursor; start screen only, nothing on the serial port |
| Cards'O'Rama 1.0 | 186 | start screen |
| SimCPM | 186 | *fixed*: its window borders were erased |
| Cursor 1.0 (BASIC compiler) | 347 | *fixed*: its text was a row too low |
| PBlanker | 536 | same as 3.1 |
| EasyExpress 1.0 | 547 | same as 3.1 |
| FreeCopy 1.8 | 685 | same as 3.1 |
| MCMaster | 685 | same as 3.1 |
| Yat-Z 1.1 | 685 | *fixed*: its ROLL button's font |
| Klondike (WallyWare) | 711 | licence screen |
| ABackup 2.00 | 780 | main menu; no backup made |
| MEM | 780 | start screen |
| BackGammon (Druzovic, Amor) | 849 | player selection |
| CDTV-Player | 849 | *fixed*: size of the "insert volume" requester; no CD played |
| ClickMe, MemoPad 1.1 | 146 | same as 3.1 |
| Aegis Draw Demo 1.00A | 29 | same as 3.1; empty drawing |
| Aegis Player (Ani Player 1.02) | 29 | file selector; no animation played |
| VT100 terminal | 29 | start screen |
| Hollywood Trivia | 423 | title screen |
| DirWork 1.30 | 508 | *fixed*: free space of RAM: |
| FastLife 1.1 | 608 | *fixed*: it never got past its first window |
| Vertex 1.28b (3D editor) | 608 | empty editor; no object loaded |
| VScape=PRender 1.02 (VideoScape to PageRender 3D) | 642 | main window; nothing converted |
| FindFile 1.01 | 729 | same as 3.1 |
| Digital Breadboard 1.1 | 844 | empty board |
| DiskPrint 3.59 demo | 844 | start screen |
| AddressMaster 1.20, AdressUmwandler 0.6 | 970 | *fixed*: requester text and an extra window |
| Eddie B's Training Log | 514 | *fixed*: its colours were lost |
| Conquest Combat Simulator | 533 | same as 3.1 |
| OctaMEDPlayer 1.01 | 533 | window; no module played |
| FullView | 869 | file requester |
| QuickFile 2.02 | 972 | same as 3.1 |

## Fails the same way on AmigaOS 3.1 (not lxa bugs)

| program | what happens on both systems |
|---|---|
| LightWave 3D 3.5 Layout via LightRAVE 3.1 | Layout opens; every top panel button quits it. LightWave needs the Video Toaster's libraries. |
| Caligari 2.4 (AGA) | "error initializing Caligari ... Bad input": it reads a configuration file no disk has. |
| Aladdin 4D 3.0 | "Cannot Locate Hardware Site License" (dongle). |
| `less` (Fish 20, 23, 119, 120 ...) | Needs `--classic`, where versions 1.1 to 1.3 run. With memory above 16 MB they stop with a Software Failure, as on AmigaOS 3.1 on an A4000: the window name overflows its buffer by one byte. |
| HPMan (Fish 153) | Its detached child never opens a window. |
| Labeler (Fish 435) | Stops with a runtime error. |
| firework.dark (Fish 835) | Writes past its table of 200 sparks when all are in use, over whatever memory follows; on lxa that can be its own Screen. |
| CRC (Fish 682) | Reads uninitialised memory; the output changes from run to run. |
| Eleven 1.x-era programs (Hoser, EgyptianRun, BackDrop, C64Emul, Cloud, VirusX ...) | Run on lxa's classic 68000 machine; open nothing on the A4000/68040 reference. |

## Third-party libraries

lxa never implements third-party libraries. Programs that asked for one of these need the real library
file in `LIBS:` or in their own drawer: environment.library, cando.library, decrunch.library,
gadget.library, din.library, isam.library, GWIN, dctv.library (VistaPro, optional), adpro.library
(MorphPlus, from the ADPro drawer). reqtools.library and arp.library ship with lxa.

## Adding an entry

Run the program on lxa and on the reference, write down what was done, and put it in the lowest level
the evidence supports. An application that matters should move to level B: a scenario in
`tests/scenarios/apps/` and a golden promoted from the reference (`rdd-reference` skill).
