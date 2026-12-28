# Fred Fish programs run on lxa (Windows build), 2026-12-20 to 2026-12-28

Generated from the sweep logs of forty-six random samples of twelve disks each (549 disks, 5067 programs).
Every hunk executable on a disk was started in classic mode (`LXA_CLASSIC=1`) without arguments or input and
left alone for about 12 emulated seconds. This is a start-up check, not a functional test; see
`doc/known-good.md` for what the statuses mean and for the programs compared with AmigaOS 3.1.
The statuses are those of the sweep that ran the disk; later fixes are not reflected.

| status | programs |
|---|---|
| window open | 1998 |
| exit 0 | 1664 |
| running without a window | 328 |
| exit 1-20 | 619 |
| other exit code | 327 |
| cpu exception | 128 |
| load error | 3 |

`exit 1-20` is nearly always a usage message or a missing file. `other exit code`, `cpu exception` and
`load error` were triaged round by round against 3.1 (fonts, keymaps and handlers run as programs, crash
demonstrations, programs that fail the same way on 3.1); the lxa bugs among them are fixed and listed in
`doc/known-good.md` and `doc/sweeps/2026-12-20-fish-sample.md`.

## Disk 3

- exit 0: `cforth/b2l`, `cforth/l2b`, `ff/ff`, `roff/tpr`
- exit 1-20: `cforth/forth`, `gothic/gothic`

## Disk 4

- window open: `mandel/mandel`, `MyCLI/MyCLI`
- exit 0: `banner/banner`, `kermit/kermit`
- exit 1-20: `bgrep/bgrep`, `bison/bison`, `bm/bm`, `grep/grep`

## Disk 7

- window open: `Hack`, `OLDHack`

## Disk 14

- window open: `amiga3d/amiga3d.lattice`, `gfxmem/gfxmem`, `pdterm/terminal.lattice`, `pdterm/terminal.manx`
- exit 0: `dex/dex.manx`, `dimensions/matfinder`, `filezap/filezap.lattice`, `filezap/filezap.manx`, `shell/sh.lattice`, `shell/sh.manx`, `termcap/testtcp`
- exit 1-20: `dimensions/4d`, `gi/gi.lattice`, `gi/gi.manx`
- other exit code: `dimensions/thre`

## Disk 15

- window open: `Blobs/Blobs`, `Blobs/Blobs.manx`, `Clock/clock.manx`, `Dazzle/Dazzle`, `Dazzle/Dazzle.orig`, `Fish/fish.lattice`, `Fish/fish.manx`
- exit 0: `OkidataDump/DumpWB`

## Disk 17

- exit 0: `showilbm`
- running without a window: `digiviewer`

## Disk 18

- window open: `AmigaDisplay/AmigaDisplay`, `Ash/ash`, `Browser/browser.lattice`, `Scrimper/scrimper.lattice`, `Scrimper/scrimper.manx`, `Xlisp1.6/xlisp.lattice`, `Xlisp1.6/xlisp.manx`
- exit 0: `MC68010/DeciGEL`, `PigLatin/pig.lattice`
- exit 1-20: `Multidim/multidim`

## Disk 20

- window open: `SpeechTerm/term`, `Ted/ted`
- exit 0: `Hd/hd.lattice`, `Hd/hd.manx`, `MandelBrots/showilbm`, `MultiTasking/example.lattice`, `Pack/pack`, `SetMouse2/SetMouse.lattice`, `SetMouse2/SetMouse.manx`
- exit 1-20: `AmigaToAtari/cvt`, `Hash/hash`
- other exit code: `DiskSalv/DiskSalv`
- cpu exception: `MultiTasking/example.manx`, `PortHandler/PortHandler`

## Disk 21

- window open: `mse`

## Disk 23

- exit 0: `c/LC`, `c/ROMWack`, `on Lattice C`
- running without a window: `lrecv`
- exit 1-20: `c/Alink`, `c/ATOM`, `c/LC1`, `c/LC2`, `c/ObjDump`, `c/OMD`

## Disk 26

- window open: `C-kermit/C-kermit`, `C-kermit/C-kermit.3.03`, `C-kermit/C-kermit.orig`
- exit 0: `Archx/archc`, `Archx/archx`, `Ps/ps`
- running without a window: `Ps/cpuhog`
- exit 1-20: `C-kermit/other/caboot`, `Ps/cpri`, `UnHunk/dl`, `UnHunk/unhunk`

## Disk 27

- window open: `LinesDemo/lines`
- exit 0: `Disassem/disassem`, `Disassem/disassem.orig`, `SafeMalloc/test`
- running without a window: `Hypocycloids/hypocycloid`

## Disk 28

- window open: `Cpp/cc/ccx`, `SuperBitMap/super`
- exit 0: `Cpp/cpp`
- exit 1-20: `Shar/shar`

## Disk 29

- window open: `AegisDrawDemo/DrawDemo`, `Cc/cc`, `Player/player`, `Vt100/vt100`
- exit 0: `Cc/filezap`, `Enough/enough`
- cpu exception: `Rubik/Rubik`

## Disk 30

- window open: `FontEditor/FontEdit`, `MenuEditor/MenuEditor`, `StarTerm/Starterm`
- exit 0: `FineArt/showilbm`
- other exit code: `FineArt/DPslide`

## Disk 32

- window open: `DosPlus2/print`, `DosPlus2/timer`, `MacView/MacView`, `Puzzle/Puzzle`, `Trails/Trails`
- exit 0: `DosPlus1/ASC`, `DosPlus1/bit`, `DosPlus1/CHR`, `DosPlus1/conv`, `DosPlus1/Help`, `DosPlus1/Input`, `DosPlus1/math`, `DosPlus1/wc`, `DosPlus2/AreaCode`, `DosPlus2/AutoNote`, `DosPlus2/col`, `DosPlus2/FixEd`, `DosPlus2/Lock`, `DosPlus2/Pref`, `DosPlus2/UnLock`, `ShowHAM/ShowHAM`
- running without a window: `Spin3/spin3`
- exit 1-20: `Sword/readme`

## Disk 33

- window open: `3dstars/3DStars`, `Dbuf.gels/dbuf.gels`, `DiskMapper/dm`, `Oing/oing`, `Sproing/Sproing`, `Stars/stars`, `TermPlus/term`, `Vt100/vt100`
- running without a window: `Bigmap/bigmap`, `MemView/memview`, `ScreenDump/ScreenDump`, `Sdb/sdb.lattice`, `Sdb/sdb.manx32`

## Disk 35

- window open: `ASendPacket/asendpacket`, `DirUtil/dirutil.lattice`, `DirUtil/dirutil.manx`, `DirUtil2/dirutil`, `FileRequester/gfdemo`, `MacView/MacView`, `QuickCopy/QuickCopy`, `QuickCopy/QuickCopy1.0A`, `QuickCopy/QuickCopy1.0EA`, `SpriteMaker/SpriteMaker`, `TriClops/Triclops/Triclops`
- exit 0: `Plop/plop`, `Tsize/tsize`
- running without a window: `PopCLI/popcli`, `ScrollPf/scrollpf.lattice`, `ScrollPf/scrollpf.manx32`, `SendPacket/sendpacket.lattice`, `SendPacket/sendpacket.manx16`, `SendPacket/sendpacket.manx32`
- exit 1-20: `ConsoleWindow/console`, `UnIfdef/unifdef`
- other exit code: `Tracker/Tracker`

## Disk 36

- window open: `Clock/clock`, `DietAid/DietAid`, `Fm/fm`, `Vc/vc`, `Vt100/vt100`, `YaBoing/YaBoing`
- exit 0: `Csh/csh`, `Echo/echo`
- exit 1-20: `Acp/acp`, `FixHunk/FixHunk`, `Lex/lex`
- other exit code: `KickBench/kick`

## Disk 37

- exit 1-20: `parser/parse`, `st`

## Disk 38

- window open: `CSquared/CSquared`, `Hp-10c/HP-10C`, `Reversi/reversi`, `Vdraw/vzoom`, `VoiceFiler/VoiceFiler`
- exit 0: `FixObj/FixObj`, `Handler/ihand`, `Jsh/jsh`, `NewStat/stat`, `Vdraw/fonts/apple/16`, `Vdraw/fonts/astra/16`, `Vdraw/fonts/boldtype/16`, `Vdraw/fonts/broadway/16`, `Vdraw/fonts/byte/8`, `Vdraw/fonts/colossal/8`, `Vdraw/fonts/count/8`, `Vdraw/fonts/countdown/16`, `Vdraw/fonts/cyber/16`, `Vdraw/fonts/expanded/16`, `Vdraw/fonts/flow/8`, `Vdraw/fonts/frankfurter/16`, `Vdraw/fonts/gothic/8`, `Vdraw/fonts/ninetys/16`, `Vdraw/fonts/outline/16`, `Vdraw/fonts/outline/8`, `Vdraw/fonts/pinball/16`, `Vdraw/fonts/pinocchio/8`, `Vdraw/fonts/pudgy/8`, `Vdraw/fonts/roman/16`, `Vdraw/fonts/roman/8`, `Vdraw/fonts/script/16`, `Vdraw/fonts/shadow/8`, `Vdraw/fonts/skinny/8`, `Vdraw/fonts/slant/8`, `Vdraw/fonts/slope/16`, `Vdraw/fonts/stop/8`, `Vdraw/fonts/typewriter/16`
- running without a window: `Handler/my-handler`, `IffDump/iffencode`, `Vdraw/More`
- exit 1-20: `IffDump/iffdump`, `UUdecode/uudecode`, `UUdecode/uuencode`
- other exit code: `IffDump/SeeILBM`
- cpu exception: `Vdraw/plotters/hpout`, `Vdraw/vdraw`, `Window/window`

## Disk 39

- window open: `Xlisp/xlisp`
- exit 0: `AnsiEcho/alist`, `AnsiEcho/cls`, `AnsiEcho/echo`
- exit 1-20: `AnsiEcho/ask`, `AnsiEcho/touch`
- other exit code: `Display/display`

## Disk 40

- window open: `Ahost/Ahost`, `AmigaMonitor/AmigaMonitor`, `Cosmo/cosmo`, `Dg210/D-210 Emulator`, `DirUtil/DU1_4`, `DosHelp/DOSHelper`, `SpriteEd/SpriteEd`, `X-Spell/x-spell`
- exit 0: `Arc/arc`, `AreaCode/AreaCode`, `PagePrint/pp`
- running without a window: `Dg210/MORE`, `PopCLI/popcli`
- other exit code: `Blink/BLink`

## Disk 41

- window open: `GetFile/testing`, `Lines/lines`, `Vt100/vt100`
- exit 0: `Csh/shell`, `SetFont/quartz/7`, `SetFont/terminal/7`
- other exit code: `SetFont/setfont`

## Disk 42

- window open: `MG`
- running without a window: `More`

## Disk 44

- other exit code: `ViewILBM/ViewILBM`

## Disk 47

- window open: `3D-Arm/arm`, `Juggler/Juggler`, `Vt100/vt100`

## Disk 48

- window open: `Bru/bru`, `Comm/comm`
- exit 0: `Csh2.04/My.lib/breakup`, `Csh2.04/shell`, `Csh2.04M/Shell`, `Du/du`
- running without a window: `Diskperf/diskperfa`, `MemWatch/MemWatch`
- exit 1-20: `Profiler/p1`, `Profiler/p2`

## Disk 49

- window open: `DirUtil/du`, `Polygon/Polygon2`
- exit 0: `QMouse/LaceTogl`, `QMouse/QMouse`
- exit 1-20: `Multidef/multidef`, `MyUpdate/myupdate`, `Touch/touch`
- cpu exception: `Cycloids/Hypocycloid3`, `Plot/Plot`, `Plot/plot2`, `Trees/BCS`

## Disk 50

- window open: `BreakOut/BreakOut`, `DiskZap/DiskZap`, `FirstSiliCon/sili`, `Missile/Missile`, `Sizzlers/Sizzlers`
- exit 0: `Wombat/sgTopaz.8`
- exit 1-20: `Asm/c/as`, `Wombat/Wtp`
- cpu exception: `PerfectSound/Perfect Sound`

## Disk 51

- exit 0: `Sq.Usq/sq`, `Sq.Usq/usq`
- exit 1-20: `Bison/bison`, `Compress/compress.b13`, `Compress/compress.b14`, `Compress/compress.b15`, `Compress/compress.b16`, `DifSsed/dif`, `DifSsed/ssed`

## Disk 53

- window open: `Animations/player`, `less`, `SpreadSheet/vc`
- exit 0: `ARCre/ARCre`, `Arp/Cd/cd`, `Arp/Cd/prompt`, `Arp/Echo/echo`, `Arp/Makedir/Makedir`, `Compiler/cc68k`
- exit 1-20: `Arp/Break/break`, `Arp/Chmod/chmod`, `Arp/Filenote/filenote`, `TarSplit/tarsplit`, `UUencode/uudecode`, `UUencode/uuencode`

## Disk 54

- window open: `Hanoi/hanoi`, `Ing/ing`, `Lav/lav`, `MidiTools/play`, `Tilt/tilt`
- exit 0: `MoreRows/morerows`
- running without a window: `ISpell/buildhash`, `MidiTools/record`
- exit 1-20: `ISpell/ispell`

## Disk 59

- window open: `Browser/Browser`, `Browser2/Browser`, `Clock/Clock with Font Selection`, `Clock/Clock with Set Function`, `Clock/Complete Clock`, `Clock/Simple Clock`, `Dme/dme`, `DropShadow/DropShadow`, `mCAD/mCAD`, `Supermort/Supermort`
- exit 0: `DropCloth/dropcloth`, `Robotroff/robotroff`
- running without a window: `Clock/more`
- exit 1-20: `FixWB/fixwb`

## Disk 61

- window open: `MicroEmacs/emacs`, `Terrain/sc`, `VSprites/vsprite.final`
- exit 0: `ATPatch/ATPatch`, `PearlFont/8`
- running without a window: `FillDisk/filldisk`
- other exit code: `LPatch/LPatch`

## Disk 62

- window open: `hack`, `HackIconII`
- exit 0: `About Hack`

## Disk 63

- window open: `HackIconII`, `Larn`
- exit 0: `About Larn`
- exit 1-20: `oldhackicon`

## Disk 64

- exit 0: `EXAMPLES/Old2ILBM`, `EXECUTABLE/IFFCheck`, `EXECUTABLE/ILBM2Raw`, `EXECUTABLE/ILBMDump`, `EXECUTABLE/Raw2ILBM`, `EXECUTABLE/Read8SVX`, `other.files/zapicon`, `ShowILBM`
- running without a window: `EXAMPLES/ScreenSave`
- other exit code: `Display`, `EXAMPLES/Uncycle`

## Disk 68

- window open: `MG1b/mg`
- exit 0: `c/XIcon`
- running without a window: `c/More`
- exit 1-20: `c/Compress`, `c/TarSplit`, `c/UnCompress`

## Disk 70

- window open: `AmigaMonitor/amon`, `BlackBook/by Lcc`, `DoTil/DoTil`, `GravityWars/GravityWars`, `Jobs/Jobs`, `Lens/Lens`, `Life-3d/Life3`, `Logo/logo`, `SetKey/SetKeyDemo`, `Vpg/VPG`
- exit 0: `Arc/arc`, `SetKey/ShowKey`
- cpu exception: `c/less`, `SetKey/clikeys`, `SetKey/edkeys`, `SetKey/zorkkeys`

## Disk 74

- window open: `Dme/dme`, `DropShadow/ds`, `mCAD/mCAD`
- exit 0: `Makemake/makemake`, `Random/testrnd`
- running without a window: `Cled/CLED`, `Control/control.ld`, `Units/units`
- exit 1-20: `TDebug/tdebug`, `XCopy/xcopy`
- cpu exception: `Less/less`, `Less/less.orig`

## Disk 82

- window open: `Adventure/adventure`, `AmicTerm/AMIC`, `D2D-Demo/Disk-2-Disk`, `DiskMan/DiskMan`, `DX-Synth/VoiceFiler`, `Panl/PANL`, `Rocket/rocket`, `Sand/Sand`
- cpu exception: `c/less`

## Disk 84

- window open: `BlitLab/blitlab`, `GravityWars/GravityWars`, `Viacom/viacom`
- exit 0: `Ed/ed`, `HunkPad/Avery/hunkpad`, `HunkPad/Hamilton/hunkpad`, `PopCLI/PopCLI`
- running without a window: `AudioTools/EXECUTABLE.FILES/audio.AmiC.exe`, `AudioTools/EXECUTABLE.FILES/audio.LatC.exe`, `AudioTools/EXECUTABLE.FILES/audio.ManxC.exe`, `PipeHandler/pipe-handler`
- other exit code: `PipeHandler/pipe-handler-l`
- cpu exception: `c/less`, `ScottDevice/scottdisk.device`

## Disk 85

- window open: `FileReq/test`, `RawIO/testraw`, `Rocket/rocket`, `Vnews/vnews`
- exit 0: `Csh/shell`, `Csh/shell.orig`, `ImageTools/brush2icon/brush2icon`, `ImageTools/compcmap/compcmap`, `ImageTools/filter/filter`, `ImageTools/hist/hist`, `ImageTools/iconize/iconize`, `ImageTools/itb/itb`, `ImageTools/recolor/recolor`, `Plot6/plot6`, `Rocket/dumpsprite`, `VMore/vmore`
- running without a window: `Hide/hide`
- cpu exception: `c/less`

## Disk 87

- window open: `Dme/dme`, `DropShadow/DropShadow`, `MunchingSq/ms2`, `Sc/sc`, `WBDualPF/wbdualpf`
- exit 0: `AutoIconOpen/AutoIconOpen`, `Claz/claz`, `Install/Bryce/install`, `MemWatch/memwatch`, `PalTest/paltest`, `Tek4695/4695`, `Yaiffr/main`
- running without a window: `Commodities/AutoPoint2`, `Commodities/IHelp`, `Commodities/NoCapsLock`, `ID-Handler/ID-handler`
- exit 1-20: `AdvSys/advcom`, `AdvSys/advint`, `Diff/diff`, `Elib/elib`, `MovePointer/MovePointer`, `MoveWindow/MoveWindow`, `Zoo/booz`, `Zoo/fiz/fiz`, `Zoo/zoo`
- other exit code: `ID-Handler/ID-handler-l`, `Install/Scott/myinstal`
- cpu exception: `c/less`

## Disk 90

- window open: `AmiGazer/AmiGazer`, `Conman/sideshow`, `IMandelVroom/IMandelVroom`, `NewDemos/newboxes`, `NewDemos/newlines`, `PrinText/PrinText`, `PrtDrvGen/PrtDrvGen`, `RainBench/RainBench`, `ShowPrint/SHOWPRINT_II`, `Sizzlers/Sizzlers`, `SpaceAce/SpaceAceDemo`, `Timer/Timer`
- exit 0: `Conman/conman`, `NewDemos/line-thing`, `PrtDrvGen/AssignPRT`, `PrtDrvGen/PrtDrvGen2`
- running without a window: `ShortCut/ShortCut`
- other exit code: `c/ViewILBM`
- cpu exception: `c/less`

## Disk 95

- window open: `CygnusEdDemo/ceddemo`, `CygnusEdDemo/MandFXP-D3`, `Gomf/Err1`, `Gomf/Err2`, `Gomf/Err4`, `PrinterStealer/PrinterStealer`
- exit 0: `Cmd/Cmd`, `Gomf/More`, `Journal/journal`, `Journal/playback`, `MergeMem/MergeMem`, `Record-Replay/Record`, `Record-Replay/Replay`
- running without a window: `Gomf/GOMF1.0`
- cpu exception: `c/less`, `Gomf/Err3`, `Gomf/Hey!`

## Disk 97

- window open: `GraphIt/graph`, `Juggler/Juggler`, `MouseReader/MouseReader`, `Splines/Spline`
- exit 0: `CutAndPaste/paste`
- exit 1-20: `CutAndPaste/cut`
- cpu exception: `c/less`

## Disk 102

- window open: `SiliCon/sili`
- exit 0: `c/xicon`, `Dbug/Lattice/factorial`, `Dbug/Manx32/factorial`, `Match_Stuff/Mat`, `Sectorama/sec`, `Xicon/Icon_Stuff/icontype`, `Xicon/Icon_Stuff/zapicon`, `Xicon/xicon`
- running without a window: `Dbug/Manx16/factorial`
- exit 1-20: `c/xcopy`, `Dbug/Lattice/analyze`, `Dbug/Manx16/analyze`, `Dbug/Manx32/analyze`, `Xicon/Icon_Stuff/setalternate`
- cpu exception: `c/less`

## Disk 106

- window open: `FUNCKEY/FUNCKEY`, `QUICKFLIX/QUICKFLIX`, `RISTINOLLA/RISTINOLLA`
- running without a window: `FUNCKEY/FHANDLER`
- other exit code: `C/VIEWILBM`
- cpu exception: `C/LESS`

## Disk 108

- window open: `DirMaster/DirMaster`, `Tek/tek`
- exit 0: `Dots-Perfect/DotsPerfect-MX80`, `MonIDCMP/MonIDCMP`, `Sectorama/sec`
- running without a window: `c/Ty`, `PrintPop/PrintPop`
- exit 1-20: `Zoo/booz`, `Zoo/zoo`
- other exit code: `AList/AList`
- cpu exception: `c/less`

## Disk 110

- exit 0: `Pdc/examples/make`, `Pdc/examples/PDC`
- running without a window: `Pdc/crt/TWtest`
- exit 1-20: `A68k/A68k`
- other exit code: `Pdc/examples/Blink`
- cpu exception: `c/less`

## Disk 111

- window open: `Gauge/Gauge`, `Mandel/Mandel`
- exit 0: `AmyLoad/load.device`, `HeliosMouse/HeliosMouse`
- running without a window: `PopLife/PopLife`
- exit 1-20: `AmyLoad/amyload`, `AssignDev/assigndev`, `Labels/alf`, `Labels/num`
- cpu exception: `c/less`

## Disk 114

- window open: `Vt100/vt100`, `Vt100/vt100.orig`, `WBLander/Etcetera/Gauge`, `WBLander/Etcetera/show`, `WBLander/Lander`
- exit 0: `CDecl/cdecl`, `WBLander/Etcetera/PR`
- cpu exception: `c/less`

## Disk 115

- window open: `Killer/Killer`, `Marketroid/Marketroid`
- exit 0: `c/xicon`, `Marketroid/fonts/robotron/6`, `Marketroid/fonts/robotron/8`
- cpu exception: `c/less`

## Disk 118

- window open: `HAMmmm/HAMmmm`, `Stars/Stars`, `WireDemo/wiredemo`
- exit 1-20: `c/Zoo`, `Empire/bin/EmpCre`, `Empire/bin/Empire`
- cpu exception: `c/less`

## Disk 119

- window open: `MicroEMACS/MicroEMACS.lattice`, `MicroEMACS/MicroEMACS.manx`
- cpu exception: `c/less`

## Disk 120

- window open: `Amoeba/AMOEBA`, `BackGammon/Hoser BackGammon`, `Bankn/bankn`, `Bankn/checkbook`, `Bankn/eoy`, `Bankn/expcodes`, `Bankn/inst`, `Bankn/openact`, `Bankn/query`, `Bankn/read_me_first`, `Bankn/reports`, `c/less`, `EgyptianRun/EgyptianRun`
- exit 1-20: `IconImage/IconImage`

## Disk 123

- exit 0: `Arp/C/Assign`, `Arp/C/cd`, `Arp/C/cp`, `Arp/C/Delete`, `Arp/C/echo`, `Arp/C/endif`, `Arp/C/failat`, `Arp/C/info`, `Arp/C/lab`, `Arp/C/makedir`, `Arp/C/path`, `Arp/C/prompt`, `Arp/C/quit`, `Arp/C/relabel`, `Arp/C/rename`, `Arp/C/stack`, `Arp/C/status`, `Arp/Tools/libs`, `Arp/Tools/Set`, `c/xicon`, `Car/ShowANIM`
- exit 1-20: `Arp/C/addbuffers`, `Arp/C/break`, `Arp/C/changetaskpri`, `Arp/C/else`, `Arp/C/filenote`, `Arp/C/if`, `Arp/C/Join`, `Arp/C/protect`, `Arp/C/skip`, `Arp/C/sort`, `Arp/C/Type`
- other exit code: `Arp/Tools/addlib`, `Arp/Tools/remlib`
- cpu exception: `c/less`

## Disk 129

- window open: `MRBackup/MRBackup2.0/MRBackup`, `MRBackup/MRBackup2.1/MRBackup`
- exit 0: `DosKwik/ReadKwik`, `DosKwik/RiteKwik`, `PaintJet/HP_PaintJet`, `Patch/Ver1.3/patch`
- exit 1-20: `Patch/Ver2.0/patch`
- cpu exception: `c/less`

## Disk 133

- exit 0: `Conman/ConHandler`, `Conman/ConMan`, `Conman/KeyMap`, `Conman/LoadLib`, `Conman/SetCMan`, `Overscan/Overscan`
- exit 1-20: `Conman/DropBuf`, `Conman/History`, `Conman/Push`, `Conman/Queue`, `Crc/crc`, `Crc/rls`
- cpu exception: `c/less`

## Disk 134

- window open: `BoingThrows/movie`, `Browser/Browser`, `Dme/dme`, `Library/The Library`, `SmartIcon/SmartIcon`
- exit 1-20: `Find/find`
- cpu exception: `c/less`

## Disk 140

- exit 0: `SBProlog/sbp/sim`
- running without a window: `c/more`

## Disk 141

- exit 0: `SmallC/SMC`
- exit 1-20: `SBProlog/zoo`
- cpu exception: `c/less`

## Disk 143

- running without a window: `Rim/Rim`
- cpu exception: `c/less`

## Disk 144

- cpu exception: `c/less`

## Disk 145

- window open: `Dnet/amiga/bin/dnet`, `Tab/tab`
- exit 0: `Csh/shell.2.07LM`, `DMouse/dmouse`, `DMouse/dmouse-handler`, `Dnet/amiga/bin/fterm`, `Dnet/amiga/bin/loadav`, `Dnet/amiga/bin/quitdnet`, `Tab/curtools.16`, `Tab/frettools.10`, `Tab/tab.8`, `Tab/timetools.15`, `TinyProlog/prolog`
- running without a window: `Dnet/amiga/bin/scli`, `Dnet/amiga/bin/scopy`, `Dnet/amiga/bin/sterm`
- exit 1-20: `Csh/sets/sets`, `Dnet/amiga/bin/putfiles`
- cpu exception: `c/less`

## Disk 146

- window open: `C-Light/C-LightII`, `C-Light/Documentation`, `C-Light/Video`, `c/dme`, `MemoPad/ClickMe`, `MemoPad/MemoPad`
- exit 0: `Blanker2/Blanker2`, `MemoPad/CheckMemo`
- exit 1-20: `C-Light/C-LightI`
- other exit code: `C-Light/View`
- cpu exception: `c/less`

## Disk 147

- window open: `mg`
- exit 1-20: `c/Zoo`
- cpu exception: `c/less`

## Disk 148

- window open: `Fme/fme`, `Fme/fme.bk`, `Scrambler/SCRAMBLER`
- exit 0: `Fme/chgcolor`, `Fme/Fonts/sg_topaz/8`, `Fme/Fonts/sg_topaz/9`, `Fme/objcount`, `HandyIcons/HandyIcons`
- running without a window: `c/more`, `EFJ/EFJ`
- exit 1-20: `HandyIcons/HandyWB`
- cpu exception: `c/less`

## Disk 149

- window open: `DX-VoiceSorter/voicesorter`, `Keep/keep`
- running without a window: `c/more`, `Scheme/Scheme`
- other exit code: `AnimalSounds/ssp`
- cpu exception: `c/less`, `Less/less`

## Disk 150

- window open: `Airfoil/airfoil`, `Airfoil/circfoil`, `Iconizer/Iconizer`
- exit 0: `Iconizer/icon2ptr`, `StealMemBoot/stealmemboot`
- exit 1-20: `ExecLib/test`, `Pilot/PILOT`
- other exit code: `Pilot/demopilot`
- cpu exception: `c/less`

## Disk 152

- window open: `Blk/Sample_mot`, `UUCP/c/AmigaCron`, `UUCP/c/from`, `UUCP/c/mail`, `UUCP/c/readmsg`, `UUCP/c/rmail`, `UUCP/c/uucico`, `UUCP/c/uuname`, `UUCP/c/uux`, `UUCP/c/uuxqt`, `UUCP/c/vi`
- exit 0: `RunBack/RunBack`, `UUCP/c/brun`, `UUCP/c/unshar`
- exit 1-20: `UUCP/c/14compress`, `UUCP/c/compress`, `UUCP/c/tarsplit`, `UUCP/c/uucp`, `UUCP/c/uudecode`, `UUCP/c/uuencode`, `UUCP/c/uupoll`
- cpu exception: `c/less`

## Disk 153

- window open: `Dme/dme`, `HP11/hp11`, `HPMan/hpman`
- running without a window: `Synthemania/SYNTHEMANIA`
- cpu exception: `c/less`

## Disk 154

- window open: `AssemblyDemos/BEDOO`, `AssemblyDemos/LOGIC`, `AssemblyDemos/SORRY`, `Utilities/DClock`, `VIRUS_ALERT!/VA2.01`, `VIRUS_ALERT!/VIRUS_ALERT!`, `VirusX/virusx`
- exit 0: `Ada/Ada`, `DiskLib/lib`, `DiskLib/tolib`, `Guardian/Creator`, `Guardian/Guardian`, `PrintSpool/Print`, `Utilities/Cal`, `Utilities/UnDelete`, `Utilities/WhereIs`, `Wicon/runback`, `Wicon/wicon`
- running without a window: `AssemblyDemos/vision1`, `AssemblyDemos/vision3`, `c/more`, `PrintSpool/Spool`, `Wicon/SmallWicon`
- cpu exception: `AssemblyDemos/BootBlockExecutive`, `AssemblyDemos/grafos`, `c/less`

## Disk 156

- window open: `Blocks2/Blocks2`
- exit 0: `OOPS!/Oops!`
- running without a window: `Go64/Go64`
- exit 1-20: `Flex/Flex1/flex`, `Flex/Flex2/flex`
- cpu exception: `c/less`

## Disk 157

- window open: `AmicForm/AmicFormV1.3`, `AnimBalls/animballs`, `ECPM/ecpm`, `ECPM/ecpmt`, `KeyFiler/KeyFiler`, `ScreenZap/ScreenZap`
- exit 0: `60or80/60or80`, `BootBack/bootback`, `SetPrefs/SetAMIGA`, `Xicon/xicon`
- other exit code: `60or80/cli_60or80`
- cpu exception: `c/less`

## Disk 160

- window open: `MemoPad/ClickMe`, `MemoPad/MemoPad`
- exit 0: `Calls/Calls`, `DMouse/dmouse`, `DMouse/dmouse-handler`, `M4/M4`, `MemoPad/CheckMemo`
- running without a window: `Dis/dis`, `NeuralNets/bpsim`
- exit 1-20: `Check/check`, `DWIP/DWIP`
- cpu exception: `c/less`

## Disk 162

- window open: `Avi/Avi`, `CLI_Utilities/SetPrompt/SetPrompt`, `LabyrinthII/Labyrinth_II`, `SetPALorNTSC/TDemo`, `TES/TES`
- exit 0: `CLI_Utilities/Install/Install2`, `CLI_Utilities/Makexe/makexe`, `CLI_Utilities/Makexe/stdexe`, `CLI_Utilities/Split/Split`, `CLI_Utilities/StripBin/Stripbin`, `CLI_Utilities/Tree/Tree`, `SetPALorNTSC/SetNTSC`, `SetPALorNTSC/SetPAL`
- running without a window: `Dark/Dark`, `UnknownGirl/UnknownGirl`
- exit 1-20: `CLI_Utilities/Filter/Filter`, `CLI_Utilities/Ins_returns/Insert_returns`, `CLI_Utilities/Wordcount/Wordcount`, `Flow2Troff/Flow2Troff`, `Iffar/iffar`
- other exit code: `CLI_Utilities/PWFix/PWFix`, `CLI_Utilities/XChar/xchar`
- cpu exception: `c/less`

## Disk 163

- window open: `Bankn/ckbook`, `Bankn/eoy`, `Bankn/excodes`, `Bankn/openact`, `Bankn/query`, `Bankn/readme`, `Bankn/reports`, `FiveInLine/FiveInLine`, `MachII/MachII`, `ReadmeMaster/ReadmeMaster`
- exit 0: `PcPatch/PcC3.5`, `PcPatch/PcF3.5`, `View/View`
- cpu exception: `c/less`

## Disk 167

- window open: `CloseMe/CloseMe`, `DSM/DSM`, `DSM/DSMsample2`, `DSM/DSMsample3`, `DSM/DSMsample4`
- exit 0: `CDecl/CDecl`, `DSM/DSMsample1`, `MRPrint/MRPrint`, `Smus3.6a/smus3.6a`
- running without a window: `SoundDemos/VISIONSOUND2`, `SoundDemos/VISIONSOUND3`, `SoundDemos/VISIONSOUND4`
- exit 1-20: `CLIcon/CLIcon`
- cpu exception: `c/less`, `SoundDemos/VISIONSOUND1`

## Disk 169

- exit 0: `src/dres/util/testarg`, `src/dres/util/x`
- exit 1-20: `src/dres/util/gtd`, `src/dres/util/test`, `src/dres/util/testipc`
- cpu exception: `c/less`

## Disk 170

- window open: `Aftterm/aftterm`, `FastText/Ftest`, `MRBackup/MRBackup`, `PtrAnim/pa`, `Surf/Surf`, `Turbo/Turbo`
- exit 0: `FastText/8`, `PtrAnim/KillPointer`, `PtrAnim/merge`
- exit 1-20: `Dis6502/Dis`
- other exit code: `Surf/mergergb`
- cpu exception: `c/less`

## Disk 171

- window open: `AZComm/AZComm`, `Maze/3DDemo`, `Maze/SpeedDemo`, `Xoper/Xoper`
- cpu exception: `c/less`

## Disk 172

- window open: `DataToObj/DataToObject`, `Handshake/Handshake`, `PopInfo/PopInfo`, `ProCalc/ProCalc`
- exit 0: `ProCalc/fonts/ProCalc_f/18`, `ProCalc/PC_prt`
- running without a window: `MFix/MFix`
- exit 1-20: `Spiff/Spiff`
- cpu exception: `c/less`

## Disk 174

- window open: `Castle/Castle`, `Tunnel/Tunnel`
- exit 0: `Print1.2/Print`, `Sh/sh`, `Strings/Strings`
- exit 1-20: `TitlePage/TitlePage`
- cpu exception: `c/less`

## Disk 175

- window open: `Furnish/Furnish`, `Plot/Plot`, `SafeBoot/SafeBoot`, `VirusX/VirusX`, `Zippy/Zippy`
- exit 0: `c/more`, `Elements/Elements`, `Elements/fonts/CAMM/5`, `Elements/fonts/CAMMTopaz/8`, `Elements/fonts/element/12`, `SendMorse/SendMorse`, `WBDepth/WBDepth`, `Zippy/FileInfo`
- other exit code: `VirusX/kv`
- cpu exception: `c/less`

## Disk 176

- exit 0: `HyperNet/HyperNet2`
- exit 1-20: `c/BooZ`
- cpu exception: `c/less`

## Disk 177

- exit 0: `ASpice/Spice`, `DiskSalv/DiskSalv`, `Marge/Marge`
- running without a window: `Path/path-handler`
- exit 1-20: `Jask/Jask`
- cpu exception: `c/less`

## Disk 180

- window open: `Browser/BgBrowser`, `Browser/Browser`, `Jed/Jed`, `NoVirus/NoVirus`, `TrekTrivia/Trek-Trivia`
- exit 0: `c/more`, `GeoTime/fonts/flow_thin/8`, `GeoTime/geotime_g`, `GeoTime/geotime_m`, `GPrint/GPrint`, `Jed/echo`, `RepString/RepString`
- running without a window: `Jed/more`
- other exit code: `c/viewilbm`
- cpu exception: `c/less`

## Disk 186

- window open: `Cards'O'Rama/Cards'O'Rama`, `SimCPM/simcpm`, `SimCPM/simcpm010`
- exit 0: `QT2/qt2`
- exit 1-20: `A68k/A68k`, `c/zoo`
- cpu exception: `c/less`

## Disk 188

- window open: `BootIntro/BootIntro`, `ExecDis/convert`, `FracGen/FracGen`, `MemoryClock/MClock`, `MinRexx/freedraw`, `MinRexx/origfreedraw`, `TextDisplay/TextDisplay`
- exit 0: `ExecDis/dis`, `FastGro/FastGro`
- running without a window: `ExecDis/pipe.device`, `Null/null-handler`
- exit 1-20: `DiffDir/DiffDir`
- other exit code: `FracGen/Pictures/Display`
- cpu exception: `c/less`

## Disk 189

- window open: `Uedit/UES`
- running without a window: `Mackie/mackie`
- cpu exception: `c/less`

## Disk 191

- window open: `BlitLab/blitlab`, `Blk/pro`, `Pz15/Pz15`
- exit 0: `FileBootBlock/FileBootBlock`
- exit 1-20: `Blk/blk`, `ISpell/buildhash`, `ISpell/ispell`
- cpu exception: `c/less`

## Disk 194

- window open: `Moria/moria`
- exit 0: `Moria/more`
- cpu exception: `c/less`

## Disk 195

- cpu exception: `c/less`

## Disk 196

- exit 0: `c/loadpic`
- exit 1-20: `HamPics/screen`
- cpu exception: `c/less`

## Disk 197

- window open: `Stevie/stevie`
- exit 0: `c/more`, `Nro/prnro`
- exit 1-20: `CTags/ctags`, `Find/find`, `FixHunk/FixHunk`, `Nro/nro`
- cpu exception: `c/less`

## Disk 198

- window open: `Charon/Charon`
- exit 0: `Charon/Lapis/21`, `Charon/Projector`
- other exit code: `Charon/Play`

## Disk 199

- window open: `MIDIsoft/Roland_S-220`, `SnipDemo/Snip_1.23`, `SnipDemo/Tools/Convert`
- exit 0: `ASimplex/ASimplex`, `Csh/Shell`, `Pyro/RunBack`, `Viewer/Sho`
- running without a window: `Pyro/Pyro`, `SnipDemo/More`
- cpu exception: `c/less`

## Disk 201

- window open: `Draco/c/Ded`
- exit 0: `Draco/c/iffCheck`, `Draco/c/OneLine`, `Draco/Other-Stuff/Play8SVX`, `Draco/Other-Stuff/ShowILBM`, `Draco/Other-Stuff/winter`
- exit 1-20: `Draco/c/Cmp`, `Draco/c/Draco`, `Draco/c/Time`, `DropCloth/dropcloth`
- other exit code: `Draco/c/Blink`
- cpu exception: `c/less`, `Draco/c/Colours`

## Disk 203

- window open: `Examples/AudioDev/NewAudio`, `Examples/FileIO/CopyLib`, `Examples/FileIO/TestFileIO`, `Examples/SpeechToy/Speechtoy`
- exit 0: `Examples/SAMP/ToSAMP`, `GurusGuide/intrmon`, `GurusGuide/simple`, `GurusGuide/simpler`, `GurusGuide/swi`
- running without a window: `Examples/Task/Task`, `Examples/TypeAndTell/TypeAndTell`, `GurusGuide/audio`, `GurusGuide/cia`, `GurusGuide/copper`, `GurusGuide/serial`, `Isam/demo`
- other exit code: `GurusGuide/swimsg`, `GurusGuide/tasksig`
- cpu exception: `c/less`

## Disk 205

- window open: `BallyII/BallyII`, `BattleForce/BattleForce`, `BattleForce/Map_Editor`, `Chess/Chess`
- exit 0: `BattleForce/c/more`, `BattleForce/fonts/Siesta/11`, `BattleForce/fonts/Siesta/8`, `BattleForce/fonts/Siesta/9`, `c/more`
- cpu exception: `c/less`

## Disk 208

- exit 0: `c/showanim`, `c/xicon`
- cpu exception: `c/less`

## Disk 209

- exit 1-20: `c/zoo`, `Dps/dps`
- cpu exception: `c/less`

## Disk 210

- window open: `Calc/Calc3.0`, `LabelPrint/LabelPrint`, `LabelPrint/LabelPrintE`, `NuHand/newmovie`
- cpu exception: `c/less`

## Disk 215

- window open: `MandelVroom/MandelVroom`
- cpu exception: `c/less`

## Disk 216

- window open: `BackDrop/backdrop`, `c/less`, `C64Emul/C64`, `Cloud/Cloud`, `VirusX/VirusX`, `Wanderer/bin/Wanderer`
- exit 0: `PrtSpool/RemPRT`
- running without a window: `PrtSpool/spool-handler`
- exit 1-20: `PrtSpool/Print`, `PrtSpool/PrintC`
- other exit code: `VirusX/kv`, `Wanderer/bin/fonts/wanderer/8`

## Disk 219

- exit 1-20: `c/zoo`, `Mv/mv`
- cpu exception: `c/less`

## Disk 222

- window open: `MemGauge/MemGauge`
- exit 0: `Mischief/Mischief`
- exit 1-20: `c/zoo`
- cpu exception: `c/less`

## Disk 224

- window open: `PetersQuest/game`
- exit 0: `c/more`, `Who/Who`
- exit 1-20: `CLImax/CLImax`, `CLImax/MoveSys`, `KickMem/KickMem1`, `KickMem/KickMem2`, `MoreIsBetter/Fenestrate`, `MoreIsBetter/V`, `Xebec/Parx`, `Xebec/Scum`
- cpu exception: `c/less`

## Disk 225

- window open: `AmigaTCP/bin/net`, `AmigaTCP/bin/telnetp`
- exit 0: `MyMenu/MyMenu`
- cpu exception: `c/less`

## Disk 227

- window open: `PickPacket/PickPacket`
- exit 0: `MidiLib/c/mm`, `MidiLib/c/r`, `MidiLib/c/stat`
- exit 1-20: `MidiLib/c/dmf`, `MidiLib/c/ht`, `MidiLib/c/playmf`, `MidiLib/c/rsx`, `MidiLib/c/tsx`, `MidiLib/c/ychk`, `MidiLib/fd/bind`, `MidiLib/fd/zlib`
- cpu exception: `c/less`

## Disk 228

- window open: `Az/AZ`, `Glib/glib`, `JazzBench/WB/WBsetup`, `Xoper/Xoper`
- exit 0: `JazzBench/WB/WBabout`, `JazzBench/WB/WBcal`, `JazzBench/WB/WBcolrefr`, `JazzBench/WB/WBcool`, `JazzBench/WB/wbdisk`, `JazzBench/WB/WBiconize`, `JazzBench/WB/WBinfo`, `JazzBench/WB/WBleodie`, `JazzBench/WB/WBLibEdit`, `JazzBench/WB/WBlist`, `JazzBench/WB/WBrefr`, `JazzBench/WB/WBserver`, `JazzBench/WB/WBTool`, `JazzBench/WB/WBwincolr`, `JazzBench/WB/WBwindow`
- other exit code: `JazzBench/WB/WBaudio`, `JazzBench/WB/WBinput`
- cpu exception: `c/less`

## Disk 236

- window open: `Heart3d/heart3d`
- exit 0: `Ls/ls`, `Proc/proc`, `XprZmodem/xprzmodem.nosflush`
- running without a window: `AmigaBench/AmigaBench`, `DiskHandler/disk-handler`
- cpu exception: `c/less`

## Disk 237

- window open: `DPlot/NTSC_dplot`, `DPlot/PAL_dplot`, `ILBMLib/ANIMInfo`, `ILBMLib/CopyLib`
- exit 0: `c/ct`, `CType/CLI-Only/CLS`, `CType/CLI-Only/PlusCR`, `CType/CLI-Only/StripCR`, `CType/CLI-Only/StripLF`, `CType/CType1.0/CType`, `ILBMLib/ShowPic`, `Speed/speed`
- cpu exception: `c/less`

## Disk 239

- window open: `JGoodies/Evolution/Evolution4`, `JGoodies/HAMmmm2/HAMmmm2`, `JGoodies/HeadClean/HeadClean`, `JGoodies/Mandelbrot/Mandelbrot!`, `JGoodies/NeuralNets/J4Neural`, `JGoodies/Textra/Textra`
- exit 0: `c/more`, `JGoodies/Guru/guru`, `JGoodies/H2J/H2J`
- running without a window: `JGoodies/FFT/saw.fft`, `JGoodies/JustBeeps/JustBeeps`
- cpu exception: `c/less`

## Disk 240

- window open: `c/MuchMore`
- exit 0: `CrossDOS/DiskChk`, `CrossDOS/mfm.device`, `CrossDOS/Mount`, `CrossDOS/TDPatch12`, `CrossDOS/TDPatch13`, `RunBack/runback`
- running without a window: `CrossDOS/MSDOSFileSystem`, `CrossDOS/rawcopy`
- exit 1-20: `CrossDOS/kill`, `Dis/Dis/Dis`
- other exit code: `c/viewilbm`, `CrossDOS/devinfo`

## Disk 242

- window open: `c/MuchMore`, `FileReq/FileReq_demo`, `FullView/FVCompress`, `Image-Ed/Image-Ed`, `JAR/JAR`, `JPClock/JPClock`, `PaletteReq/PaletteReq_demo`, `PopInfo/PopInfo`, `PPrefs/PPrefs`, `ZeroVirus/BrainRun`, `ZeroVirus/UDBF`, `ZeroVirus/ZeroVirus`
- exit 0: `BootBlocks/BBInstall`, `Check4Mem/Check4Mem`, `CustReq/CustReq`, `FullView/FullView`
- cpu exception: `BootBlocks/NoFastMemBootBlock`, `BootBlocks/StandardBootBlock`

## Disk 245

- window open: `ATOF/ATOF`, `BootIntro/BootIntro-NextGeneration`, `c/MuchMore`, `Fenster/Fenster`, `Fenster/OpenWindow`, `PathMaster/FS`, `PathMaster/lattice/FS`, `PathMaster/manx/FS`, `Reversi/RevComp`
- exit 0: `Vlt/VLT`

## Disk 246

- window open: `c/MuchMore`, `LabelPrint/LabelPrint`, `NComm/NComm`
- exit 0: `NComm/NComm2.8`, `NoClick/NoClick3.6`, `ScreenShare/addscr`, `ScreenShare/addsym`, `ScreenShare/showscr`
- other exit code: `c/viewilbm`, `Dmake/dmake`, `NComm/NComm1.8`, `Ty/src/ty`, `Ty/ty`

## Disk 248

- window open: `AmiGantt/AmiGantt`, `c/MuchMore`, `Flipper/Flipper`, `Maze/EasyMaze`, `Maze/Maze`, `Maze/PrintEasyMaze`, `Maze/PrintMaze`, `NetHandler/util/netstat`
- exit 0: `CLI-Colors/CLI-Colors`, `Maze/EasyMaze-Lace`, `Maze/Maze-Lace`, `Maze/PrintEasyMaze-Lace`, `Maze/PrintMaze-Lace`, `NetHandler/util/handd`, `NetHandler/util/netmount`, `NetHandler/util/shutdown`
- running without a window: `NetHandler/handler/netdnet-handler`, `NetHandler/server/netdnet-server`, `Regex/tester`
- exit 1-20: `Regex/tinygrep`

## Disk 250

- window open: `ASimplex/ASimplex`, `c/MuchMore`, `Gravity-Well/Gravity-Well`, `Paranoids/Paranoids`, `RPSC/RPSC`

## Disk 251

- window open: `DiskSpeed/DiskSpeed`, `Linstrom/Demon/demon`, `Linstrom/Demon/demon2`, `Linstrom/Fish_Tank/fish`, `Linstrom/Mountain/mountain`, `Linstrom/Turmites/turmites`, `Linstrom/Turmites/turmites2`, `Monopoly/monopoly.game`
- exit 0: `c/MuchMore`, `DiskSalv/DiskSalv`, `RoadRoute/RoadRoute`
- running without a window: `Linstrom/Fish_Tank/show`
- exit 1-20: `Debug/Debug`

## Disk 252

- window open: `CrossDOS/Install_MSDOSFS`, `TrekTrivia/tt-v1`, `Zerg/Zerg`
- exit 0: `c/MuchMore`, `CrossDOS/C/MOUNT_JDS`, `CrossDOS/DEVS/mfm.device`, `CrossDOS/PD/mount`
- running without a window: `CrossDOS/L/MSDOSFileSystem`
- exit 1-20: `CrossDOS/C/TDPatch12`, `CrossDOS/C/TDPatch13`, `CrossDOS/Utilities/DiskChk`, `CrossDOS/Utilities/Kill`, `CrossDOS/Utilities/MDiskCopy`

## Disk 255

- window open: `CyclicSpace/CyclicSpace`, `MakeIcon/MakeIcon`, `MED/English/MED1.12e`, `MED/Finnish/MED1.12f`, `RolandD110/Roland_D-110`, `RolandS220/Roland_S-220V2.0`, `SunMaze/ANiceDayInTheMaze`
- exit 0: `c/MuchMore`, `MED/English/MEDPlayer1.10e`, `MED/Finnish/MEDPlayer1.10f`, `MED/Player_Source/MED2C`

## Disk 257

- window open: `ColorReq/ColorTEST`, `FileIO/CopyLib`, `FileIO/CustomList`, `FileIO/TestFileIO`, `Vlt/VLT`, `Vlt/VLTjr`
- exit 0: `c/MuchMore`, `Vlt/fonts/vltgraph/11`, `Vlt/fonts/vltgraph/8`, `Vlt/Ping`
- other exit code: `Vlt/fonts/vlt132/8`, `Vlt/fonts/vltgraph132/8`

## Disk 258

- exit 0: `Backup/backup`, `c/MuchMore`, `DMouse/c/blanker`, `DMouse/c/dlineart`, `DMouse/c/dmouse`, `DMouse/l/dmouse-handler`, `STReplay/DEMOS/Play`
- running without a window: `DMouse/l/null-handler`

## Disk 259

- exit 0: `c/MuchMore`
- running without a window: `Efj/EFJ`

## Disk 260

- window open: `Accordion/Accordion Demo`, `Calculation/Calculation Demo`, `SeaHaven/SeaHaven Demo`
- exit 0: `c/MuchMore`, `CCLib/loc`, `CCLib/nukelib`, `CCLib/test`

## Disk 263

- window open: `Sentinel/3.5_Megabyte_Version`, `Sentinel/3_Megabyte_Version`
- exit 0: `c/MuchMore`, `Sentinel/HD_3.5_Megabyte_Version`, `Sentinel/HD_3_Megabyte_Version`, `Sentinel/projector`, `Sentinel/sound.mod`

## Disk 265

- exit 0: `VAUX-Killer/MoviePlayer`

## Disk 268

- window open: `Doctor_A/movie`, `Klide/Klidex`, `OnlyAmiga/roing`, `OnlyAmiga/SpriteAdjust`
- exit 0: `c/MuchMore`, `OnlyAmiga/FONTS/RHOSemBold/40`
- running without a window: `OnlyAmiga/RobsDemo89`
- other exit code: `OnlyAmiga/FONTS/topaz/11`

## Disk 269

- window open: `Calendar/calendarfactory`, `PropGadget/PropGadget_A000`, `PropGadget/PropGadget_A020`, `ShowDisk/Show_Disk`, `SpinPointer/SpinPointer`
- exit 0: `c/MuchMore`, `RadBoogie/play.pak`, `RadBoogie/radboogie`
- other exit code: `RadBoogie/play`

## Disk 287

- window open: `FullView/FullView`, `FullView/FVCompress`, `JPDirUtil/JPDirUtil`, `MouseCoords/MouseCoords`, `OSK/OSK`, `PopDir/PopDir`, `VirusX/VirusX`, `ZeroVirus/BrainRun`, `ZeroVirus/ZeroVirus`
- exit 0: `c/MuchMore`, `UnShar/unshar`
- exit 1-20: `DAsm/c/dasm`, `DAsm/c/ftohex`, `VirusX/kv/kv`

## Disk 305

- window open: `Fenster/Fenster`, `PrFont/reqtst`, `Reversi/RevCompV2.0`
- exit 0: `c/MuchMore`, `c/Xicon`, `Obsess/Obsess-O-Matic 1.0`, `PrFont/prfont`
- running without a window: `Mackie/mackie`
- exit 1-20: `Lhwarp/Lhwarp`

## Disk 321

- window open: `DezHexBin/dhb`, `Ifs/ifsout`, `Turtle/TurtleDemo`
- exit 0: `c/MuchMore`, `c/Xicon`, `IconJ/AtatJ`, `IconJ/IconJ`, `Planets/moonphase`, `Planets/planet`, `Whereis/whereis`
- exit 1-20: `UnixDirs/UnixDirs/UnixDirs`

## Disk 322

- window open: `Gwin/examples/clipdemo`, `Gwin/examples/colormap2`, `Gwin/examples/geomap`, `Gwin/examples/menu`, `Gwin/examples/placeobject`, `Gwin/examples/request`, `Gwin/examples/rubberbandbox`, `Gwin/examples/screentypes`, `Gwin/examples/speedy`
- exit 0: `c/MuchMore`
- exit 1-20: `Gwin/examples/graph`, `Gwin/examples/spiceplot`

## Disk 324

- window open: `ANSIEd/Demo`, `DiskFree/DiskFree`, `DPFFT/dpfft`
- exit 0: `c/MuchMore`, `Mailchk/amiga/bin/mailchk`
- running without a window: `Tetris/sound`
- cpu exception: `Tetris/tetris`

## Disk 326

- window open: `DispMod/dispmod`, `MicroTerm/microterm`, `NeuronalNets/HammingNet`, `NeuronalNets/HopfieldNet`, `NeuronalNets/MaskNet`, `NeuronalNets/PatternEd`
- exit 0: `c/MuchMore`, `CBDump/cbdump`, `Itb/itb`, `PopScreen/pops`, `Snap/settings`, `Snap/snap`, `VSnap/snap`

## Disk 327

- window open: `ARTM/artm_ntsc`, `ARTM/artm_pal`, `MRBackup/MRBackup`, `Softfont/portolan`
- exit 0: `c/MuchMore`, `c/Xicon`, `MM/MM`, `Msh/c/die`
- running without a window: `Msh/l/MessyFileSystem`
- exit 1-20: `Msh/c/ignore`, `Msh/c/messyfmt`, `Msh/devs/messydisk.device`

## Disk 330

- window open: `Palette/palette`, `Vt100/Vt100.NoRexx`, `Vt100/Vt100.WithRexx`
- exit 0: `c/lharc`, `c/MuchMore`, `c/Xicon`, `Mostra/M`, `XprKermit/wart`

## Disk 331

- window open: `CRobots/CRobots`, `LhArcA/LhArcA`, `PatchLoadSeg/testloadseg`, `VirusUtils/viruskiller`
- exit 0: `c/MuchMore`, `c/Xicon`, `Csh/Shell`, `Lvr/lvr`, `NTSC-PAL/BootNTSC`, `NTSC-PAL/BootPAL`, `NTSC-PAL/NTSC`, `NTSC-PAL/PAL`, `PatchLoadSeg/patchloadseg`, `VirusUtils/virushunter`
- exit 1-20: `Iff2Ex/iff2ex`

## Disk 333

- window open: `MultiPlot/MultiPlot`
- exit 0: `c/lharc`, `c/MuchMore`, `MultiPlot/plot2draw`, `MultiPlot/plot2mcad`, `MultiPlot/source/plt2dr_src/p2d`, `MultiPlot/source/plt2dr_src/plot2draw`, `MultiPlot/txt_2_icad`
- other exit code: `c/viewilbm`

## Disk 334

- exit 0: `c/MuchMore`, `PPMore/PPMore`, `PPShow/PPShow`, `WhatIs/Whatis`
- exit 1-20: `c/zoo`

## Disk 335

- window open: `BoingDemo/Boing!DEMO`, `SeeHear/SeeHear`
- exit 0: `c/MuchMore`, `DTC/Dtc2`

## Disk 338

- window open: `SASTools/Vibrator/Interlace`, `SASTools/Vibrator/Vibrator`, `SID/SID`
- exit 0: `c/lharc`, `c/MuchMore`, `SASTools/BigCLI/BigCLI`, `SASTools/M2ouse/M2ouse`, `SASTools/VirusTools/JAFVK`, `SASTools/VirusTools/KillRLE`
- running without a window: `SASTools/EatIT/EatIT`, `SASTools/MCP/turboMCP`, `SASTools/UFO/UFO`, `SASTools/WBruise/WBruise`

## Disk 340

- window open: `SpeakerSim/SpkrSimDemo`
- exit 0: `c/lharc`, `c/MuchMore`

## Disk 341

- exit 0: `c/MuchMore`

## Disk 343

- window open: `SnakePit/SnakePit`, `SoftSpan/SoftSpan`
- exit 0: `c/lharc`, `c/MuchMore`

## Disk 344

- window open: `Keyboard/RawDemo`
- exit 0: `c/lharc`, `c/MuchMore`

## Disk 345

- window open: `CRobots/CRobots`, `Roses/Roses`, `VcEd/VcEd`
- exit 0: `c/MuchMore`, `c/Xicon`, `Du/du`, `MemFrag/MemFrag`, `UnShar/unshar`
- exit 1-20: `GetImage/GetImage`, `GetImage/gi`, `X2X/x2x`

## Disk 346

- window open: `Az/AZ_English/AZ`, `Az/AZ_Francais/AZ`, `CassEti/CassEti`, `TextPaint/TextPaint`
- exit 0: `Az/AZ_English/AZ_Short/AZ`, `Az/AZ_Francais/AZ_Court/AZ`, `c/MuchMore`, `FME/FME`, `PacketSupport/packettest`, `PatchNTSC/PatchNTSC`, `TextPaint/demo.climod`, `Timetest/Timetest`
- exit 1-20: `WBD/WBD`
- cpu exception: `GoWB/GoWB`

## Disk 347

- window open: `Cursor/Cursor`, `Cursor/Example`, `Drip/DripGame`
- exit 0: `c/MuchMore`

## Disk 349

- window open: `MED/English/MED2.00e`, `MED/Finnish/MED2.00f`
- exit 0: `c/MuchMore`, `MED/English/MEDPlayer`, `MED/Finnish/MEDPlayer`, `MED/MEDPatch/MEDPatch`

## Disk 353

- exit 0: `c/lharc`, `c/MuchMore`
- running without a window: `NorthC/Unpack`
- exit 1-20: `CompDisk/CompDisk`, `CompDisk/DecompDisk`

## Disk 362

- window open: `ArchEdge/ArchEdge`, `Fenster/Fenster`, `Imperium_Romanum/Imperium Romanum`, `Rubik/Rubik`
- exit 0: `c/MuchMore`, `PUZZ/puzz`, `sMOVIE/sMOVIE`
- running without a window: `KeyMenu/Keymenu`

## Disk 367

- window open: `Enigmas/Enigmas`, `GwPrint/gwPrint`, `SCM/SCM`, `Tricky/Editor`, `Tricky/Tricky`
- exit 0: `c/MuchMore`, `HyperDialer/HDial`, `HyperDialer/Req.Library`, `SCM/SCL`, `SuperView/SuperView3.0`

## Disk 370

- window open: `SKsh/view`
- exit 0: `c/MuchMore`, `SKsh/cat`, `SKsh/cp`, `SKsh/crc`, `SKsh/cut`, `SKsh/du`, `SKsh/fgrep`, `SKsh/grep`, `SKsh/head`, `SKsh/indent`, `SKsh/num`, `SKsh/strings`, `SKsh/tail`, `SKsh/tee`, `SKsh/wc`, `SKsh/xd`
- exit 1-20: `SKsh/cmp`, `SKsh/encr`, `SKsh/join`, `SKsh/srun`, `SKsh/window`
- other exit code: `SKsh/SKsh`, `SKsh/Tiny_SKsh`

## Disk 371

- window open: `c/ppmore`, `Fractals/frac`, `Fractals/NTSCfrac`, `Port2/Port2`, `PPMore/PPMore`, `PPShow/PPShow`, `PPType/PPType`
- exit 0: `c/MuchMore`, `c/Xicon`
- exit 1-20: `LockDevice/LockDevice`
- other exit code: `c/viewilbm`

## Disk 373

- window open: `Multiplot/MultiPlot`
- exit 0: `c/MuchMore`, `c/Xicon`, `Multiplot/plot2draw`, `Multiplot/plot2mcad`, `Multiplot/Plt/xicon`, `Multiplot/txt_2_icad`
- running without a window: `Multiplot/Plt/plt-handler`
- other exit code: `Multiplot/Plt/cf`

## Disk 374

- window open: `PopArt/PopArt`, `PopArt/PopArtLite`
- exit 0: `c/MuchMore`, `IPDevice/Install_IP_Device/IPCQuit`, `IPDevice/Install_IP_Device/local_C/mat`, `IPDevice/Install_IP_Device/local_C/Merge`, `IPDevice/Install_IP_Device/Xicon`, `Mat/ElideS`, `Mat/Mat`
- exit 1-20: `IPDevice/Install_IP_Device/local_C/jask`
- other exit code: `SoftSpan/SoftSpan`

## Disk 375

- window open: `BI/BI`, `CardMaker/CardMaker`, `ParM/ParM`, `TextPlus/TextPlus2.2/TextPlus2.2`, `TextPlus/TextPlus2.2E/TextPlus2.2E`
- exit 0: `c/MuchMore`
- other exit code: `c/viewilbm`

## Disk 376

- exit 0: `c/MuchMore`, `c/Xicon`, `Matrix/Matrix.Deutsch`, `Matrix/Matrix.English`, `Plotter/Plotter.Deutsch`, `Plotter/Plotter.English`

## Disk 378

- window open: `ANSIMaster/ANSIMaster`, `c/MuchMore`, `JoyLib/JoyDemo`, `MachIII/MachIII.Unreg`, `MachIII/SetMachIII`, `MuchMore/MuchMore`, `MuchMorePoPa/MuchMorePoPa`, `Observer/Observer`, `TheGuru/GuruEd`, `TheGuru/GuruSettings`
- exit 0: `Adapt/adapt`, `ANSIMaster/fonts/IBM/8`, `c/Xicon`, `MachIII/AllTitles`, `MachIII/WTFPatch3`
- running without a window: `TheGuru/TheGuru`, `TheGuru/TheGuru2.0`
- other exit code: `DevRen/DevRen`

## Disk 379

- window open: `c/MuchMore`, `FileEncrypt/FileEncrypt`, `TheA64Package/A64`, `TheA64Package/InstallA64Font`, `TheA64Package/PrintFile`, `Yawn!/Yawn!`
- exit 0: `Append/append.deutsch`, `Append/append.english`, `TheA64Package/A64Utilities/64Cmd`, `TheA64Package/A64Utilities/64Dir`, `TheA64Package/A64Utilities/64Print`, `TheA64Package/A64Utilities/64ToAmiga`, `TheA64Package/A64Utilities/AmigaTo64`, `TheA64Package/A64Utilities/Pet2ASCII`, `TheA64Package/A64Utilities/StripLoadAddr`, `Xnum/xnum`
- other exit code: `LLSort/LLSort`, `TheA64Package/Fonts/A64/6`, `TheA64Package/ROM`
- cpu exception: `TheA64Package/A64Utilities/64Status`

## Disk 382

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `Msh/c/Die`
- running without a window: `Msh/l/MessyFileSystem`
- exit 1-20: `Msh/c/Ignore`, `Msh/c/MessyFmt`, `Msh/devs/messydisk.device`

## Disk 383

- window open: `c/MuchMore`, `MandelMountains/MandelMountains`, `Pcopy/Pcopy`
- exit 0: `Lharc/Lharc`, `LibraryKiller/LibraryKiller`

## Disk 386

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/xicon`

## Disk 388

- window open: `c/MuchMore`, `DClock/DClock`, `DIEd/DIEdV2.4`, `DIEd/PER-Anim`, `KeyMapEd/KeyMapEd`, `SnoopDos/snoopdos`
- exit 0: `c/xicon`, `Free/Free`
- running without a window: `Calc/Calc`

## Disk 389

- window open: `c/MuchMore`, `Plot/Plot`, `PolySys/PolySys`, `ZPlot/ZPlot`
- exit 0: `Kick/kick`
- exit 1-20: `Retab/retab`

## Disk 390

- window open: `c/MuchMore`, `Flip/Flip`, `ReadmeMaster/ReadmeMaster`, `SM/SM`
- exit 0: `SetClock/SetClock`

## Disk 391

- window open: `c/MuchMore`, `Curses/examples/bio/bio`, `Curses/examples/tttt/tttt`, `FractalLab/Fractal Lab`
- exit 0: `c/Xicon`, `Curses/examples/colour/colour`, `Eco/eco`, `Eco/ecox`, `ListPlot/ListPlot`

## Disk 394

- window open: `'Liner/'Liner`, `AniPtrs3/pa`, `c/MuchMore`, `PrintImage/PrintImage`
- exit 0: `AniPtrs3/KillPointer`, `c/lharc`, `c/xicon`

## Disk 396

- window open: `c/MuchMore`, `ColorCatch/ColorCatch`, `PBar/PBar`, `PCalender/PCalender`, `PClock/PClock`, `PFiler/PFilerDemo`, `Resident/DamagedCube`, `TurboTopaz/TopazTest`
- exit 0: `ColorCatch/Default`, `ColorCatch/FunnyColors`, `ColorCatch/MyWBColors`, `PBar/AllMask`, `PBar/Clr1`, `PBar/Clr2`, `PBar/Default`, `PBar/Identical`, `PBar/Letter`, `PBar/NewColor`, `PBar/Strange`, `PBar/Stripes`, `PBar/Ugly`, `RoadRoute/RoadScan`, `RoadRoute/United States/RoadRoute`, `TurboTopaz/TempoTopaz`, `TurboTopaz/TurboTopaz`
- running without a window: `NewLook/NewLook`, `RoadRoute/Germany/RR.FRG`, `RoadRoute/United States/RoadScan`
- other exit code: `TurboTopaz/fonts/NicerTopaz/8`

## Disk 398

- window open: `c/MuchMore`, `DClock/DClock`, `Formatter/Formatter`, `KeyMacro/KeyMacro`
- exit 0: `c/Xicon`, `GMC/SetGMC`, `HunkFunk/HunkFunk`
- running without a window: `GMC/ExtFuncProc`

## Disk 399

- window open: `c/MuchMore`, `PrettyWindows/Demo`
- exit 0: `c/Xicon`, `CCLib/Test`, `CCLib/Utils/Bites`, `CCLib/Utils/Exec`, `CCLib/Utils/IFFCheck`, `CCLib/Utils/Loc`, `CCLib/Utils/NoIBM`, `CCLib/Utils/Now`, `CCLib/Utils/NukeLib`, `CCLib/Utils/SetPri`, `CCLib/Utils/XWait`
- running without a window: `AutoCLI/AutoCLI`
- load error: `TrackDisplay/TrackDisplay`

## Disk 401

- window open: `c/MuchMore`, `HappySong/MEDPlayer`
- exit 0: `CrcLists/GenScript`, `CrcLists/lharc`
- exit 1-20: `CrcLists/brik`, `CrcLists/find`

## Disk 402

- window open: `ADoc/ADoc`, `ADoc/ADocEnglish`, `APrf/APrf`, `APrf/APrfEnglish`, `c/MuchMore`, `Pcopy/Pcopy`, `PLW/PLW`, `PrintStudio/PrintStudio`, `StdFile/Test`
- exit 0: `c/xicon`

## Disk 405

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/xicon`
- exit 1-20: `GIFMachine/GIFMachine`

## Disk 406

- window open: `c/MuchMore`, `DirWork/DW`
- exit 0: `c/lharc`, `c/Xicon`, `DMS/dms101.exe`
- running without a window: `ATCopy/ATCopy`, `MadBlanker/MadBlanker`
- exit 1-20: `GnuAwk/gawk`, `GnuGrep/egrep`

## Disk 407

- window open: `c/MuchMore`, `WonderSound/WonderSound`
- exit 0: `c/lharc`, `c/Xicon`, `DMouse/c/dmouse`, `DMouse/l/dmouse-handler`
- running without a window: `DMouse/l/null-handler`
- exit 1-20: `Flex/flex`

## Disk 408

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`, `DCmd/l/dcmd-handler`, `KickDate/kickdate`
- running without a window: `MoniDie/MoniDie`
- exit 1-20: `DCmd/c/dcmd`

## Disk 409

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`

## Disk 410

- window open: `c/MuchMore`, `Vlt/VLT`, `Vlt/VLTjr`
- exit 0: `c/lharc`, `c/Xicon`, `Vlt/fonts/vltgraph/11`, `Vlt/fonts/vltgraph/8`, `Vlt/Ping`
- other exit code: `Vlt/fonts/vlt132/8`, `Vlt/fonts/vltgraph132/8`

## Disk 411

- window open: `BPDI/BPDI`, `c/MuchMore`, `DiskPrint/DEUTSCH/DiskPrint2.3d`, `DiskPrint/DEUTSCH/MuchMorePoPa`, `DiskPrint/ENGLISH/DiskPrint2.3e`, `DiskPrint/ENGLISH/MuchMorePoPa`, `PCStatus/PCStatus`, `Tron/Tron1.23`
- exit 0: `c/lharc`, `c/Xicon`, `DiskPrint/DEUTSCH/PPShow`, `DiskPrint/ENGLISH/PPShow`, `DiskPrint/prefs/useprefs`, `Tron/tron/8`

## Disk 412

- window open: `c/MuchMore`, `CopperBars/CopperBars`, `FAClock/FAClock`, `Image-Ed/Image-Ed`, `JPDirUtil/JPDirUtil`, `OSK/OSK`, `PopInfo/PopInfo`, `TicTacToe/TicTacToe`
- exit 0: `AutoAddRAM/AutoAddRAM`, `c/Xicon`, `Check4Mem/Check4Mem`, `CopperMaster/CopperMaster`, `CustReq/CustReq`, `DirectoryOpus/DirectoryOpus_DEMO`, `FullView/FullView`, `JoyMouse/JoyMouse`, `NoReq/NoReq`, `SuperPlay/SuperPlay`, `SwapName/SwapName`, `ZeroVirus/ZeroVirus`

## Disk 414

- window open: `c/MuchMore`, `Din/DinDemo`, `Lila/Lila`, `PPAnim/PPAnim`, `Wrap/Wrap_1.32`
- exit 0: `c/lharc`, `c/Xicon`
- other exit code: `c/viewilbm`

## Disk 417

- window open: `Alert/alert3.6`, `c/MuchMore`, `DataEasy/DataEasy`, `Quiz/QuizGame`
- exit 0: `c/lharc`, `c/Xicon`, `MostCurrent/ClearSpace`, `MostCurrent/MostCurrent`, `WhatIs/WhatIs`
- running without a window: `MemLook/memlook`, `MemLook/memlook_PAL`, `WBGauge/WBGauge`

## Disk 421

- window open: `c/MuchMore`, `EZAsm/window`, `NoVirus/novirus.brain`, `Zon/Zon-V1`, `Zon/zonfile.12`
- exit 0: `c/Xicon`, `DMouse/c/dmouse`, `DMouse/l/dmouse-handler`, `NoVirus/NoVirus_Demo`, `Zon/zonfile.05`
- running without a window: `DMouse/l/null-handler`, `EZAsm/colorchg`, `EZAsm/scroll`, `Zon/zonfile.00`
- cpu exception: `EZAsm/EZAsm`

## Disk 423

- window open: `c/MuchMore`, `Hollywood/HollywoodTrivia`, `LCDCalc/LCD Calculator`
- exit 0: `c/LHarc`, `c/Xicon`, `SetRamsey/SetRamsey`

## Disk 427

- window open: `c/MuchMore`, `Chemesthetics/English/Chemesthetics`, `Chemesthetics/German/Chemesthetics`
- exit 0: `c/lharc`, `c/Xicon`, `Cyrillic/12`, `STV/STV`
- other exit code: `c/ViewILBM`

## Disk 431

- window open: `A68Kex/Cell-Auto`, `A68Kex/cmp`, `A68Kex/dm`, `A68Kex/dump`, `A68Kex/evil`, `A68Kex/Lissajous`, `A68Kex/Lorenz`, `A68Kex/moire`, `A68Kex/plane`, `A68Kex/say`, `c/MuchMore`, `EZAsm/window`
- exit 0: `A68Kex/SlowMe`, `c/lharc`, `c/Xicon`
- running without a window: `A68Kex/boing`, `EZAsm/colorchg`, `EZAsm/scroll`
- cpu exception: `EZAsm/EZAsm`

## Disk 433

- window open: `c/MuchMore`, `DiskPrint/Deutsch/DiskPrint2.3.5d`, `DiskPrint/English/DiskPrint2.3.5e`, `Gwin/colormap2`, `Gwin/menu`, `Gwin/rubberbandbox`, `Gwin/rubberbandline`, `Gwin/speedy`
- exit 0: `c/lharc`, `c/PPShow`, `c/Xicon`
- running without a window: `SysInfo/SysInfo`
- exit 1-20: `Gwin/graph`, `Gwin/spiceplot`

## Disk 434

- window open: `c/MuchMore`, `TypingTutor/ttutor.run`
- exit 0: `Backup/backup`, `Backup/restore`, `c/lharc`, `c/Xicon`, `GMC/SetGMC`, `GMC/SetGMC_2.0`
- running without a window: `GMC/ExtFuncProc`
- other exit code: `GMC/GMC-Handler_2.0`

## Disk 435

- window open: `c/MuchMore`, `Labeler/Etiketti_V2.2`, `Labeler/Etiketti_V3.0`, `Labeler/Label`er_V3.0`
- exit 0: `c/lharc`, `c/Xicon`, `DeluxeBeep/DeluxeLaugh`, `DeluxeBeep/DeluxeLazer`, `DeluxeBeep/DeluxeWeeh`, `DeluxeBeep/DeluxeYeah`

## Disk 439

- window open: `AIBB/AIBB2`, `c/MuchMore`, `Curses/examples/battle/battle`, `Curses/examples/hanoi/hanoi`, `Curses/examples/odds/knight`, `Curses/examples/odds/rain`, `Curses/examples/odds/worms`, `DeluxeChanger/DeluxeChanger`, `HDClick/HDClick_NTSC`, `HDClick/HDClick_PAL`
- exit 0: `c/Xicon`

## Disk 440

- window open: `3DPlot/3DPlot2`, `c/MuchMore`, `MegaD/MegaD`
- exit 0: `c/lharc`, `c/Xicon`
- other exit code: `DMake/dmake`

## Disk 443

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`

## Disk 444

- window open: `c/MuchMore`, `ChinaChallenge/China.dat`, `MissileCmd/Missile_Command`, `UltraF-4/ReadMe`, `UltraF-4/UltraF-4`, `UltraF-4/UltraF-4_Doc`
- exit 0: `c/lharc`, `c/Xicon`
- other exit code: `ChinaChallenge/Display`

## Disk 445

- window open: `c/MuchMore`, `TurboText/TTX`, `TurboText/TTXCalc`, `TurboText/TurboText`, `UUCP/uucico`
- exit 0: `c/Xicon`, `OptMouse/OptMouse`
- running without a window: `MWTape/tape-handler`
- exit 1-20: `Tar/bin/tar`

## Disk 446

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`, `CanonBJ/Canon48`, `CanonBJ/Canon48.020`, `PointerLib/pointers/UsePointer`

## Disk 448

- window open: `AmigaPet/AmigaPet2.52b`, `c/MuchMore`, `SolitaireX/SolitaireX`, `Swish/Swish`
- exit 0: `c/Xicon`, `Mkid/src/test`, `NightMare/NightMare`, `OnTime/OnTime`, `PicToANSI/PicToANSI`, `ST2Amiga/ST2Amiga`
- running without a window: `FifoDev/l/fifo-handler`
- exit 1-20: `FifoDev/bin/remcli`, `FifoDev/bin/test`, `Mkid/bin/fid`, `Mkid/bin/idx`, `Mkid/bin/lid`, `Mkid/bin/mkid`, `Mkid/src/fid`, `Mkid/src/idx`, `Mkid/src/lid`, `Mkid/src/mkid`

## Disk 449

- window open: `c/MuchMore`, `HandShake/HandShake`, `Iff2Ansi/IFF2ANSI`, `WonderSound/wondersound1.7`
- exit 0: `c/Xicon`, `Globulus/SubBp`, `HandShake/CvtParms`, `Shazam/old/shazam`, `Shazam/shazam`
- running without a window: `Globulus/Globulus_Ntsc_Demo`

## Disk 450

- window open: `c/MuchMore`, `MinRexx/freedraw`, `MinRexx/origfreedraw`, `UUCP/getty`
- exit 0: `c/lharc`, `c/Xicon`, `Tabu/tabu`

## Disk 451

- window open: `'Liner/'Liner`, `c/MuchMore`, `SnoopDos/SnoopDos`
- exit 0: `c/lharc`, `c/Xicon`, `Convert/Convert`, `ProDrivers/ProPrinter`, `ProDrivers/ProPrinterXL`, `ProDrivers/USProPrinter`
- cpu exception: `RRamDisk/ramdisk.device`

## Disk 452

- window open: `Budget/Budget...LLSC`, `c/MuchMore`, `FLODemo/FLOorplan Constr Set`, `ImageLab/ImageLab`, `MandelPAUG/MandelPAUG`
- exit 0: `c/Xicon`
- other exit code: `ImageLab/9b`

## Disk 455

- window open: `AngusCopy/AngusCopy`, `C/MuchMore`, `MemMon/MemMonII`, `Vlt/VLT`, `Vlt/VLTjr`
- exit 0: `C/Xicon`, `Vlt/fonts/vltgraph/11`, `Vlt/fonts/vltgraph/8`, `Vlt/Ping`
- exit 1-20: `ConvMacF/convmacf`
- other exit code: `Vlt/fonts/vlt132/8`, `Vlt/fonts/vltgraph132/8`

## Disk 456

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`

## Disk 461

- window open: `c/MuchMore`, `c/PPShow`, `DiskPrint/DEUTSCH/DiskPrint2.7.2d`, `DiskPrint/ENGLISH/DiskPrint2.7.2e`, `MandAnim/MandAnim_v1.2`, `SBall/S-Ball`, `TDraw/TDraw`
- exit 0: `c/Xicon`, `DFrags/dfrags`, `MandAnim/ARPtoLIBS`, `NewList/NewList`, `TDraw/tbar`
- running without a window: `Tron/NTSC-RESET`, `Tron/Tron`
- exit 1-20: `TDraw/TRand`
- other exit code: `DiskPrint/DEUTSCH/ClickMe`, `DiskPrint/ENGLISH/ClickMe`
- cpu exception: `Logic/Logic_II`

## Disk 463

- window open: `c/MuchMore`, `FileIO/TestFileIO`
- exit 0: `c/lharc`, `ExecRexx/ExecRexx`, `LibTool/LibTool`

## Disk 464

- window open: `c/MuchMore`, `Cross/Cross`, `FileWindow/FileWindow2-Demo`, `PictureEditor/PED`, `PictureEditor/PED1.1`
- exit 0: `c/Xicon`, `Cross/PreProcessor`
- exit 1-20: `Scan/Scan`

## Disk 466

- window open: `c/MuchMore`, `HamLabDemo/HamLabDemo`, `Mosaic/mosaic`, `StopWatch/StopWatch`
- exit 0: `c/lharc`
- exit 1-20: `HamLabDemo/filters/gif2hl`, `HamLabDemo/filters/mtv2hl`, `HamLabDemo/filters/pnm2hl`, `HamLabDemo/filters/qrt2hl`, `HamLabDemo/filters/ras2hl`, `HamLabDemo/filters/spec2hl`, `HamLabDemo/filters/tiff2hl`

## Disk 467

- window open: `c/MuchMore`, `Multiplot/MultiPlot`
- exit 0: `c/Xicon`, `Multiplot/plot2draw`, `Multiplot/plot2mcad`, `Multiplot/txt_2_icad`, `PowerSnap/PowerSnap`
- running without a window: `Multiplot/Plt/plt-handler`
- exit 1-20: `Multiplot/hpgl2ps`
- other exit code: `Multiplot/Plt/cf`, `PowerSnap/powersnap-handler`

## Disk 468

- window open: `c/MuchMore`, `Post/post`
- exit 0: `c/lharc`, `Post/post.library.2620`, `Post/postband`, `Post/postlj`

## Disk 470

- window open: `c/MuchMore`, `TripleYachtZ/ty`
- exit 0: `BCF/bcf`, `BCF/bcl`, `c/Xicon`, `KeyMenu/KeyMenu`

## Disk 471

- window open: `c/MuchMore`, `MachIII/MachIII`, `MachIII/SetMachIII`, `MoleWt/MoleWt`, `Uedit/UES`
- exit 0: `MachIII/AllTitles`, `MachIII/WTFPatch3`
- running without a window: `BTNTape/tape-handler`
- other exit code: `BTNTape/tapemon/tapemon`

## Disk 472

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`, `ICalc/icalc`, `IFFBeep/beep`, `IFFBeep/iffbeep`
- load error: `IFFBeep/bcp`

## Disk 474

- window open: `AmiDock/amidock`, `c/MuchMore`, `Imperium/Deutsch/ImperiumRomanum`, `Imperium/English/ImperiumRomanum`
- exit 0: `c/Xicon`, `CrcLists/GenScript`, `CrcLists/lharc`, `Enforcer/enforcer`, `Enforcer/enforcer.par`, `Enforcer/lawbreaker`, `Enforcer/setpatch`
- exit 1-20: `Aequipot/AequipotN`, `Aequipot/AequipotP`, `CrcLists/brik`, `CrcLists/find`
- other exit code: `GreekFont/fonts/greek/12`

## Disk 477

- window open: `c/MuchMore`, `MegaBall/MEGABALL`
- exit 0: `c/IView`, `c/Xicon`, `NoDelete/nodelete`
- other exit code: `MegaBall/fonts/MegaBall/8`

## Disk 478

- window open: `c/MuchMore`, `LSlabel/LSlab`, `LSlabel/LSlab_NTSC`, `MED-Songs/MEDPlayer`
- exit 0: `c/Xicon`, `MP/MP`
- exit 1-20: `NewList/newlist`

## Disk 479

- window open: `c/MuchMore`, `TDP/TDP`
- exit 0: `c/lharc`, `c/Xicon`, `CheckPrt/CheckPrt`

## Disk 480

- window open: `c/MuchMore`, `Cryptor/cryptor.deutsch/cryptor1.0d`, `Cryptor/cryptor.english/cryptor1.0e`, `TplEdit/TPLEDIT`
- exit 0: `c/lharc`, `NoCare/NoCare`

## Disk 481

- window open: `c/MuchMore`, `K1/K1`, `TLPatch/SpeechToy`, `TurboMCP/turboMCP`, `WaveMaker/WaveMaker`
- exit 0: `c/Xicon`, `TLPatch/TLPatch`, `TLPatch/Translate`

## Disk 482

- window open: `c/MuchMore`, `Ephemer/Ephemer`, `Molec3D/FileConv/PcC720`, `Molec3D/FileConv/PCCopy`, `Molec3D/Molec3D`
- exit 0: `c/IView`
- other exit code: `Molec3D/FileConv/ConvAlchem`

## Disk 483

- window open: `c/MuchMore`, `MouseXY/Mouse-xy`, `PicSaver/PicSaver`, `PSX/psx`, `PWKeys/SetPWKeys`, `TD/TD`
- exit 0: `ButExchange/ButExchange`, `c/lharc`, `c/Xicon`, `ColorSamples/Colors_1.3`, `ColorSamples/Colors_2.0`, `ColorSamples/My_WB_Colors`, `InputLock/InputLock`, `PointerX/PointerX`, `PWKeys/PWKeys`

## Disk 484

- window open: `c/MuchMore`, `Spright/Spright`
- exit 0: `BootPic/BootPic`, `c/IView`, `c/lharc`, `c/Xicon`, `EZAsm/make1`, `MSClock/c/MSClock`, `Viewer/Viewer`
- running without a window: `EZAsm/scroll`
- exit 1-20: `EZAsm/A68k`
- other exit code: `EZAsm/Blink`
- cpu exception: `EZAsm/ezasm`

## Disk 485

- window open: `c/MuchMore`, `Drawmap/drawmap`, `Spades/Spades`
- exit 0: `c/Xicon`, `NiftyTerm/NiftyTerm`

## Disk 489

- window open: `Automata/Automata`, `c/MuchMore`
- exit 0: `Automata/fonts/led/21`, `Automata/fonts/micro/6`, `c/lharc`, `c/Xicon`, `MkBmap/mkbmap`

## Disk 490

- window open: `AmiCheck/AC2.0`, `c/MuchMore`, `Recolor/Recolor`
- exit 0: `AmiCheck/STV`, `c/lharc`
- other exit code: `AmiCheck/sol20/13`

## Disk 491

- window open: `bBaseII/bBaseII`, `c/MuchMore`, `fBlanker/fBlanker`, `Klondike/V1.1c`
- exit 0: `c/lharc`

## Disk 492

- window open: `c/MuchMore`, `LoanCalc/LC`
- exit 0: `c/lharc`, `c/Xicon`

## Disk 495

- window open: `AnalytiCalc/Analy`, `AnalytiCalc/AnalyBig`, `c/MuchMore`
- exit 0: `c/IconJ`, `c/lharc`

## Disk 497

- window open: `c/MuchMore`, `ChangeColors/ChangeColors`, `ChangeColors/Farben`
- exit 0: `AutoActivate/AutoActivate`, `AutoActivate/AutoActivate_D`, `Back&Front/toBack&Front`, `Back&Front/toBack&Front_D`, `c/Xicon`, `CenterScreen/CenterScreen`, `CenterScreen/ZentriereSchirm`, `LeftyMouse/LeftyMouse`, `LeftyMouse/LeftyMouse_D`, `MouseAccel/Mausbeschleuniger`, `MouseAccel/MouseAccelerator`, `MouseBlanker/Mausweg`, `MouseBlanker/MouseBlanker`, `NLCalc/Calc`, `NLDaemon/NL-Daemon`, `WindowShuffle/Fensterln`, `WindowShuffle/WindowShuffle`
- running without a window: `NewShellCX/NewShellCX`, `NewShellCX/NewShellCX_D`
- exit 1-20: `Reboot/Reboot`
- other exit code: `Request/Request`

## Disk 498

- window open: `c/MuchMore`, `CPalette/CPalette`, `FreeCopy/FreeCopy`, `Pauky/PaukyPD`, `TapeCover/TapeCover`, `WordSearch/src/wordsearch`, `WordSearch/WordSearch`, `YatZ/YatZ`
- exit 0: `c/Xicon`, `WordSearch/src/wsearch1`, `WordSearch/wsearch1`, `ZoomDaemon/Zoom-Daemon`
- other exit code: `FreeCopy/Compare`

## Disk 499

- window open: `c/MuchMore`
- exit 0: `c/lharc`

## Disk 502

- window open: `c/MuchMore`, `CELLS/Cells`, `EternalRome/EternalRome`, `SysInfo/SysInfo`, `TrackDOS/TrackDOS`
- exit 0: `c/Xicon`, `ReturnCode/LogRC`, `ReturnCode/SetRC`
- exit 1-20: `AutoRev/AutoRev`
- other exit code: `CELLS/Fonts/Moonstone/8`

## Disk 503

- window open: `c/MuchMore`
- exit 0: `c/Lharc`, `c/Xicon`

## Disk 505

- window open: `c/MuchMore`
- exit 0: `c/Lharc`, `c/Xicon`

## Disk 508

- window open: `c/MuchMore`, `DirWork/dw`
- exit 0: `c/lharc`, `c/Xicon`

## Disk 512

- window open: `c/MuchMore`, `FlipIt/flip18`, `Solitaire/Solitaire`
- exit 0: `c/lharc`, `M2Pascal/m2pascal`

## Disk 513

- window open: `c/MuchMore`
- exit 0: `c/lharc`
- exit 1-20: `NewList/NewList`

## Disk 514

- window open: `c/MuchMore`, `GearCalc/GearCalc`, `S220to8SVX/S220to8SVX1.4`, `TLog/TLog`
- exit 0: `c/lharc`

## Disk 515

- window open: `c/MuchMore`, `D110EdDemo/D110EditorDEMO`, `PP/PP`, `SetCCOPTS/SetCCOPTS_NTSC`, `SetCCOPTS/SetCCOPTS_PAL`
- exit 0: `c/iview`, `c/lharc`, `c/Xicon`

## Disk 516

- window open: `c/MuchMore`, `Enigma/enigma`, `Loom/LOOM`, `PhoneGram/PhoneGram`, `Xl/xl`
- exit 0: `c/Xicon`, `RexxView/RexxView`
- running without a window: `Quotes/Quotes`

## Disk 517

- window open: `AmiBack/Ami-Back20`, `c/MuchMore`, `CWToy/CWToy`, `Hex/Hex`, `Spliner/Spliner`
- exit 0: `c/Xicon`
- exit 1-20: `Aequipot/AequipotN`, `Aequipot/AequipotP`
- other exit code: `RussianFonts/Fonts/Dzhugashvili/31`, `RussianFonts/Fonts/Russia/28`, `RussianFonts/Fonts/Uljanov/13`, `RussianFonts/Fonts/Uljanov/14`, `RussianFonts/Fonts/Uljanov/18`, `RussianFonts/Fonts/Uljanov/20`, `RussianFonts/Fonts/Uljanov/21`

## Disk 518

- window open: `AmiDock/amidock`, `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`, `Lister/lister`

## Disk 519

- window open: `c/MuchMore`, `Optimizer/Opt`
- exit 0: `AVLSort/AvlSort`, `c/lharc`, `ChkFrag/ChkFrag`
- exit 1-20: `FifoLib/bin/remcli`, `FifoLib/bin/test`, `FifoLib/l/fifo-handler`

## Disk 520

- window open: `c/MuchMore`

## Disk 521

- window open: `BatchMaster/BatchMaster`, `c/MuchMore`, `CheckPrt/Analyse`, `CheckPrt/PDP`, `LandScape/LandScape`, `SynthSong/MEDPlayer`
- exit 0: `c/lharc`, `c/Xicon`, `T3E/t3e`
- exit 1-20: `CheckPrt/CheckPrt`

## Disk 522

- window open: `c/MuchMore`, `MAK/M_A_K`
- exit 0: `c/iview`, `c/lharc`

## Disk 527

- window open: `c/MuchMore`, `MightyMouse/MightyConfig`, `MightyMouse/MightyMouse`, `PicBase/PicBase`
- exit 0: `Lister/lister`
- running without a window: `Arq/Arq`, `Arq/Upd`, `ToolManager/ToolManager`
- exit 1-20: `Zoo/zoo`

## Disk 528

- window open: `c/MuchMore`, `FontConv/fc`, `FontConv/fixfont`
- exit 0: `c/lharc`, `c/Xicon`, `CpuBlit/CpuBlit`, `FontConv/makemac`, `KeyMenu/KeyMenu`, `SimSmart/c/SimSmart`

## Disk 531

- window open: `c/MuchMore`, `FileSearch/FileSearch`, `GraffitiE/GRAFFITIdemoE`
- exit 0: `c/lharc`, `c/Xicon`, `DisDF/DisDF`

## Disk 533

- window open: `BootGen/BootGen`, `c/MuchMore`, `Conquest/Conquest`, `Conquest/LOC-Simulator`, `DosManager/Dos-Manager.prg`, `OctaMEDDemo/OctaMEDPlayer`
- exit 0: `c/lharc`, `c/Xicon`, `Convert/Convert`, `VTest/Example`

## Disk 534

- window open: `c/MuchMore`, `Term/term`
- exit 0: `c/lharc`, `c/Xicon`

## Disk 535

- window open: `Accent/Accent`, `BizCalc/BizCalc`, `c/MuchMore`, `Format/Format`, `KeyMacro/KeyMacro`, `termLite/termLite`
- exit 0: `Format/Find`, `Icon/Icon`
- running without a window: `FracBlank/FracBlank_881`, `FracBlank/FracBlank_FFP`
- exit 1-20: `Accent/ITex`, `BizCalc/ITex`, `SetBatt/SetBatt`
- other exit code: `ArcL/ArcL`, `ArcL/ArcLg/ArcL`

## Disk 536

- window open: `c/MuchMore`, `Chemesthetics/English/Chemesthetics`, `Chemesthetics/German/Chemesthetics`, `PBlanker/PBlanker`
- exit 0: `c/iview`, `c/lharc`, `c/Xicon`, `Chemesthetics/OS2.0_Colors`
- exit 1-20: `IncRev/IncRev`, `WFile/WFile`

## Disk 537

- window open: `BootGames/InstallBootout`, `BootGames/InstallSquash`, `c/MuchMore`, `CHIP8/chip8`, `Cross/Cross`, `PaulCopy/paulcopy`
- exit 0: `Cross/PreProcessor`, `FO/FO`, `PBlanker/pbl`
- running without a window: `ZShell/ZShell`
- exit 1-20: `AntiBorder/antiborder`, `SMUSMIDI/SMUSMIDI`

## Disk 538

- window open: `BCBMusic/StillWaiting`, `BCBMusic/Transpose`, `BCBMusic/Trilogy`, `c/MuchMore`
- exit 0: `c/lharc`

## Disk 539

- window open: `c/MuchMore`, `RPN/RPN`, `UEdit/UES`
- exit 0: `DT/DT`, `PF/max`, `PF/pf1`, `PF/pf2`, `VLTimer/vltimer`
- running without a window: `SimpleRexx/SimpleRexxExample`

## Disk 540

- window open: `c/MuchMore`, `ParM/ParM`, `SetColors/SetColors`
- exit 0: `Browser/BrowserII`, `c/CLIExe`, `c/Display`, `c/LHArc`, `c/Xicon`, `CLIExe/CLIExe`, `ParM/parm.library.debug`, `ParM/ParMCmds/End`, `ParM/ParMCmds/ParMCD`, `ParM/ParMCmds/WaitReturn`, `PatchReq/PatchReq`, `WBRun/WBRun`
- exit 1-20: `Browser/RunBack/RunBack`
- other exit code: `PatchReq/PatchReq-Seg`

## Disk 541

- window open: `4D/4D Navigator`, `4D/Tesseract`, `c/MuchMore`, `MineClearer/MineClearer`, `Steal/bin/Gadget`, `Steal/bin/Steal`, `Thinkamania/Thinkamania.DEMO`
- exit 0: `Steal/bin/Icon2Gadget`
- running without a window: `Llamatron/LLAMA`
- exit 1-20: `GIFMachine/GIFMachine`
- other exit code: `Steal/fonts/Condensed/8`

## Disk 542

- window open: `c/MuchMore`, `PPAnim/PPAnim`, `PPMore/PPMore`, `PPShow/PPShow`, `PPType/PPType`, `RemapInfo/RemapInfo`, `TheGuru/GuruEd`, `TheGuru/GuruSettings`, `VCLI/VCLI`
- exit 0: `BootX/BootX3.80d`, `c/iview`, `c/xicon`, `ChemniMaTe/CMT`, `PowerSnap/PowerSnap`, `PP/PP`, `PPLoadSeg/ModifySSequence`, `PPLoadSeg/PPLoadSeg`, `Selector/Selector`, `TheGuru/Convert`, `TheGuru/TheGuru`
- cpu exception: `BootX/BootX.BBLib`

## Disk 543

- window open: `AudioScope/AudioScope`, `Badger/BADGER`, `c/MuchMore`, `ColorCatch/ColorCatch`, `Day2Day/Day2Day`, `MouseXY/Mouse-xy`, `PictSaver/PictSaver`, `Spectrogram/Spectrogram`, `TD/TD`
- exit 0: `c/xicon`, `WBplane/AddWBplane`, `WBplane/SubWBplane`
- exit 1-20: `Badger/convert`
- other exit code: `PReader/P-Reader`

## Disk 545

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `c/Xicon`

## Disk 547

- window open: `c/MuchMore`, `EasyExpress/EasyExpress`, `PowerSource/PowerSource`, `VideoMaxe/VideoMaxe`, `View/View`
- exit 0: `c/lharc`, `c/Xicon`, `MMBShift/MMBShift`, `RMBShift/RMBShift`
- exit 1-20: `FindName/FindName`

## Disk 548

- window open: `c/MuchMore`, `c/MultiInstall`, `FreePaint/FPaint`, `LabelMaker/LabelMakerV1.5`, `MambaMove/MambaMove`, `MultiInstall/MultiInstall`, `SandGlass/SandGlass`, `TG/TG Eyes`
- exit 0: `c/lharc`

## Disk 549

- window open: `c/MuchMore`, `FFEX/ffex`, `MouseMagic/MouseMagic`, `Reversi/Reversi`, `VerseWise/VerseWise`
- exit 0: `Bugs/Bugs`, `FontList/FontList`

## Disk 552

- window open: `c/MuchMore`
- exit 0: `c/lharc`, `TaskPri/TaskPri`, `TSFSuite/bin/TSFADC_v53`, `TSFSuite/bin/tsff1`, `TSFSuite/bin/tsff2`, `TSFSuite/bin/tsff4`, `TSFSuite/bin/tsfm1`, `TSFSuite/bin/tsfm2`, `TSFSuite/bin/tsfm4`, `TSFSuite/bin/tsx_v64`

## Disk 555

- window open: `c/MuchMore`, `EasyColor/EasyColor_Demo`, `FED/FED`, `FlashCopy/Flash-Copy`
- exit 0: `c/lharc`, `c/Xicon`, `RMBShift/RMBShift`

## Disk 556

- window open: `c/MuchMore`, `VirusChecker/Virus_Checker`
- exit 0: `c/lharc`, `c/Xicon`
- exit 1-20: `VirusChecker/FixSaddam`

## Disk 558

- window open: `c/MuchMore`
- exit 0: `c/lharc`
- running without a window: `BTNtape/btn-handler`
- exit 1-20: `DisDF/DisDF`
- other exit code: `BTNtape/tapemon`

## Disk 563

- window open: `bBaseII/bBaseII`, `bBaseII/bBaseII50K`, `c/MuchMore`, `Kpri/Kpri`, `MidiKeyboard/MidiKeyboard`, `ReqLibrary/ReqDemoModula`
- exit 0: `c/Xicon`
- running without a window: `M2Midi/rsx`

## Disk 565

- window open: `c/MuchMore`, `PCompress/P-Compress`, `SysInfo/SysInfo`
- exit 0: `c/lharc`, `c/XIcon`, `PCompress/P-Reader`
- running without a window: `AddMenu/AddMenu`, `PCompress/P-Unpack`

## Disk 566

- window open: `Bomber/Bomber`, `c/MuchMore`
- exit 0: `AM/am`, `Apfelkiste/Apfelkiste1.3/Executables/Apfelkiste000`, `Apfelkiste/Apfelkiste1.3/Executables/Apfelkiste030`, `Apfelkiste/Apfelkiste2.0/Executables/Apfelkiste000`, `Apfelkiste/Apfelkiste2.0/Executables/Apfelkiste030`, `c/Xicon`
- running without a window: `FoCo/FoCo`
- exit 1-20: `AM/takt`

## Disk 567

- window open: `c/MuchMore`, `DiskPrint/Deutsch/DiskPrintDemo`, `DiskPrint/English/DiskPrintDemo`
- exit 0: `c/lharc`, `c/PPShow`, `c/XIcon`, `MouseAideDEMO/MouseAideDEMO`, `SetRamsey/SetRamsey`
- running without a window: `AutoCLI/AutoCLI`

## Disk 571

- window open: `c/MuchMore`, `CPUSet/CPUSet`, `Gwin/Examples/bug-e`, `SysInfo/SysInfo`
- exit 0: `c/XIcon`
- running without a window: `AutoCLI/AutoCLI`, `MemClear/memclear`
- exit 1-20: `Gwin/Examples/changecolor`, `Gwin/Examples/clipdemo`, `Gwin/Examples/colormap2`, `Gwin/Examples/graph`, `Gwin/Examples/graph2`, `Gwin/Examples/graph3`, `Gwin/Examples/menu`, `Gwin/Examples/placeobject`, `Gwin/Examples/request`, `Gwin/Examples/rubberbandbox`, `Gwin/Examples/rubberbandline`, `Gwin/Examples/screentypes`, `Gwin/Examples/speedy`, `Gwin/Examples/spiceplot`, `Gwin/Examples/text`, `Gwin/Examples/three-d`
- other exit code: `Gwin/Examples/recovermem`

## Disk 572

- window open: `c/MuchMore`, `Multiplot/MultiPlot`
- exit 0: `c/XIcon`, `CrossFade/CrossFade`, `Multiplot/MPlot_support/plot2draw`, `Multiplot/MPlot_support/plot2mcad`, `Multiplot/MPlot_support/txt_2_icad`
- running without a window: `Multiplot/Plt/plt-handler`, `ResetHandler/ResetHandler`
- exit 1-20: `Multiplot/MPlot_support/hpgl2ps`
- other exit code: `Multiplot/Plt/cf`, `WBStart/WBStarter`

## Disk 573

- window open: `c/MuchMore`, `MathPlot/MathPlot`, `MultiPlayer/Player`, `Plasma/Plasma_32`, `Plasma/Plasma_32_020`
- exit 0: `c/XIcon`, `MultiPlayer/ChipMunch/ChipMunch`, `Plotter/Plotter_D`, `Plotter/Plotter_E`
- exit 1-20: `MToolLibrary/mtool.library_fpu`, `MultiPlayer/Programmers/DW_Convert`

## Disk 574

- window open: `c/MuchMore`, `MKSLens/MKS_Lens`, `NewZAP/NewZAP`
- exit 0: `c/lharc`, `c/XIcon`, `DiskSpeed/DiskSpeed`

## Disk 577

- window open: `c/MuchMore`, `TurboQuantum/TurboQuantum`
- exit 0: `c/lharc`, `c/XIcon`
- exit 1-20: `LhA/LhA`, `LhA/LhASFX`, `OwnDevUnit/c/lockserial`

## Disk 581

- window open: `c/MuchMore`, `FileLocator/FileLocator`, `Neuro/Neuro`, `Prism/Prism`, `StopWatch/StopWatch`, `StripANSI/StripANSI_WB`
- exit 0: `c/IView`, `c/XIcon`
- exit 1-20: `StripANSI/StripANSI`

## Disk 583

- window open: `c/MuchMore`, `CPUSet/CPUSet`, `FullView/FullView`, `StopWatch/StopWatch`, `SuperLock/SuperLock`, `SysInfo/SysInfo`, `TplEdit/test`, `TplEdit/TplEdit`, `WorldTime/WorldTime`
- exit 0: `ARoff/aroff`, `c/lharc`, `c/XIcon`, `SuperSpell/SuperSpell`
- exit 1-20: `ATbl/ATbl`
- other exit code: `ATbl/Fonts/atbl/3`

## Disk 586

- window open: `AzMake/AzMake`, `c/MuchMore`, `Contour4D/contour_4d`, `LSlabel/LSlab`, `TheGallows/TheGallows`, `Tree4D/tree_4d`
- exit 0: `c/IView`, `c/lharc`, `c/XIcon`
- running without a window: `BlackHole/BlackHole`
- exit 1-20: `Opus8/Opus8`

## Disk 587

- window open: `c/MuchMore`
- exit 0: `GMC/SetGMC`
- running without a window: `c/LoadImage`

## Disk 588

- window open: `c/MuchMore`
- exit 0: `c/XIcon`
- running without a window: `FracBlank/FracBlank_881`, `FracBlank/FracBlank_FFP`
- exit 1-20: `FifoLib/bin/remcli`, `FifoLib/bin/test`, `FifoLib/l/fifo-handler`
- other exit code: `MandelSquare/MandelSquare`

## Disk 589

- window open: `c/MuchMore`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 590

- window open: `c/MuchMore`, `Crystals/Crystal_Lattices`, `EquiLog/EquiLog`, `MICE/Mice`, `Seeker/Seeker`, `Seeker/Seeker.cd`, `SuperDuper/SD`, `SuperDuper/SD3`
- exit 0: `SuperDuper/SDBootInstall`, `SuperDuper/SetTDDelay`, `SuperDuper/ToggleClick`
- exit 1-20: `EquiLog/c/HeliosMouse`

## Disk 592

- window open: `c/MuchMore`, `CirclesUp/CirclesUp`, `EZAsm/scrwin`, `LAZi/LAZi`, `LAZi/LAZir`, `NumbersUp/NumbersUp`, `Star/star`
- exit 0: `EZAsm/EZAsm`, `EZAsm/Mk`, `PublicService/PublicService`
- exit 1-20: `EZAsm/A68k`
- other exit code: `EZAsm/Blink`

## Disk 593

- window open: `c/MuchMore`, `PictSaver/PictSaver`
- exit 0: `c/XIcon`, `Elements/Convert`, `Elements/Elements`, `Elements/Fonts/CAMM/5`, `Elements/Fonts/CAMMTopaz/8`, `Elements/Fonts/element/12`
- running without a window: `WindowTiler/WindowTiler`
- exit 1-20: `c/zoo`, `LhA/LhA`

## Disk 594

- window open: `c/MuchMore`
- running without a window: `Cube4/Cube_4`
- exit 1-20: `c/zoo`

## Disk 595

- window open: `c/MuchMore`, `P-Compress/P-Compress`, `P-Writer/P-Writer`
- exit 0: `c/XIcon`, `ClibSave/ClipSave`, `HOW/HOW`, `HOW/HOWedi`, `IconSwap/IconSwap`, `P-Compress/P-Reader`, `P-Reader/P-Reader`, `P-Writer/P-Check`, `P-Writer/P-Reader`
- running without a window: `P-Compress/P-Unpack`
- other exit code: `HOW/HOW-FONTS/CF/9`, `HOW/HOW-FONTS/H/6e`

## Disk 596

- window open: `c/MuchMore`, `ToolTypeWatch/ToolTypeWatch`
- exit 0: `c/IView`
- exit 1-20: `c/zoo`

## Disk 597

- window open: `c/MuchMore`, `GoLD/GoLD`, `IconTools/FloatIcon`, `IconTools/ReplaceImage`, `IconTools/ReplaceTool`, `IconTools/SwapColors`, `ScudBuster/SCUD_BUSTER`, `ShadowMaster/config/guard`, `ShadowMaster/savers/black`, `ShadowMaster/savers/clock`, `ShadowMaster/savers/stars`, `ShadowMaster/savers/weaver`, `ShadowMaster/screensaver`, `ShadowMaster/ShadowMaster`
- exit 0: `c/XIcon`
- exit 1-20: `NewList/LinkStuff/DeleteLink`, `NewList/LinkStuff/MakeLink`, `NewList/NewList6-13`, `NewList/NewList6-20`, `NewList/NewList6-20.020`, `ShadowMaster/config/font-config`, `ShadowMaster/config/no-config`, `ShadowMaster/savers/guard`
- other exit code: `ThinFonts/fonts/Thin609/10`, `ThinFonts/fonts/Thin609/8`, `ThinFonts/fonts/Thin609/9`, `ThinFonts/fonts/Thin611/11`, `ThinFonts/fonts/Thin611/12`, `ThinFonts/fonts/Thin711/11`, `ThinFonts/fonts/Thin711/12`

## Disk 598

- window open: `c/MuchMore`, `DX100/DX100`, `FB-01/FB-01`, `TX81z/TX81Z`
- exit 0: `ANSI/ansi`

## Disk 599

- window open: `c/MuchMore`, `DBuff/DBuff`, `MoG/MoG`, `PrLabel/PrLabel`
- exit 0: `c/IView`, `c/lharc`, `InputView/IHTest`, `InputView/InputView.eng`, `InputView/InputView.ger`, `MailMerge/MailMerge`, `MailMerge/PrAddr`
- other exit code: `MoG/display`

## Disk 600

- window open: `c/MuchMore`, `Env/Env`, `MemCheck/MemCheckInstaller`, `Multi_Player/multi_player`, `Paragon/Paragon`, `Rothello/Rothello`
- exit 0: `c/XIcon`, `MemCheck/MemCheckVectors`, `Multi_Player/cmd_player`
- running without a window: `MemCheck/MemCheckCLI`
- exit 1-20: `NCode/NCode`
- other exit code: `Paragon/fonts/spherix/8`

## Disk 601

- window open: `c/MuchMore`, `Intuisup/Borders/borders_test`, `Intuisup/Editor/editor`, `Intuisup/Gadgets/gadgets_test`, `Intuisup/Language/language_test`, `Intuisup/Library/library_test`, `Intuisup/Menus/menus_test`, `Intuisup/Pointer/pointer_test`, `Intuisup/Render/render_test`, `Intuisup/Requester/requester_test`, `Intuisup/Texts/texts_test`
- exit 0: `c/XIcon`, `Intuisup/Editor/unnamed`, `Intuisup/Files/files_test`
- other exit code: `PP/PP`

## Disk 602

- window open: `c/MuchMore`, `MathsAdv/TheMathsAventure`
- exit 0: `c/lharc`, `c/XIcon`, `JM/JM-Handler.68000`, `MBPress/MBPress`
- exit 1-20: `JM/JM`, `JM/JM.68000`, `JM/pri`, `JM/pri.68000`, `JM/ps`, `JM/ps.68000`, `JM/stat`, `JM/stat.68000`, `JM/taskinfo`, `JM/taskinfo.68000`, `JM/uptime`, `JM/uptime.68000`

## Disk 603

- window open: `c/MuchMore`, `DungeonMap/DungeonMap`
- exit 0: `c/XIcon`, `ICONtrol/ICONtrol`
- exit 1-20: `c/lha`

## Disk 604

- window open: `ArpRequest/ARPtoDF0`, `c/MuchMore`
- exit 0: `c/XIcon`
- running without a window: `RingWar/RingWar`
- exit 1-20: `c/lha`
- other exit code: `MIDIstuff/Algo`, `MIDIstuff/ClockD`, `MIDIstuff/Control`, `MIDIstuff/Dump`, `MIDIstuff/Echo`, `MIDIstuff/Holder`, `MIDIstuff/Keys`, `MIDIstuff/Ports`, `MIDIstuff/Recorder`

## Disk 605

- window open: `c/MuchMore`, `HDClick/ConfigTool`, `HDClick/HDClick2.0_NTSC`, `HDClick/HDClick2.0_PAL`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 606

- window open: `AlgoRhythms/AlgoRhythms`, `AutoGraf/AutoGraf`, `c/MuchMore`, `FileMinder/FileMinder`, `FileMinder/prspool`, `SpellCheck/SpellCheck`
- exit 0: `AlgoRhythms/AlgoRhythmsCLI`, `PrFont/PrFont`, `SpellCheck/font/SpellCheck/8e`

## Disk 607

- window open: `AnimFader/AnimFader`, `c/MuchMore`, `DosControl/DosControl`
- exit 0: `c/lharc`

## Disk 608

- window open: `c/MuchMore`, `FastLife/FastLife`, `Vertex/Vertex`
- running without a window: `CloneCmdKeys/CloneCommandKeys`

## Disk 609

- window open: `AutoPort/AutoPort`, `bBaseII/bBaseII`, `bBaseII/bBaseII50K`, `BootPic/BootPic`, `c/MuchMore`, `CryptoKing/CK`
- exit 0: `c/IView`, `c/XIcon`, `STScan/stscan_ntsc`, `STScan/stscan_pal`

## Disk 610

- window open: `ATCopy/ATCopyPD`, `c/MuchMore`, `Graffiti/GraffitiEdemo`
- exit 1-20: `ATCopy/Install`, `PCExecute/PCExecute`

## Disk 612

- window open: `c/MuchMore`

## Disk 616

- window open: `c/MuchMore`

## Disk 617

- window open: `c/MuchMore`
- exit 0: `c/XIcon`
- running without a window: `AutoCLI/AutoCLI`
- exit 1-20: `c/lha`
- cpu exception: `Revenge/Revenge`

## Disk 618

- window open: `c/MuchMore`, `Contact/Contact_DEMO`, `VCLI/VCLI4`, `VoiceDemo/VoiceDemo`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 619

- window open: `AmiGazer/AmiGazer`, `c/MuchMore`, `SysInfo/SysInfo`
- exit 0: `c/XIcon`, `IFF/IFF`, `Set040/Set040`, `Set040/Utilities/kickspeed`, `Set040/Utilities/mmusr`
- exit 1-20: `c/lha`

## Disk 623

- window open: `AIB/AIB`, `c/MuchMore`, `RemapInfo/RemapInfo`, `ReqTools/demo/demo`
- exit 0: `MakeIcon/MakeIcon`, `PPLib/LoadPPLib`, `ReqTools/RTPatch/RTPatch`
- running without a window: `WindowTiler/WindowTiler`

## Disk 624

- window open: `c/MuchMore`, `MachIV/MachIV`, `MachIV/SetMachIV`, `PCMenu/PCMenu`
- exit 0: `MachIV/Beep`
- running without a window: `MachIV/SimpleBlanker`
- exit 1-20: `c/lha`

## Disk 626

- window open: `c/MuchMore`, `Stuffer/Stuffer`, `WaveMaker/WaveMaker`
- exit 0: `c/XIcon`, `IInfo/IInfo`, `QCD/QCD`
- exit 1-20: `c/lha`

## Disk 628

- window open: `APrf/APrf`, `APrf/APrfEnglish`, `c/MuchMore`
- exit 0: `c/XIcon`, `Set040/Set040`, `Set040/Utilities/kickspeed`, `Set040/Utilities/mmusr`
- exit 1-20: `Lothian/Game`
- other exit code: `Lothian/fonts/game/6`

## Disk 629

- window open: `c/MuchMore`, `Rocky/Rocky`
- exit 0: `c/lharc`, `c/XIcon`, `SrcAnalyzer/SrcAnalyzer`
- other exit code: `SrcAnalyzer/Chart`

## Disk 632

- window open: `Attacks/Attacks`, `c/MuchMore`, `Copper/Copper`
- exit 0: `c/XIcon`, `MrED/fonts/ansi/8`, `MrED/MrED1.20`, `PrintFiles/Deutsch/PrintFiles_D`, `PrintFiles/English/PrintFiles_E`

## Disk 633

- window open: `c/MuchMore`, `GALer/GALer`, `PlansDemo/PlansDemo`, `PlansDemo/VED`, `SoftLock/SoftLock`
- running without a window: `GALer/GALerTest`

## Disk 634

- window open: `c/MuchMore`, `NewDefTool/NewDefTool`, `Slicer/Slicer`
- exit 0: `c/lharc`, `c/XIcon`, `NewPrint/NewPrint`, `NonClick/NonClick`, `Slicer/ILBM.Library`

## Disk 636

- window open: `c/MuchMore`, `Electron/Electron`, `EnvPrint/EnvPrint`, `LISA/Kickstart 1.3`, `LISA/OS 2.0`, `MemMan/MemMan`, `SmallPalette/SmallPalette`, `TurboLife/TurboLife`, `WizardClock/WizardClock`
- exit 0: `c/IView`, `Henon/Henon`
- exit 1-20: `Alert/Alert`

## Disk 638

- window open: `c/MuchMore`, `Run68010/Run68010`
- exit 0: `c/lharc`, `ShellTimer/ShellTimer`
- running without a window: `ShellTimer/ShellTimerDaemon`

## Disk 639

- window open: `c/MuchMore`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 640

- window open: `c/MuchMore`
- exit 1-20: `c/lha`

## Disk 641

- window open: `Annotate/Ann`, `BootX/BootX`, `c/MuchMore`, `GearCalc/GearCalc`, `TLog/TLog`
- exit 0: `BootX/Play8SVX`, `EVW/EVW`, `LVD/LVD`
- other exit code: `BootX/LIBS/reqtools.library.13`, `BootX/LIBS/reqtools.library.20`
- cpu exception: `BootX/BootX.BBLib`

## Disk 642

- window open: `c/MuchMore`, `EditKeys/EditKeys`, `SysInfo/SysInfo`, `VS2PR/VS-PR`
- exit 0: `IFF/IFF`, `Set040/Set040`, `Set040/Utilities/kickspeed`, `Set040/Utilities/mmusr`, `Set040/Utilities/reboot040`
- running without a window: `AutoCLI/AutoCLI`
- exit 1-20: `Set040/addmem`

## Disk 645

- window open: `c/MuchMore`, `HDFixer/HDFixer`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`, `DMD/C/SpellCheck`

## Disk 646

- window open: `c/MuchMore`, `KCommodity/KCommodity`
- exit 0: `MouseAideDEMO/MouseAideDEMO`, `SoundZAP/SoundZAP`

## Disk 647

- window open: `c/MuchMore`, `Dog/dog`, `Nova/nova`, `VcEd/VcEd2.0`
- exit 0: `c/XIcon`, `JM/JM-Handler.68000`, `PowerPlayer/PMC`, `PowerPlayer/PowerPlayer`
- exit 1-20: `JM/JM`, `JM/JM.68000`, `JM/pri`, `JM/pri.68000`, `JM/ps`, `JM/ps.68000`, `JM/stat`, `JM/stat.68000`, `JM/taskinfo`, `JM/taskinfo.68000`, `JM/uptime`, `JM/uptime.68000`
- other exit code: `PrintDump/PrintDump`, `YamEx/YamEx`

## Disk 649

- window open: `c/MuchMore`, `ParM/ParM`, `ParM/SetMouse`
- exit 0: `BrowserII/BD`, `c/Lirepic`, `c/XIcon`, `CLIExe/CLIExe`
- exit 1-20: `c/lha`, `c/LoadLib`, `LoadLib/LoadLib`, `Support/RunBack/RunBack`
- other exit code: `BrowserII/BrowserII_Demo`

## Disk 650

- window open: `c/MuchMore`, `EraseDisk/EraseDisk`, `P-Animate/Animate`, `P-Animate/Editor`, `P-Animate/Image`, `P-Compress/P-Compress`, `P-FixLib/P-FixLib`
- exit 0: `P-Animate/c/P-Reader`, `P-Compress/Object/crunch`, `P-Compress/Object/decrunch`, `P-Compress/P-Reader`
- running without a window: `P-Compress/P-Unpack`
- exit 1-20: `MountShare/mountshare`, `OwnDevUnit/c/lockserial`

## Disk 651

- window open: `501/501-The_Game`, `c/MuchMore`
- exit 0: `501/Fonts/Basic/28`, `501/Fonts/Basic/32`, `501/Fonts/script/16`, `501/Fonts/script/8`, `c/XIcon`
- exit 1-20: `c/lha`
- other exit code: `501/Fonts/Helvetica/24`, `501/Fonts/Helvetica/9`, `501/Fonts/ruby/12`, `501/Fonts/ruby/15`, `501/Fonts/ruby/8`

## Disk 654

- window open: `c/MuchMore`
- exit 0: `NewBoot/NBInstall_NTSC`, `NewBoot/NBInstall_PAL`
- running without a window: `WBLink/WBLink`
- exit 1-20: `c/lha`
- other exit code: `2View/2View`, `DSound/DSound`

## Disk 656

- window open: `c/MuchMore`, `JbSpool/JbSpool`, `SurfacePlot/SurfacePlot`
- exit 0: `c/XIcon`
- running without a window: `CyberCron/CyberCron`, `Pipeline/Pipeline_II.game`

## Disk 657

- window open: `c/MuchMore`, `K4Editor/K4Ed_Professional`, `NoDelete/NoDelete`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 659

- window open: `c/MuchMore`, `Celest/Celestial_Caesars`
- exit 0: `MungWall/MungList`
- running without a window: `Adventure/Adventure`, `MungWall/MungWall`, `MungWall/MungWall.par`
- exit 1-20: `c/lha`

## Disk 660

- window open: `c/MuchMore`, `Eaters/Eaters`
- exit 0: `c/XIcon`, `LoveMice/LoveMice`, `VMB/Video Music Box`
- running without a window: `Diamonds/Diamonds`, `Kan/installKAN`, `Kan/PINSTALL`
- exit 1-20: `Kan/PDOS`, `Kan/SameDay`
- other exit code: `Diamonds/fonts/small/8`, `VMB/VMB.ENV/vmbfont/amiga/8`

## Disk 662

- window open: `c/MuchMore`, `Fitness/Fitness`, `HiraganaDemo/Hiragana.Demo`
- running without a window: `Space/Space`
- exit 1-20: `BlackHole/BlackHole`, `Ninfo/ninfo`
- other exit code: `Space/sysedit`

## Disk 665

- window open: `c/MuchMore`
- exit 0: `c/XIcon`, `DiskSpeed/DiskSpeed`, `DiskSpeed/ScsiSpeed`
- running without a window: `Arq/Arq`, `Arq/Upd`
- exit 1-20: `c/lha`

## Disk 666

- window open: `c/MuchMore`, `KME/KME`, `Spectroscope/Spectroscope`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 667

- window open: `c/MEDPlayer`, `c/MuchMore`, `PopUpMenu/PopUpMenu`

## Disk 668

- window open: `c/MuchMore`, `Textra/Textra`
- running without a window: `Exploding/WBStartup/ExpLayers`
- exit 1-20: `c/lha`

## Disk 669

- window open: `c/MuchMore`, `Leggi/Leggi`, `Leggi/LeggiPrefs`, `Leggi/LG`, `VirusChecker/Virus_Checker`
- exit 0: `c/lharc`, `c/XIcon`
- exit 1-20: `SCSIutil/SCSIutil`

## Disk 672

- window open: `c/MuchMore`
- exit 1-20: `c/lha`

## Disk 673

- window open: `c/MuchMore`
- exit 0: `c/XIcon`, `ShellTools/History`, `ShellTools/Recorder`
- running without a window: `Offender/Offender_NTSC`, `Offender/Offender_PAL`
- exit 1-20: `c/lha`, `ShellTools/Foreach`, `ShellTools/Pipe`
- other exit code: `Offender/Fonts/Script/15`, `Offender/Fonts/Script/20`

## Disk 675

- window open: `c/MuchMore`
- exit 1-20: `c/zoo`

## Disk 676

- window open: `c/MuchMore`

## Disk 678

- window open: `c/MuchMore`, `ReOrg/Deutsch/V2.1/ReOrg`, `ReOrg/English/V2.1/ReOrg`, `ResAnalyzer/ResAnalyzer`
- exit 0: `PPLib/LoadPPLib`, `ReOrg/Deutsch/V1.1/ReOrg`, `ReOrg/English/V1.1/ReOrg`

## Disk 679

- window open: `Backcoupling/English/Backcoupling`, `c/MuchMore`
- exit 1-20: `Backcoupling/German/Rückkopplung`, `c/zoo`

## Disk 680

- window open: `c/MuchMore`, `VirusChecker/Virus_Checker`
- exit 0: `ATAP/ConvertAFM`, `ATAP/UnpackFNT`, `ATAP/UnStuffIt`, `c/Mostra`, `c/XIcon`, `SatTrack/SatTrack`
- exit 1-20: `ATAP/ConvertFNT`
- cpu exception: `ATAP/ISOLatin1`

## Disk 682

- window open: `AmiBack/Ami-BackDEMO`, `c/MuchMore`, `ReqChange/GetFile`, `RexxHostLib/FancyDemo`, `Zoom/Zoom`
- exit 0: `c/XIcon`, `ReqChange/ReqChange`, `Zoom/Support/ZoomCheck`
- running without a window: `CyberCron/CyberCron`
- exit 1-20: `ReqChange/ReqAsk`, `Zoom/CRC`

## Disk 683

- window open: `c/MuchMore`, `KFAST/KFAST`, `LE-NAG/1.3/LE-NAG.13`, `LE-NAG/2.0/LE-NAG`
- exit 0: `c/XIcon`, `GMC/SetGMC`, `PrintFiles/Deutsch/PrintFiles`, `PrintFiles/English/PrintFiles`, `ShowLink/ShowLink`

## Disk 684

- window open: `c/MuchMore`
- exit 0: `AL/al`, `c/XIcon`, `CpuClr/cpuclr`, `CpuClr/test`
- running without a window: `EmptyHandler/empty-handler`
- exit 1-20: `c/lha`, `PlaySound/PlaySound`

## Disk 685

- window open: `c/MuchMore`, `DiskPrint/Deutsch/Titel`, `DiskPrint/English/Title`, `FreeCopy/FreeCopy`, `MCMaster/MCMaster`, `YatZ/yatz`
- exit 0: `c/FullView`, `DiskPrint/Deutsch/DiskPrint`, `DiskPrint/English/DiskPrint_NTSC`, `DiskPrint/English/DiskPrint_PAL`, `FreeCopy/as3`, `PublicManager/PublicTools/SetDefPubScreen`, `PublicManager/PublicTools/SetPubModes`
- exit 1-20: `PublicManager/PublicManager`
- other exit code: `FreeCopy/Compare`

## Disk 687

- window open: `AmigaEMS/AmigaEMS`, `c/MuchMore`, `PowerPlayer/PowerPlayer`, `SFCoder/SFCoder`
- exit 0: `c/XIcon`, `PowerPlayer/PMC`, `XPRD/XPRD`, `XPRD/XPRD.030`
- running without a window: `FracBlank/FracBlank_881`, `FracBlank/FracBlank_FFP`, `XSB/xsbcx`
- exit 1-20: `XSB/testxsb`

## Disk 688

- window open: `c/MuchMore`, `OctaMEDPlayer/OctaMEDPlayer`, `ScreenSnap/ScreenSnap`
- exit 0: `OctaMEDPlayer/Programmers/ProPlayer/objconv`
- exit 1-20: `UpdateIcon/UpdateIcon`

## Disk 689

- window open: `AssignWedge/AssignWedge`, `c/MuchMore`, `Phone/The_Phone_Company`, `Phone/The_Phone_Company.Eng`, `TKEd/Convert/Convert`, `TKEd/Doc/MuchMore`, `TKEd/Install`, `TKEd/TKEd`
- exit 0: `c/XIcon`, `TKEd/ErrorTools/TKA68KErr`, `TKEd/ErrorTools/TKOberonErr`
- other exit code: `TKEd/Fonts/TKEd/11`, `TKEd/Fonts/TKEd/13`, `TKEd/Fonts/TKEd/16`

## Disk 692

- window open: `c/MuchMore`

## Disk 693

- window open: `c/MuchMore`

## Disk 695

- window open: `c/MuchMore`, `PPData/PPData`
- exit 0: `c/XIcon`, `ICalc/icalc`

## Disk 696

- window open: `c/MuchMore`, `IFSLab/IFSLab`, `MemSnap/MemSnap`, `TinyClock/TinyClock`
- exit 0: `c/XIcon`, `CLITools/Time/time`, `CLITools/Touch/touch`
- running without a window: `WindowTiler/WindowTiler`
- exit 1-20: `c/lha`

## Disk 701

- window open: `c/MuchMore`, `Examiner/Examiner`, `SpellCheck/SpellCheck`
- exit 0: `c/XIcon`, `Du/du`, `SpellCheck/Fonts/SpellCheck/8e`
- exit 1-20: `c/lha`

## Disk 702

- window open: `A-Gene/A-GENE`, `A-Gene/c/format`, `c/MuchMore`, `DoubleSquares/DoubleSquares`, `PointToPoint/Point_to_Point`
- exit 0: `A-Gene/c/show`, `c/XIcon`
- other exit code: `A-Gene/Fonts/agene/15`, `A-Gene/Fonts/agene/16`, `A-Gene/Fonts/agene/8`, `DoubleSquares/fonts/Poster_Ger/19`
- cpu exception: `DoubleSquares/Decode`

## Disk 704

- window open: `c/MuchMore`, `GrabIFF/GrabIFF`, `PowerPlayer/PowerPlayer`, `SFCoder/SFCoder`, `SunClock/SunClock`
- exit 0: `c/XIcon`, `PowerPlayer/PMC`
- running without a window: `GrabIFF/GrabIFFHandler`, `SPClock/SPClock`
- exit 1-20: `c/lha`, `Flex/flex`

## Disk 705

- window open: `c/MuchMore`, `CrossMaze/CrossMaze`, `FishCat/FishCat`, `MFR/MFR`
- exit 1-20: `c/lha`, `FishCat/FCExport`

## Disk 706

- window open: `ABackup/ABackup`, `ABackup/ABackupEnglish`, `APrf/APrf`, `APrf/APrfEnglish`, `AUSH/NewAUSH_WB13`, `c/MuchMore`, `PatchOS/Patch2.0`, `WalkingMan/Mann`, `WalkingMan/WalkingMan`
- exit 0: `AUSH/AUSH`
- running without a window: `PatchOS/Patch2.0Handler`

## Disk 708

- window open: `c/MuchMore`, `SmartED/DX7 Editor (Demo)`, `VoiceBoy/DX7 VoiceBoy`
- exit 1-20: `c/lha`, `HardBlocks/HBtool`

## Disk 711

- window open: `c/MuchMore`, `Solitaire/Klondike`, `TheWeb/Web`
- exit 0: `c/XIcon`, `MouseAideDEMO/MouseAideDEMO`, `TheWeb/Traveller`
- running without a window: `WindowTool/WindowTool`
- exit 1-20: `TheWeb/Brancher`, `TheWeb/MODULES/Sync`
- cpu exception: `TheWeb/MODULES/ClipnScale`, `TheWeb/MODULES/FFT`, `TheWeb/MODULES/FileRead`, `TheWeb/MODULES/Gate`, `TheWeb/MODULES/GCut`, `TheWeb/MODULES/Lissajous`, `TheWeb/MODULES/Master`, `TheWeb/MODULES/Play`, `TheWeb/MODULES/RanGen`, `TheWeb/MODULES/Scope`

## Disk 712

- window open: `AniMan/AniMan3.0`, `c/MuchMore`, `HamLabDemo/HamLabPlus_Demo`, `JEyes/JEyes`, `Solitaire/AmigaSolitaire`
- exit 0: `c/XIcon`, `HamLabDemo/Filters/export_eps`, `HamLabDemo/Filters/export_hl`, `HamLabDemo/Filters/export_iff24`, `HamLabDemo/Filters/gif_input`, `HamLabDemo/Filters/hl2_input`, `HamLabDemo/Filters/ilbm_input`, `HamLabDemo/Filters/mtv_input`, `HamLabDemo/Filters/qrt_input`
- exit 1-20: `HamLabDemo/Filters/bmp2hl`, `HamLabDemo/Filters/jpeg2hl`, `HamLabDemo/Filters/pnm2hl`, `HamLabDemo/Filters/ras2hl`, `HamLabDemo/Filters/spec2hl`, `HamLabDemo/Filters/special2hl`, `HamLabDemo/Filters/targa2hl`, `HamLabDemo/Filters/tiff2hl`

## Disk 713

- window open: `c/MuchMore`, `JoinSounds/JoinSounds`, `LongPlay/longplay`, `MathsAdv/TheMathsAdventure`, `ReflexTest/Reflex_Test`
- exit 0: `c/XIcon`, `Free/Free`, `ICalc/icalc`, `JoinSounds/Xicon`

## Disk 714

- window open: `c/MuchMore`, `Joey/Joey`
- exit 0: `c/XIcon`
- running without a window: `CoGo/CoGo1.0`
- exit 1-20: `XStat/XStat`

## Disk 715

- window open: `c/MuchMore`
- exit 1-20: `c/lha`, `LhA/LhA`, `LhA/unixutil/JoinLZH`, `LhA/unixutil/SplitLZH`

## Disk 716

- window open: `BCount/BCount`, `c/MuchMore`, `ReOrg/V2.31/ReOrg`
- exit 0: `ReOrg/V1.1/ReOrg`
- exit 1-20: `c/lha`, `Wasp/bin/Wasp.000`, `Wasp/bin/Wasp.030.881`

## Disk 722

- window open: `c/MuchMore`, `Counting/Count`
- exit 0: `c/XIcon`, `Counting/fonts/plymouth/44`
- exit 1-20: `c/lha`

## Disk 723

- window open: `AniMan/AniMan3.2`, `c/MuchMore`, `DiskMate/DiskMate`, `EternalRome/EternalRome`, `MemGauge/MemGauge`, `PrinterCTRL/PrinterCTRL`
- exit 0: `c/XIcon`

## Disk 724

- window open: `BackUP/BackUP`, `c/MuchMore`, `XSearch/Deutsch/XSearch`, `XSearch/English/XSearch`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`
- other exit code: `BackUP/fonts/BackUP/15`

## Disk 726

- window open: `c/MuchMore`, `HamLabDemo/HamLabPlus_Demo`, `Hextract/Hextract`, `P-Index/indexbuilder`
- exit 0: `HamLabDemo/Filters/export_eps`, `HamLabDemo/Filters/export_hl`, `HamLabDemo/Filters/export_iff24`, `HamLabDemo/Filters/export_jpeg`, `HamLabDemo/Filters/gif_input`, `HamLabDemo/Filters/hl2_input`, `HamLabDemo/Filters/ilbm_input`, `HamLabDemo/Filters/jpeg_input`, `HamLabDemo/Filters/mtv_input`, `HamLabDemo/Filters/qrt_input`, `P-Index/itb`, `P-Index/P-Index`, `P-Index/P-Index.orig`, `P-Index/P-Reader`, `P-Reader/P-Reader`, `PowerSnap/PowerSnap`
- exit 1-20: `HamLabDemo/Filters/bmp2hl`, `HamLabDemo/Filters/pnm2hl`, `HamLabDemo/Filters/ras2hl`, `HamLabDemo/Filters/spec2hl`, `HamLabDemo/Filters/special2hl`, `HamLabDemo/Filters/targa2hl`, `HamLabDemo/Filters/tiff2hl`

## Disk 729

- window open: `c/MuchMore`, `FF/FF`
- exit 1-20: `c/lha`
- other exit code: `DSound/DSound`

## Disk 730

- window open: `c/MuchMore`

## Disk 731

- window open: `c/MuchMore`, `FindIt/FindIt`, `GadToolsBox/GadToolsBox`, `GadToolsBox/Oberon/AllInOneTest`, `GadToolsBox/Oberon/FAdaptPALTest`
- exit 0: `c/XIcon`, `QMouse/QMouse`
- exit 1-20: `GadToolsBox/c/View`

## Disk 733

- window open: `AntiCicloVir/AntiCicloVir_V16`, `c/MuchMore`, `Cube/Cube`
- running without a window: `Sushi/sushi`

## Disk 735

- window open: `c/MuchMore`, `PowerVisor/docs/searchit.gcc`
- exit 0: `PowerVisor/docs/ConvertGuide2Doc`, `PowerVisor/docs/searchit`, `PowerVisor/docs/searchit.lc`

## Disk 739

- window open: `c/MuchMore`, `Deft/Deft`, `Hyper/Hyper`, `InScript/InScript`, `WKSC/WKSC`
- exit 0: `Hyper/help`, `IconAuthor/IconAuthor`, `Keti/Keti`

## Disk 741

- window open: `BioComp/BioComp`, `c/MuchMore`
- exit 0: `Shell2Front/Shell2Front`
- exit 1-20: `c/lha`, `ShowI/ShowI`, `Sizer/Sizer`

## Disk 742

- window open: `c/MuchMore`, `CloseWD/CloseWD`, `ColorSwitch/ColorSwitch`, `KeyClick/keyclick`
- exit 0: `AList/AList`, `ICalc/icalc`, `SetPrefs/SetPrefs`
- running without a window: `Pal/pal`, `PatchLace/patchlace`

## Disk 744

- window open: `AutoRunner/AutoRunner`, `c/MuchMore`, `FO2/FO2`, `FO2/Sources_FO2/FO2`, `Hextract/Hextract`, `P-Index/indexbuilder`, `Statistics/Statistics1.26`
- exit 0: `FO/FO`, `IList/IList`, `NFD/NFD`, `P-Index/itb`, `P-Index/P-Index`, `P-Index/P-Reader`, `P-Reader/P-Reader`

## Disk 747

- window open: `ADoc/ADoc`, `ADoc/ADocEnglish`, `APrf/APrf`, `APrf/APrfEnglish`, `AUSH/NewAUSH_WB13`, `AUSH/NewAUSH_WB20`, `c/MuchMore`
- exit 0: `AUSH/AUSH`
- exit 1-20: `ADoc/AutoConvert`
- other exit code: `libs/reqtools.library13`, `libs/reqtools.library20`

## Disk 748

- window open: `c/MuchMore`, `DeliTracker/DeliTracker_1.3`, `DeliTracker/DeliTracker_2.x`
- exit 0: `DeliTracker/c/Echo`, `DeliTracker/c/EndCLI`, `DeliTracker/c/IconX`, `DeliTracker/Developer/Developer.run`
- exit 1-20: `DeliTracker/c/Copy`
- other exit code: `DeliTracker/DeliPlayers/Delta1.0`, `DeliTracker/DeliPlayers/Delta2.0`, `DeliTracker/DeliPlayers/DSS`, `DeliTracker/DeliPlayers/EMS`, `DeliTracker/DeliPlayers/FC1.3`, `DeliTracker/DeliPlayers/FC1.4`, `DeliTracker/DeliPlayers/Fred`, `DeliTracker/DeliPlayers/FTM`, `DeliTracker/DeliPlayers/GMC`, `DeliTracker/DeliPlayers/Hippel`, `DeliTracker/DeliPlayers/Hippel-COSO`, `DeliTracker/DeliPlayers/IFF-8SVX`, `DeliTracker/DeliPlayers/IFF-SMUS`, `DeliTracker/DeliPlayers/JamCracker`, `DeliTracker/DeliPlayers/KRIS`, `DeliTracker/DeliPlayers/M.O.N`, `DeliTracker/DeliPlayers/MarkII`, `DeliTracker/DeliPlayers/MED`, `DeliTracker/DeliPlayers/Mugician`, `DeliTracker/DeliPlayers/Music-Ass`, `DeliTracker/DeliPlayers/NoiseTrackerPak`, `DeliTracker/DeliPlayers/npacker2`, `DeliTracker/DeliPlayers/npacker3`, `DeliTracker/DeliPlayers/OctaMED`, `DeliTracker/DeliPlayers/OKPlay`, `DeliTracker/DeliPlayers/PlayerStore/TestPlayer`, `DeliTracker/DeliPlayers/PROMIZER`, `DeliTracker/DeliPlayers/SaPlayer`, `DeliTracker/DeliPlayers/SIDMon1.0`, `DeliTracker/DeliPlayers/SIDMon2.0`, `DeliTracker/DeliPlayers/SoundFX13`, `DeliTracker/DeliPlayers/SoundFX20`, `DeliTracker/DeliPlayers/SoundMon`, `DeliTracker/DeliPlayers/ST26`, `DeliTracker/DeliPlayers/StarTrekker4AM`, `DeliTracker/DeliPlayers/TFMX_1.5`, `DeliTracker/DeliPlayers/TFMX_7V`, `DeliTracker/DeliPlayers/TFMX_Pro`, `DeliTracker/DeliPlayers/TME`, `DeliTracker/DeliPlayers/Whittaker`

## Disk 754

- window open: `BootLogo/BootLogo`, `c/MuchMore`, `SofTrack/SofTrack`, `XPK/Workbench/xDrop`
- exit 0: `c/win2front`, `c/XIcon`, `Enforcer/Enforcer`, `Enforcer/LawBreaker`, `Enforcer/Move4K`, `SmartDisk/SmartDisk`, `Win2Front/Win2Front`, `XPK/Workbench/MoviePRO`, `XPK/Workbench/ShowIFF`
- running without a window: `XPK/XFH/patcharp/patcharp`
- exit 1-20: `XPK/Shell/xDir`, `XPK/Shell/xLoadSeg`, `XPK/Shell/xPack`, `XPK/Shell/xpk`, `XPK/Shell/xQuery`, `XPK/Shell/xType`, `XPK/Shell/xup`

## Disk 755

- window open: `c/MuchMore`
- exit 0: `c/pmorenuts`, `OctaMED/OctaMED`

## Disk 756

- window open: `c/MuchMore`, `Run68013/Run68013`
- exit 0: `c/XIcon`, `PopUpMenu/PopUpMenu`
- exit 1-20: `c/lha`

## Disk 757

- window open: `c/MuchMore`, `c/ppanim`, `FollowMouse/FollowMouse`, `PC/PC`, `Uhr/Uhr`
- exit 0: `c/XIcon`, `WBStart/WBStarter`

## Disk 758

- window open: `c/MuchMore`, `MemMometer/mm`, `Mine/Mine.deutsch`, `Mine/Mine.english`, `SysInfo/SysInfo`, `WorldTime/WorldTime`
- exit 0: `c/XIcon`, `GeoTime/fonts/flow_thin/8`, `GeoTime/geotime_g`, `GeoTime/geotime_gdb`, `GeoTime/geotime_m`, `GeoTime/geotime_m_wb`
- running without a window: `NoChange/NoChange`
- exit 1-20: `BFormat/BFormat`

## Disk 759

- window open: `ABackup/ABackup`, `ABackup/ABackupEnglish`, `AZap/AZap`, `AZap/AZapEnglish`, `BioRhythm/BioRhythm`, `c/MuchMore`, `CDTV-Player/CDTV-Player`, `LSLabel/LSlab`

## Disk 761

- window open: `AztecErr/AztecErr`, `c/MuchMore`, `Installer/Installer`, `LE-NAG/LE-NAG`, `LE-NAG/LE-NAG.13`, `SFragMem/SFragMem`, `Struct-Saver/Struct-Saver`
- exit 0: `Blitt/blitt`, `c/XIcon`, `LE-NAG/Utilities/ASCII2Events`, `LE-NAG/Utilities/Events2ASCII`, `MemWaste/MemWaste`
- exit 1-20: `PassWord/PassWord`, `RemLib/RemLib`

## Disk 762

- window open: `C/MuchMore`
- exit 0: `C/XIcon`

## Disk 765

- window open: `c/MuchMore`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 768

- window open: `c/MuchMore`, `Uedit/UE`
- exit 0: `Uedit/F`, `Uedit/s-u`, `Uedit/UHC`

## Disk 769

- window open: `ALook/ALook`, `c/MuchMore`, `CopperPrefs/Copper`, `CopperPrefs/CopperPrefs`, `MeMon/MeMon`, `PowerPlayer/PowerPlayer`
- exit 0: `c/XIcon`, `PowerPlayer/PMC`
- running without a window: `CopperPrefs/SetCopper`, `LoadSpy/LoadSpy_V1.00`

## Disk 770

- window open: `c/MuchMore`

## Disk 771

- window open: `c/MuchMore`
- exit 0: `AutoSave/autosave`, `Sing/Sing`
- running without a window: `PKludge/PKludge`, `PubChange/PubChange`
- exit 1-20: `NiceMove/nice_move`, `Sound/Sound`, `SourcOpt/sourcopt`

## Disk 773

- window open: `c/MuchMore`, `Wangle/Wangle`, `Wangle/WangleEdi`
- exit 0: `c/XIcon`, `Detache/Detache`, `Enforcer/Enforcer`, `Enforcer/LawBreaker`, `Enforcer/Move4K`, `Ls/ls`, `Ls/ls.030`, `NewPop/CalcTextWidth`, `NewPop/NewPop`, `Wangle/Stack`

## Disk 774

- window open: `c/MuchMore`
- exit 0: `ExtraCmds/bin/Concat`, `ExtraCmds/bin/Count`, `ExtraCmds/bin/Head`, `ExtraCmds/bin/Split`, `ExtraCmds/bin/Tee`, `ExtraCmds/bin/Unique`, `SetASLDim/SetAslDim`
- running without a window: `HuntWindows/huntwindows`, `SetSystem/SetSystem`
- exit 1-20: `ExtraCmds/bin/Common`, `ExtraCmds/bin/DirTree`, `ExtraCmds/bin/Lower`, `ExtraCmds/bin/TimeCom`

## Disk 776

- window open: `c/MuchMore`, `JEd/jed`, `XDME/XDME`
- exit 0: `CopDis/copdis`
- exit 1-20: `JEd/makerefs`, `JEd/pubman`, `WFile/WFile`

## Disk 779

- window open: `c/MuchMore`, `Plasma/plasma_256`
- exit 0: `AAP_AAC/aac`, `AAP_AAC/aap`
- running without a window: `VPortPatch/MakeVPort_Patch`
- exit 1-20: `RDBInfo/rdbinfo`

## Disk 780

- window open: `ABackup/ABackup`, `ABackup/ABackupEnglish`, `c/MuchMore`, `MEM/MEM`, `NickPrefs/BusyPointer`, `NickPrefs/Floppy`, `NickPrefs/WBPicture`
- exit 0: `c/Mostra`, `NickPrefs/NickPrefs`

## Disk 781

- window open: `c/MuchMore`, `PowerSnap/PowerSnap`, `TKEd/c/MuchMore`, `TKEd/Convert_Configuration/Convert`, `TKEd/Install`, `TKEd/TKEd`
- exit 0: `c/XIcon`, `TKEd/c/StartScript`, `WBVerlauf/WBVerlauf`
- running without a window: `TWA/TWA`
- exit 1-20: `TKEd/c/LhA`
- other exit code: `PowerSnap/PowerSnap-handler`, `TKEd/fonts/TKEd/11`, `TKEd/fonts/TKEd/12`, `TKEd/fonts/TKEd/13`, `TKEd/fonts/TKEd/16`, `TKEd/fonts/TKEd/8`

## Disk 782

- window open: `c/MuchMore`, `TwilightZone/tz`
- exit 0: `c/XIcon`
- running without a window: `DFA/DFA`, `DFA/DFA_020`, `TwilightZone/OS13/TZ`, `TwilightZone/OS20/TZ`, `Yak/Yak`
- exit 1-20: `ValCon/ValCon`

## Disk 785

- window open: `c/MuchMore`, `FileStorage/FileStorage`, `FileStorage/FileStorage.small`, `FileStorage/Unlock`, `ScrnTst/ScrnTst`, `SeePix/SeePix`, `ShowGerb/Showgerb`, `YAPS/Deutsch/yaps`, `YAPS/English/yaps`
- exit 0: `c/XIcon`, `UCD/UCD`
- exit 1-20: `RomCon/RomCon`, `Timing/Timing33`, `Timing/Timing36`

## Disk 786

- window open: `c/MuchMore`, `Hyper/Hyper`, `Macro/macro`, `VirusZ/VirusZ`
- exit 0: `Hyper/fonts/Pearl/8`, `Hyper/help`, `IconAuthorDemo/fonts/Pearl/8`, `IconAuthorDemo/IconAuthorDemo1.06`, `Joy2Key/Joy2Key`
- running without a window: `RSM/rsm`
- exit 1-20: `VirusZ/Tools/DLD`
- other exit code: `Hyper/fonts/opal/12`, `Hyper/fonts/opal/9`, `IconAuthorDemo/fonts/opal/12`, `IconAuthorDemo/fonts/opal/9`, `VirusZ/Libs/reqtools.library.13`, `VirusZ/Libs/reqtools.library.20`

## Disk 787

- window open: `c/MuchMore`, `Scale/scale`, `Viewtek/VT`, `Viewtek/VT_IV24`, `Viewtek/VT_Small`, `Yacht/YACHT`
- exit 0: `AppISizer/AppISizer`, `GetSC/GetSC`, `SetSC/SetSC`, `Spartan/generic_version/SetBase2.3`, `Spartan/generic_version/spartan.device`, `Spartan/true_SCSI_version/SetBase2.4`, `Spartan/true_SCSI_version/spartan.device`
- exit 1-20: `MakeInfo/makeinfo`, `MakeInfo/texindex`, `RIVer/RIVer`

## Disk 789

- window open: `c/MuchMore`, `PongoDemo/PoNGoDEMO`
- exit 0: `c/XIcon`, `QMouse/QMouse`
- exit 1-20: `MakeDMake/MakeDMake`

## Disk 791

- window open: `c/MuchMore`, `HSV/HSV`, `Replex/Replex`
- exit 0: `c/mostra`, `ScsiTape/l/tape-handler`
- running without a window: `RADBack/RADBack`
- exit 1-20: `ScsiTape/gnutar`

## Disk 792

- window open: `AmigaBase/AmigaBase`, `c/MuchMore`, `DragIt/prefs/Drag`, `WBPat/WBPat`
- exit 0: `c/XIcon`, `TClass/showbytes`, `TClass/TClass`
- running without a window: `DragIt/DragIt`

## Disk 793

- window open: `c/MuchMore`, `ReflexFinal/ReflexFinal`, `SOUNDEffect/Version_1.30`
- running without a window: `Snap/minsnap`, `Snap/snap`

## Disk 795

- window open: `c/MuchMore`
- exit 0: `c/XIcon`, `UnDelete/UnDelete`

## Disk 796

- window open: `c/MuchMore`
- exit 0: `c/XIcon`

## Disk 800

- window open: `c/MuchMore`, `ColorSaver/ColorSaver`, `ColorSaver/ColorTest`, `DocDump/DD_Install`, `DocDump/DocDump`, `Least/Least`, `Least/LeastP`, `MoonTool/moontool`
- exit 0: `c/Mostra`, `c/XIcon`, `Enforcer/Enforcer`, `Enforcer/LawBreaker`, `Enforcer/Move4K`, `IffBoot/IffBoot`, `MungWall/munglist`
- running without a window: `MungWall/mungwall`, `MungWall/mungwall.par`

## Disk 801

- window open: `c/MuchMore`, `Convert/Convert`, `Luna/Luna`, `PowerData/PowerData`, `TWC/TWC`
- exit 0: `c/IView`, `CyberX10/CyberX10`
- running without a window: `CyberCron/CyberCron`

## Disk 802

- window open: `c/MuchMore`, `FastLife/FastLife`, `FastLife/ReqTools/Prefs/ReqTools`
- exit 0: `AppISizer/AppISizer`, `QMouse/QMouse`
- exit 1-20: `Fd2AsmInc/fd2AsmInc`

## Disk 803

- window open: `c/MuchMore`, `HyperANSI/HyperANSI`, `MiniPac/Minipac`, `SCAN8800/SCAN8800`, `SCAN8800/SCAN8800_T`
- exit 0: `c/IView`
- running without a window: `SCAN8800/Example_in_C/SCAN8800_1`, `SCAN8800/Example_in_C/SCAN8800_2`
- exit 1-20: `Hackdisk/HackDiskTest`
- other exit code: `HyperANSI/Fonts/HyperANSI/8`
- cpu exception: `Hackdisk/hackdisk.device`

## Disk 804

- window open: `AmigaWorld/AmigaWorld`, `c/MuchMore`, `DiskMate/DiskMate`, `Euphorion/Euphorion-Game`, `TrueED/TrueED`
- exit 0: `c/XIcon`, `Password/Password`
- running without a window: `PubChange/PubChange`
- other exit code: `AmigaWorld/Fonts/Lucifer/8`

## Disk 805

- window open: `c/MuchMore`, `CDTV-Player/CDTV-PLAYER1.5`, `Clouds/Clouds`
- exit 0: `Cleo/bin/inter`
- exit 1-20: `Sizer/Sizer`
- other exit code: `Cleo/bin/cleo`

## Disk 810

- window open: `c/MuchMore`, `PrintManager/PrintManager`, `Snake/snake`, `StarClock/StarClock`
- exit 0: `Amiga_E/Bin/D`, `Amiga_E/Bin/EC`, `Amiga_E/Bin/Iconvert`, `Amiga_E/Bin/ShowHunk`, `Amiga_E/Bin/ShowModule`
- running without a window: `TimeKeeper/TimeKeeper`
- exit 1-20: `Amiga_E/Bin/Pragma2Module`, `MakeDMake/MakeDMake`
- other exit code: `PrintManager/spool.device`

## Disk 811

- window open: `bsh/newbsh`, `c/MuchMore`, `MagicNoises/MEDPlayer`, `WhiteLion/WhiteLion_FD_d`, `WhiteLion/WhiteLion_FD_gb`
- exit 0: `bsh/bsh`, `bsh/ls`
- exit 1-20: `bsh/lodlib`
- other exit code: `bsh/test`

## Disk 812

- window open: `c/MuchMore`, `PPMC/Binaries/PPMC`, `PPMC/Binaries/PPMC_030`, `PPMC/Binaries/PPMC_040`, `PPMC/Installation/Workbench2.0`, `SCAN8800/SCAN8800`, `SCAN8800/SCAN8800_T`
- running without a window: `SCAN8800/Example_in_C/scan8800_1`, `SCAN8800/Example_in_C/scan8800_2`

## Disk 813

- window open: `AmigaBase/AmigaBase`, `c/MuchMore`, `MinedOut/Mined_Out`
- exit 0: `c/XIcon`
- other exit code: `AmigaBase/libs/reqtools.library.13`, `GIFdatatype/Gif.datatype`

## Disk 816

- window open: `c/MuchMore`, `Egypt/Egypt`, `Look/LookV1.6`
- exit 0: `c/XIcon`
- exit 1-20: `c/lha`

## Disk 817

- window open: `c/MuchMore`, `EditKeys/EditKeys`, `Install/Install`, `S-Text/S-Text.docSE`, `S-Text/What's_New.SE`
- exit 0: `CTimer/CTimer1/test1`, `CTimer/CTimer2/test2`, `Hextract/Hextract2`, `S-Text/S-Text`

## Disk 818

- window open: `c/MuchMore`, `LoadLibrary/LoadLibrary`, `UUCoderWindow/UUCoderWin`
- exit 0: `c/XIcon`, `WatchStack/WatchStack`
- exit 1-20: `c/lha`

## Disk 819

- window open: `c/MuchMore`, `JukeBox/JukeBox`, `MemoMaster/mm2`, `OctaMEDPlayer/OctaMEDPlayer`
- exit 0: `c/XIcon`, `OctaMEDPlayer/PMore`

## Disk 820

- window open: `c/MuchMore`, `Databench/Deutsch/Databench.DEMO`, `Databench/English/Databench.DEMO`, `QuickFile/QuickFile`, `SysInfo/SysInfo`, `VirusZ/VirusZ`, `VirusZ/VZBE`
- exit 0: `Databench/Module/Datamat.IMPORT`
- exit 1-20: `VirusZ/Tools/DLD`
- other exit code: `VirusZ/Libs/reqtools.library.13`, `VirusZ/Libs/reqtools.library.20`

## Disk 821

- window open: `c/MuchMore`

## Disk 822

- window open: `c/MuchMore`

## Disk 823

- window open: `c/MuchMore`

## Disk 825

- window open: `AII/AII`, `ASokoban/ASokoban`, `c/MuchMore`, `VirusChecker/Virus_Checker`, `WComm/English/WComm`, `WComm/German/WComm_G`
- exit 0: `c/XIcon`
- exit 1-20: `WComm/English/AskReq`, `WComm/German/AskReq`

## Disk 826

- window open: `Asteriods/AsteriodsII`, `c/MuchMore`, `DMEFReq/DMEFreq`, `MemSnap/MemSnapII`, `SoftLock/SoftLock`
- exit 0: `Asteriods/fonts/basic/32`, `c/XIcon`
- other exit code: `Asteriods/fonts/fixplain7/12`, `Asteriods/fonts/hires-5a/6`, `Asteriods/fonts/hires-5a/7`, `Asteriods/fonts/hires-5a/8`, `MemSnap/fonts/tracers/6`, `MemSnap/fonts/tracers_bold/6`
- load error: `Date2Day/Date2Day`

## Disk 829

- window open: `c/MuchMore`

## Disk 830

- window open: `c/MuchMore`

## Disk 831

- window open: `c/MuchMore`
- exit 1-20: `c/lha`
- other exit code: `GrabKick/GrabKick`

## Disk 832

- window open: `c/MuchMore`
- exit 0: `NameThatMonster/NameThatMonster`
- exit 1-20: `c/lha`, `FakeKey/FakeKey`

## Disk 834

- window open: `c/MuchMore`, `WBGenie/WBGenie`
- exit 1-20: `InfoTools/infochar`, `InfoTools/infodump`, `InfoTools/txd`, `InfoTools/verify`, `PInfoCom/pinfo`

## Disk 835

- window open: `c/MuchMore`, `MandelSquare/MandelSquare`, `Mine/Mine.deutsch`, `Mine/Mine.english`, `Mines/Mines`, `SuperDark/Blankers/flyingtoaster.dark`, `SuperDark/Blankers/time.dark`, `SuperDark/SuperDark`, `SuperDark/SuperDark_1.3`, `SuperFormatter/SuperFormatter`
- exit 0: `SuperDark/Blankers/plasma_cycle.dark`, `SuperDark/Blankers/slide_show.dark`, `SuperDark/Blankers/star.dark`
- running without a window: `SuperDark/Blankers/anim.dark`, `SuperDark/Blankers/arexx.dark`, `SuperDark/Blankers/aswarm.dark`, `SuperDark/Blankers/effets.dark`, `SuperDark/Blankers/firework.dark`, `SuperDark/Blankers/fracblank.dark`, `SuperDark/Blankers/line.dark`, `SuperDark/Blankers/line2.dark`, `SuperDark/Blankers/melt.dark`, `SuperDark/Blankers/mistify.dark`, `SuperDark/Blankers/music.dark`, `SuperDark/Blankers/plasma.dark`, `SuperDark/Blankers/shuffle.dark`, `SuperDark/Blankers/spot.dark`
- exit 1-20: `c/lha`

## Disk 836

- window open: `c/MuchMore`, `DocPrint/DocPrintD`, `DocPrint/DocPrintE`, `FSim/UnPack`, `Slicer/Slicer`
- exit 0: `c/XIcon`, `FSim/lharc`, `Slicer/ILBM.Library`

## Disk 837

- window open: `c/MuchMore`, `Life/life`
- exit 0: `c/XIcon`
- running without a window: `UnixDirs/UnixDirsII`
- exit 1-20: `c/lha`

## Disk 839

- window open: `c/MuchMore`, `Japanese/JapaneseVocabulary/JapaneseVocabulary`, `Japanese/WordADay/WordADay`, `LazyBench/LazyBench1.3`, `LazyBench/LazyBench2.0`, `SSW/SSW`
- exit 0: `Japanese/Fonts/Nihongo/15`
- running without a window: `Japanese/JapaneseVocabulary/JapaneseVocabularySmall`, `Japanese/WordADay/WordADaySmall`, `TrashIcon/TrashIcon`

## Disk 840

- window open: `c/MuchMore`, `OctaMED/OctaMED`, `OctaMED/OctaMEDPlayer`
- exit 0: `c/msg`, `c/msg2`, `c/XIcon`, `OctaMED/Programmers/MODPlayer/objconv`

## Disk 841

- window open: `c/MuchMore`, `PowerData/PowerData`, `PowerData/PowerDataARexx`
- exit 0: `c/XIcon`
- running without a window: `AniMan/AniMan5`
- other exit code: `GifInfo/GifInfo`

## Disk 842

- window open: `c/MuchMore`
- exit 1-20: `c/lha`
- cpu exception: `AntiCicloVir/AntiCicloVir`

## Disk 843

- window open: `BrowserII/2.0/BD`, `BrowserII/2.0/BrowserII`, `C/MuchMore`, `C/MuchMorePoPa`, `MeMeter/MeMeter`, `ParM/1.3/ParM`, `ParM/1.3/SetMouse`, `ParM/2.0/ParM`, `ParM/2.0/SetMouse`
- exit 0: `C/LirePic`, `ParM/1.3/C/End`, `ParM/1.3/C/ParMCD`, `ParM/1.3/C/WaitReturn`, `ParM/2.0/C/End`, `WBRun/1.3/WBRun`, `WhatIs/2.0/AddIcon`, `WhatIs/2.0/For`, `WhatIs/AskReparse`
- exit 1-20: `BrowserII/1.3/BD`, `BrowserII/1.3/BrowserII`, `BrowserII/2.0/C/BaseName`, `BrowserII/2.0/C/For`, `BrowserII/2.0/C/TackOn`, `BrowserII/2.0/C/VolName`, `ParM/2.0/C/ParMCD`, `WBRun/2.0/WBRun`

## Disk 844

- window open: `c/MuchMore`, `DBB/DBB`, `DiskPrint/Deutsch/DiskPrint`, `DiskPrint/Deutsch/FullView`, `DiskPrint/English/MuchMore`, `DiskPrint/English/Title`
- exit 0: `c/XIcon`, `DBB/fonts/hpcalc/18`, `DiskPrint/Deutsch/XICON`, `DiskPrint/English/DiskPrint_NTSC`, `DiskPrint/English/DiskPrint_PAL`, `DiskPrint/English/FullView`, `DiskPrint/English/XICON`

## Disk 847

- window open: `ADM/AddressMaster`, `ADM/Hilfsprogramme/AdressUmwandler`, `c/MuchMore`, `MidiChords/midichords`

## Disk 848

- window open: `c/MuchMore`, `Poker/Poker`
- exit 1-20: `c/lha`

## Disk 849

- window open: `BackGammon/BackGammon`, `c/MuchMore`, `CDTV-Player/CDTV-PLAYER`, `MathPlot/MathPlot`, `RRT/RRT`
- exit 0: `AmigaPascal/Amiga-Pascal`, `AmigaPascal/Examples/Example1.exe`, `c/XIcon`
- exit 1-20: `AmigaPascal/a68k`
- other exit code: `AmigaPascal/blink`

## Disk 851

- window open: `AmigaWorld/AmigaWorld`, `ArmyMiner/ArmyMiner`, `c/MuchMore`, `GraphPaper/GraphPaper`, `HyperANSI/HyperANSI`
- exit 0: `c/XIcon`, `SingleFile/SingleFile`
- other exit code: `AmigaWorld/Fonts/Lucifer/8`, `HyperANSI/Fonts/HyperANSI/8`

## Disk 853

- window open: `c/MuchMore`, `Hyper/Hyper`, `IconAuthorDemo/IconAuthorDemo1.08g`, `MapTrix/MapTrix`, `QDisk/QDisk`
- exit 0: `c/XIcon`, `Hyper/fonts/Pearl/8`, `Hyper/help`, `IconAuthorDemo/fonts/Pearl/8`
- running without a window: `AppISizer/AppISizer`
- exit 1-20: `ADtoHT/ADtoHT`, `PhxAss/PhxAss`, `PhxLnk/PhxLnk`
- other exit code: `Hyper/fonts/opal/12`, `Hyper/fonts/opal/9`, `IconAuthorDemo/fonts/opal/12`, `IconAuthorDemo/fonts/opal/9`

## Disk 855

- window open: `c/MuchMore`, `KeyCall/Keycall`, `KeyCall/WB2_Icon`
- exit 0: `Banner/banner`, `c/XIcon`, `KeyCall/KeyMenu`, `KeyCall/More`, `LP/files`, `LP/lp`, `LP/ti`
- exit 1-20: `c/lha`

## Disk 856

- window open: `c/MuchMore`
- exit 0: `c/XIcon`
- running without a window: `ButlerJames/Butler`
- exit 1-20: `c/lha`

## Disk 857

- window open: `c/MuchMore`, `SolitaireSamp/Solitaire Sampler`, `UDraw/UDraw`
- exit 0: `c/XIcon`, `Eval/Eval`, `MakePatch/libs/PTool.Library`, `MakePatch/MakePatch`, `MakePatch/PatchEm`
- other exit code: `SolitaireSamp/fonts/Times/24`, `SolitaireSamp/fonts/topaz/11`, `UDraw/Fonts/Thin/7`, `UDraw/Fonts/Tpz/14`
- cpu exception: `UDraw/devs/keymaps/UDraw`

## Disk 858

- window open: `c/hyper`, `c/MuchMore`, `SuperDark/Blankers/flyingtoaster.dark`, `SuperDark/Blankers/time.dark`
- exit 0: `SuperDark/Blankers/aswarm.dark`, `SuperDark/Blankers/firework.dark`, `SuperDark/Blankers/music.dark`, `SuperDark/Blankers/plasma_cycle.dark`, `SuperDark/Blankers/slide_show.dark`, `SuperDark/Blankers/star.dark`
- running without a window: `EPU/l/EPU1.handler`, `EPU/l/EPU2.handler`, `EPU/l/EPU3.handler`, `SuperDark/Blankers/anim.dark`, `SuperDark/Blankers/arexx.dark`, `SuperDark/Blankers/effects.dark`, `SuperDark/Blankers/line.dark`, `SuperDark/Blankers/line2.dark`, `SuperDark/Blankers/melt.dark`, `SuperDark/Blankers/mistify.dark`, `SuperDark/Blankers/plasma.dark`, `SuperDark/Blankers/shuffle.dark`, `SuperDark/Blankers/spot.dark`, `SuperDark/Blankers/text.dark`, `SuperDark/SuperDark`
- exit 1-20: `EPU/c/EPU`, `EPU/util/Recomp`
- cpu exception: `SuperDark/Blankers/fracblank.dark`

## Disk 859

- window open: `c/MuchMore`, `PPMC/Binaries/PPMC`, `PPMC/Binaries/PPMC_030`, `PPMC/Installation/Workbench2.0`
- exit 0: `DCmp/fcmp`, `DirKing/DirKing`, `NewDate/NewDate`, `NewDate/NewDate_EDFN`, `NewDate/NewDate_INT`, `PARex/PARex`
- exit 1-20: `DCmp/demo`

## Disk 862

- window open: `BEAV/Beav`, `BioRhythm/BioRhythm`, `c/MuchMore`, `GlobeAnim/View`, `ScopePrint/scope-print`
- exit 0: `c/XIcon`, `PhoneList/pl`

## Disk 865

- window open: `c/MuchMore`, `Genealogist/ArJay`
- exit 0: `AntiCicloVir/AntiCicloVir`, `c/XIcon`
- running without a window: `Back&Front/toBack&Front`, `Back&Front/toBack&Front_D`
- other exit code: `Genealogist/AmigaGuide/Amigaguide`

## Disk 866

- window open: `c/MuchMore`, `CFX/libs/ReqToolsPrefs/ReqTools`, `Degrader/Degrader`, `Oscillograph/English/Oscillograph`, `Oscillograph/German/Oszi`, `PC-TaskDemo/PC-TaskDemo`, `PC-TaskDemo/Register`
- exit 0: `c/XIcon`, `CFX/cfx`, `PC-TaskDemo/LeaveSlowFast`, `PC-TaskDemo/TDPatch1213`, `Xerox4045/Xerox_4045`
- exit 1-20: `DRED/dred`, `FLOOZY/floozy`

## Disk 869

- window open: `c/MuchMore`, `CL_SEP92/FullView`, `Clock/Clock`, `Uhr/Uhr`
- exit 0: `c/XIcon`, `Clock/c/Sam`

## Disk 873

- window open: `c/MuchMore`, `Cross/Cross`
- exit 0: `c/XIcon`, `FInf/FInf`
- exit 1-20: `c/lha`
- other exit code: `MRIconSort/MRIconSort`

## Disk 874

- window open: `c/MuchMore`, `DFA/DFA/DFA`, `DFA/DFA_020/DFA`
- exit 0: `DFA/c/Installer`
- running without a window: `TWA/TWA`
- exit 1-20: `DFA/c/lha`
- other exit code: `DFA/locale/Languages/suomi.language`

## Disk 875

- window open: `ADoc/ADoc`, `APrf/APrf`, `APrf/APrfEnglish`, `AZap/AZap`, `Blanker/Blanker`, `Blanker/ReqTools/ReqTools`, `c/MuchMore`, `SeekSpeed/SeekSpeed`
- exit 0: `Blanker/Blankers/Clock`, `Blanker/Blankers/Moire`, `Blanker/Blankers/Text`, `c/XIcon`
- exit 1-20: `ADoc/AutoConvert`
- other exit code: `ADoc/reqtools.library13`, `ADoc/reqtools.library20`, `KillAGA/KillAGA`

## Disk 877

- window open: `c/MuchMore`, `Lyapunovia/Lyapunovia V1.5 68000`, `Lyapunovia/Lyapunovia V1.5 68020+`, `Lyapunovia/Lyapunovia V1.5 FPU`, `Lyapunovia/ReqTools/Prefs/ReqTools`

## Disk 878

- window open: `bBaseIII/bBaseIII`, `bBaseIII/Convert`, `c/MuchMore`, `Scypmon/Scypmon1.7`
- exit 0: `c/XIcon`, `DrChip/ccb/ccb`, `DrChip/hdrtag/hdrtag`, `DrChip/toproto/toproto`
- cpu exception: `DrChip/flist/flist`

## Disk 879

- window open: `c/MuchMore`, `DiskTest/DT`, `Watcher/WatcherPrefs`
- exit 0: `Find/find`
- exit 1-20: `Watcher/Tools/BumpRev`, `Watcher/Watcher`

## Disk 880

- window open: `c/MuchMore`, `SnapWindow/SnapWindow`
- exit 0: `c/XIcon`
- exit 1-20: `Oberon/lhunarc`

## Disk 882

- window open: `c/MuchMore`, `GALer/GALer_deutsch/GALer`, `GALer/GALer_deutsch/GALerTest`, `GALer/GALer_english/GALer`, `GALer/GALer_english/GALerTest`, `Solit/Solit`
- other exit code: `Solit/fonts/card/15`

## Disk 883

- window open: `c/MuchMore`
- exit 0: `c/quicksort`
- exit 1-20: `c/LhA`, `c/Sound`

## Disk 885

- window open: `c/MuchMore`
- exit 0: `False/false_ip`, `KCommodity/Installer`, `KCommodity/PrefsConvert/PrefsConvert`
- exit 1-20: `False/false`, `KCommodity/c/LhA`, `KCommodity/RCS2HST/rcs2hst`
- other exit code: `KCommodity/Locale/languages/suomi.language`

## Disk 886

- window open: `c/MuchMore`, `c/PPShow`, `GoalKeeper/Goalkeeper`, `Pyramid/English/Pyramid2.0`, `Pyramid/Francais/Pyramid2.0`, `TrackEd/TrackEd`
- exit 0: `PatchLibrary/CPUClr`, `PatchLibrary/CPUClrTEST`, `TextPort/Reformat`, `TextPort/StripCR`, `TextPort/StripHR`
- running without a window: `PatchLibrary/ShowNeededFiles`
- exit 1-20: `TextPort/AddCR`

## Disk 887

- window open: `ARTM/ARTM`, `c/MuchMore`, `FHSpread/FHS`, `JACOsub/JACOsub`, `SegTextMaster/SegTextMaster`
- exit 0: `FHSpread/FHHC`, `JACOsub/fonts/JACOsub/29.4C`, `JACOsub/fonts/JACOsub/36.4C`, `JACOsub/jconvert`, `MakeLink/makelink`, `NBuff/NBuffDemo`, `NBuff/NBuffDemo_fast`, `SegTextMaster/Examples/example`, `ThrowMouse/throwmouse`, `X10Commander/X10 COMMANDER`
- other exit code: `JACOsub/fonts/JACOsub/24e`

## Disk 888

- window open: `c/MuchMore`, `MainActor/MainActor`
- exit 0: `CFN/cfn_newshell`
- running without a window: `CFN/cfn`, `SwitchWindow/SwitchWindow`
- exit 1-20: `NewList/Misc/DeleteLink`, `NewList/Misc/MakeLink`, `NewList/NewList8`, `NewList/Newlist8.030`
- other exit code: `MainActor/Anim_Loaders/IFF-Anim5`, `MainActor/Anim_Loaders/IFF-Anim7_16`, `MainActor/Anim_Loaders/IFF-Anim7_32`, `MainActor/Anim_Loaders/IFF-AnimBrush`, `MainActor/Anim_Savers/IFF-Anim5`, `MainActor/Anim_Savers/IFF-Anim7_16`, `MainActor/Anim_Savers/IFF-Anim7_32`, `MainActor/Pic_Loaders/IFF`, `MainActor/Pic_Savers/ICON`, `MainActor/Pic_Savers/IFF`, `NewList/Misc/SetCon`

## Disk 889

- window open: `c/MuchMore`, `DiskCat/DiskCat`, `DxConverter/DeluxeConverter`
- exit 0: `Csh/csh`
- exit 1-20: `Csh/amigaguide/AmigaGuide`, `SCSIUtil/SCSIutil`

## Disk 890

- window open: `c/MuchMore`, `DiskMate/DiskMate`, `FileRexx/FileRexx`, `LogicShop/LogicShop`, `OnTheBall/otb`, `SltChr/SltChr`
- exit 0: `DropBox/DropBox`, `OnTheBall/NagToOTB`, `OnTheBall/runback`

## Disk 892

- window open: `c/MuchMore`, `DviHp/DviHp`, `Look/LookV1.9`, `MouseAideDEMO/MouseAideDEMO`, `TeXPrt/TeXPrt`
- exit 0: `DviHp/HP_LJ_DviHp`, `Gemini10X/Gemini-10X`, `Indent/indent`

## Disk 894

- window open: `AntiRascism/AntiRaBB/AntiRaBB`, `c/MuchMore`, `CDTV-Player/cdtv-player`, `LazyBench/LazyBench1.3`, `LazyBench/LazyBench2.0`
- exit 0: `c/XIcon`, `Resize/resize`
- cpu exception: `GreekFont/Devs/Keyboards/greek`

## Disk 897

- window open: `c/MuchMore`
- exit 0: `c/XIcon`, `VerCheck/VerCheck`
- running without a window: `PrtSc/PrtSc`
- exit 1-20: `EPP/bin/EPP`

## Disk 898

- window open: `c/MuchMore`, `NarTest/NarTest`
- running without a window: `AniMan/AniMan52`, `VCLI/VCLI70`

## Disk 900

- window open: `c/MuchMore`, `Columns/Columns`, `Columns/CTED`
- exit 0: `c/XIcon`, `Touch/touch`
- running without a window: `Popper/Popper`, `Robouldix/Robouldix`
- exit 1-20: `Columns/Convert`, `Popper/CutImage`

## Disk 901

- window open: `AmigaBase/AmigaBase`, `c/MuchMore`
- exit 0: `AmigaBase/Installer`

## Disk 902

- window open: `c/MuchMore`, `Less/Less`, `SltChr/SltChr`, `VirusZ/VirusZ`, `VirusZ/VZBE`
- exit 0: `Error/error`
- exit 1-20: `VirusZ/DLD/DLD`
- other exit code: `VirusZ/Libs/reqtools.library.13`, `VirusZ/Libs/reqtools.library.20`

## Disk 903

- window open: `ArmyMiner/ArmyMiner`, `c/MuchMore`, `MICE/MICE`, `QDisk/QDisk`, `SuperDuper/SD`, `TaskE/TaskE`, `Viewtek/MakeAnim7`, `Viewtek/VT`
- exit 0: `SuperDuper/SDBootInstall`, `SuperDuper/SetTDDelay`, `SuperDuper/ToggleClick`

## Disk 904

- window open: `c/MuchMore`
- exit 0: `ATS/ats`, `c/XIcon`
- running without a window: `CxPak/Commodities/AutoClick`, `CxPak/Commodities/WClose`, `CxPak/Commodities/WCycle`, `CxPak/Commodities/WDrag`, `CxPak/Commodities/WSize`, `IdleLED/IDLE_LED`
- exit 1-20: `c/LHa`, `Fill/cf`, `Fill/Fill`

## Disk 905

- window open: `c/MuchMore`, `TWC/TWC`
- exit 0: `DTree/DTree`, `DTree/fonts/IBM/8`, `Eval/Eval`
- exit 1-20: `Action/Action`, `MultiUser/C/LimitDOSSetProtection`, `MultiUser/C/Login`, `MultiUser/C/Logout`, `MultiUser/C/MakeKeyfiles`, `MultiUser/C/MList`, `MultiUser/C/MProtect`, `MultiUser/C/Passwd`, `MultiUser/C/SetDefProtect`, `MultiUser/C/SetOwner`, `MultiUser/C/SetOwner37`, `MultiUser/C/Tasks`, `MultiUser/C/UserInfo`, `MultiUser/Patch/Patch`
- other exit code: `NullModem/nullmodem.device`

## Disk 907

- window open: `AmiQWK/AmiQWK_II`, `c/MuchMore`, `VideoTitler/VideoTitler`
- exit 0: `c/XIcon`, `DD/DD`, `VideoTitler/fonts/CHISEL SERIF/84.8C`, `VideoTitler/fonts/PenPal/18`, `ZGif/ZGif`, `ZGif/ZGif00`
- exit 1-20: `CyberPager/bin/DialIXO`, `CyberPager/bin/SpoolPage`, `CyberPager/rexx/mwm/watch`
- other exit code: `VideoTitler/fonts/helvetica/18`, `VideoTitler/fonts/helvetica/24`, `VideoTitler/fonts/ruby/12`, `VideoTitler/fonts/ruby/15`

## Disk 908

- window open: `c/MuchMore`, `GoldED1/data/main/GoldED/ED`, `GoldED1/data/main/GoldED/GoldED`, `HFK/HFK`
- exit 0: `MegaView/MegaView`
- exit 1-20: `DviDvi/dvidvi`
- other exit code: `GoldED1/data/fonts/GoldEd/10`

## Disk 911

- window open: `C/MuchMore`, `GADLAYOUT/Test`, `GADOUTLINE/EXAMPLES/example1`, `GADOUTLINE/EXAMPLES/example2`, `GADOUTLINE/EXAMPLES/example3`, `PSM/AboutGadOutline`, `PSM/PSM`
- exit 0: `C/XIcon`, `GADOUTLINE/AboutGadOutline`, `GADOUTLINE/EXAMPLES/Debug`

## Disk 912

- window open: `C/MuchMore`, `UUXT/UUxT-GUI`, `YAK/Convert`, `YAK/Yak`
- exit 0: `ENFORCER/Enforcer`, `ENFORCER/LawBreaker`, `ENFORCER/Move4K`, `ENFORCER/SegTracker`, `TASK/Task`
- exit 1-20: `ENFORCER/FindHit`, `UUARC/UUArc`, `UUXT/UUxT`

## Disk 914

- window open: `C/MuchMore`, `MAINACTOR/MainActor`, `MAINACTOR/MainView`
- exit 0: `C/XIcon`
- other exit code: `MAINACTOR/ANIM_LOADERS/IFF-Anim5`, `MAINACTOR/ANIM_LOADERS/IFF-Anim7_16`, `MAINACTOR/ANIM_LOADERS/IFF-Anim7_32`, `MAINACTOR/ANIM_LOADERS/IFF-Anim8_16`, `MAINACTOR/ANIM_LOADERS/IFF-Anim8_32`, `MAINACTOR/ANIM_LOADERS/IFF-AnimBrush`, `MAINACTOR/ANIM_LOADERS/Universal`, `MAINACTOR/ANIM_LOADERS/Universal_PicassoII`, `MAINACTOR/ANIM_SAVERS/IFF-Anim5`, `MAINACTOR/ANIM_SAVERS/IFF-Anim7_16`, `MAINACTOR/ANIM_SAVERS/IFF-Anim7_32`, `MAINACTOR/ANIM_SAVERS/IFF-Anim8_16`, `MAINACTOR/ANIM_SAVERS/IFF-Anim8_32`, `MAINACTOR/PIC_LOADERS/IFF`, `MAINACTOR/PIC_LOADERS/PCX`, `MAINACTOR/PIC_LOADERS/SFCP_PicassoII`, `MAINACTOR/PIC_LOADERS/Universal`, `MAINACTOR/PIC_LOADERS/Universal_PicassoII`, `MAINACTOR/PIC_LOADERS/Workbench-Icon`, `MAINACTOR/PIC_SAVERS/IFF`, `MAINACTOR/PIC_SAVERS/SFCP_PicassoII`, `MAINACTOR/PIC_SAVERS/Workbench-Icon`

## Disk 915

- window open: `BLITZ2DEMO/blitz2`, `BLITZ2DEMO/ted`, `C/MuchMore`, `SCREENSELECT/ScreenSelectPrefs`
- exit 0: `C/XIcon`, `SCREENSELECT/STICKYSELECT/StickySelect`
- running without a window: `SCREENSELECT/ScreenSelect`
- exit 1-20: `STATRAM/KillSD0`
- other exit code: `STATRAM/static.device`

## Disk 917

- window open: `AUSH/NewAUSH`, `C/MuchMore`, `MANDELMANIA/Mandelmania 4.1`, `PHONEBILL/Phonebill`, `VTIMER/VTimer`
- exit 0: `AUSH/AUSH`, `PICALDEMO/FONTS/CALENDAR/18`, `PICALDEMO/PiCalDemo`, `VTIMER/FONTS/MYDIGITAL/41`
- other exit code: `PICALDEMO/FONTS/CALENDAR/15`

## Disk 919

- window open: `C/MuchMore`, `LOOK/LookV2.0`, `QUICKFILE/QFDefine`, `QUICKFILE/QuickFile`
- exit 0: `BBBF/BOOTVIRLIB/CheckDrive`, `BBBF/BOOTVIRLIB/ListKnown`, `BBBF/FILEVIRLIB/DetQuick2.04`, `BBBF/FILEVIRLIB/ShowVList`, `BBBF/FILEVIRLIB/TestAFile`, `BBBF/UNPACKLIB/C/Unpacker`, `BBBF/UNPACKLIB/SOURCES/Example1`, `BBBF/UNPACKLIB/SOURCES/Example2`, `QDIR/qdir`, `TXTCVT/txtcvt`
- exit 1-20: `TOUCH/Touch`

## Disk 920

- window open: `C/MuchMore`, `PCRESTORE/PcRestore000`, `PCRESTORE/PcRestore020`, `PCRESTORE/PcRestore030`, `TYPESMITHDEMO/TypeSmith_Demo`
- exit 0: `BBSGUARD/BBSGuard`
- exit 1-20: `BIGANIM/BigAnim`

## Disk 922

- window open: `C/MuchMore`, `DESIGNERDEMO/ALLKINDSDEMO/AllKindsDemo`, `DESIGNERDEMO/BUTTONDEMO/ButtonDemo`, `DESIGNERDEMO/Designer`, `DESIGNERDEMO/KEYDEMO/KeyDemo`, `DESIGNERDEMO/MENUDEMO/MenuDemo`, `DESIGNERDEMO/TOGGLEDEMO/ToggleDemo`
- exit 0: `DESIGNERDEMO/CProducer`, `DESIGNERDEMO/PasProducer`
- running without a window: `WBSEARCH/WBSearch`

## Disk 923

- window open: `BBASEIII/bBaseIII`, `BBASEIII/Convert`, `C/MuchMore`, `CRYPTOKING/CK`, `OBERONPREFS/OberonPrefs`
- exit 0: `MAGICPUBNAME/MagicPubName`, `RAWINSERT/RawInsert`, `SETENV39/SetEnv`
- exit 1-20: `MAGICCLIP/MagicClip`

## Disk 924

- window open: `C/MuchMore`, `EDWORDPRO/EdWordPro`, `HD_FREQUENCY/HD_Frequency`, `HD_FREQUENCY/HD_Frequency1mb`, `P-COMPRESS2/P-Compress2`, `P-READER/P-Reader`, `S-OMNI/S-Omni`, `S-OMNI/script.se`, `WB-VERSION/WB-Version`
- exit 0: `EDWORDPRO/XIcon`, `S-EXEC/S-Exec`, `S-OMNI/REXXcomd.se`, `S_ANIM5/S_Anim5`

## Disk 928

- window open: `ANNOTATE/Ann`, `C/MuchMore`, `DEFPUBSCREEN/DefPubScreen`, `MISERPRINT/MiserPrint`, `PRIMAN/PriMan`, `TEXFORMAT/NON-MUI/TeXFormat`
- exit 0: `C/XIcon`, `TEXFORMAT/MUI/Debug`, `TEXFORMAT/NON-MUI/Debug`
- running without a window: `ADDTOOLS/AddTools`
- exit 1-20: `TEXFORMAT/TEXPRT/TeXPrt.68000`
- other exit code: `MRCHOICE/MultiRequestChoice`, `TEXFORMAT/MUI/TeXFormat`

## Disk 929

- window open: `C/MuchMore`, `MEGAD/MDDisk`, `MEGAD/MDPalette`, `WBVWM/WBvwm`
- exit 0: `MEGAD/MDPrefs`, `MEGAD/MegaD`

## Disk 930

- window open: `C/MuchMore`, `QUADRACOMP/QuadraComposer`, `RCON/PREFS/RCON-Prefs`
- exit 0: `C/XIcon`, `RCON/L/RCON-Server`
- exit 1-20: `C/lha`
- other exit code: `FONTS/TERMINAL/13`, `FONTS/TERMINAL/13b`, `FONTS/TERMINAL/14`, `FONTS/TERMINAL/14b`, `FONTS/TERMINAL/15`, `FONTS/TERMINAL/15b`, `FONTS/TERMINAL_2/20`, `QUADRACOMP/FONTS/QC/6`, `QUADRACOMP/FONTS/QC/8`

## Disk 932

- window open: `C/MuchMore`, `DYNAMICSKIES/DynamicSkiesDP`, `STACKMON/StackMon`
- exit 0: `DYNAMICSKIES/DOCS/ppmore`, `DYNAMICSKIES/FONTS/GREEK/10`
- running without a window: `FLEUCH/fleuch`
- other exit code: `DYNAMICSKIES/FONTS/COURIER/11`, `DYNAMICSKIES/FONTS/COURIER/13`, `DYNAMICSKIES/FONTS/COURIER/15`, `DYNAMICSKIES/FONTS/COURIER/18`, `DYNAMICSKIES/FONTS/TIMES/11`, `DYNAMICSKIES/FONTS/TIMES/18`

## Disk 935

- window open: `C/MuchMore`, `CLIPWINDOW/ClipWindow`, `LAZYBENCH/LazyBench`, `MUCHMORE/MuchMore`, `VIRUSCHECKER/Virus_Checker`
- running without a window: `CLIPWINDOW/CONPASTE/ConPaste`
- exit 1-20: `AMICDROM/cdcontrol`, `AMICDROM/cdrom`, `AMICDROM/cdrom-handler`

## Disk 936

- window open: `BASECONVERT/BaseConvertor`, `C/MuchMore`, `TKED/C/MuchMore`, `TKED/CONVERT_CONFIGURATION/Convert`, `TKED/CONVERT_CONFIGURATION/ConvertMacros`, `TKED/Install`, `TKED/TKEd`
- exit 0: `SPOOLER/Spooler`, `TKED/C/StartScript`
- exit 1-20: `TKED/C/LhA`
- other exit code: `TKED/FONTS/TKED/11`, `TKED/FONTS/TKED/12`, `TKED/FONTS/TKED/13`, `TKED/FONTS/TKED/16`, `TKED/FONTS/TKED/8`

## Disk 937

- window open: `C/MuchMore`
- exit 0: `C/IView`
- running without a window: `64DOOR/64Door`, `GALACTOID/Galactoid`, `KINGCON/HANDLER/KingCON-handler`, `KINGCON/HANDLER/KingCON-handler.020`, `KNIT/Knit`, `MEGASQUAD/Megasquad`, `WHEREK/whereK_3`

## Disk 938

- window open: `ANGIE/Angie`, `C/MuchMore`, `DPU/DPU`, `FILTERS/filters`, `MN3A/MN3A`, `PICCON/PicCon`
- running without a window: `APPISIZER/AppISizer`
- exit 1-20: `TURBOLEUSCH/TurboLeuschner`

## Disk 941

- window open: `C/MuchMore`, `CARDZ/CardZ`, `MINE/Mine.deutsch`, `MINE/Mine.english`, `SOUNDEFFECT/SOUNDEffect`, `SOUNDEFFECT/WORKSHOP/longplay`, `YAMFG/YAMFG`
- exit 1-20: `FLIPPREFS/FPrefs`
- other exit code: `GUIDE2DOC/guide2doc`

## Disk 943

- window open: `C/MuchMore`, `CLOCK/Clock`, `IRMASTER/IR-Editor`, `JISTOJI/JIStoJi`, `MCMASTER/MCMaster`, `WBFLASH/ENGLISH/WBflash1.12`, `WBFLASH/SVENSKA/WBflash1.12`
- exit 0: `C/XIcon`, `CLOCK/C/Sam`, `MKFONT/Mkfont`
- exit 1-20: `CLOCK/C/ERunBack`, `IRMASTER/IR-Runner`

## Disk 944

- window open: `ANGUSTITLER/AngusTitler`, `AREGRESS/ARegress`, `C/MuchMore`, `LHF/Lhf`, `LHF/LhfEd`, `PARCHEESE/Parcheese`, `PARCHEESE/Parcheese(spanish)`, `PHONEDIR/Phonedirectory`
- exit 0: `C/XIcon`
- exit 1-20: `BLOCKED/BlockEd`

## Disk 946

- window open: `AMIQWK/AmiQWK`, `C/MuchMore`, `PRIMAN/PriMan`, `YASS/Yass`
- exit 0: `DMON/DMon`
- exit 1-20: `FD2PRAGMA/fd2pragma`, `TRASHICON/TrashIcon`

## Disk 948

- window open: `C/MuchMore`, `SNOOPY/SNOOPY/snoopy`, `SNOOPY/SNOOPY/SUPPORT/buildwatch`, `VIRUSZII/VirusZ`
- exit 0: `ADIS/Adis`, `C/XIcon`, `SNOOPY/INI/EXAMPLES/config`, `SNOOPY/INI/EXAMPLES/example`, `SNOOPY/INI/EXAMPLES/test`
- exit 1-20: `SNOOPY/INI/EXAMPLES/dbase`, `SNOOPY/SNOOPY/SUPPORT/tasklist`

## Disk 951

- window open: `c/MuchMore`
- exit 0: `IconMiser/IconMiser`, `MaxonMAGIC/MaxonMAGIC_Demo`, `MaxonMAGIC/MaxonMAGIC_Demo_Eng`, `MaxonMAGIC/MM_Effekte/CrazyWorms.mod`, `MaxonMAGIC/MM_Effekte/Eyes.mod`, `MaxonMAGIC/MM_Effekte/WB_Joke.mod`

## Disk 953

- window open: `ByteFilter/ByteFilter`, `c/MuchMore`, `EasyCatalog/EasyCatalog`, `ISAM/ISAM`, `ISAM/ISAMShutDown`
- exit 0: `AmigaToNTSC/AmigaToDoubleNTSC`, `AmigaToNTSC/AmigaToDoublePAL`, `AmigaToNTSC/AmigaToNTSC`, `AmigaToNTSC/AmigaToPAL`
- running without a window: `AppCon/AppCon`
- exit 1-20: `ISAM/c/CreateISAMFile`, `ISAM/c/DeleteISAMFile`, `ISAM/c/ISAMFileReport`, `ISAM/c/ISAMPresent`, `ISAM/c/ISAMWhy`, `ISAM/c/ReIndexISAMFile`, `ISAM/c/ReportISAMStatus`, `ISAM/c/SeqToISAM`, `ISAM/examples/Books`, `ISAM/examples/offsetof`, `ISAM/examples/test`

## Disk 954

- window open: `c/MuchMore`, `SCAN8800/SCAN8800`, `SCAN8800/SCAN8800_T`
- exit 0: `MFT/MFT`
- running without a window: `SCAN8800/Example_in_C/scan8800_1`, `SCAN8800/Example_in_C/scan8800_2`

## Disk 955

- window open: `c/MuchMore`, `DlxGalaga/GALAGA`, `MuroloUtil/FMBadFmt`, `MuroloUtil/SerTest`
- exit 0: `DlxGalaga/Add44K`, `DlxGalaga/SMore`, `MuroloUtil/Button`, `MuroloUtil/C64Saver`, `MuroloUtil/Calendar`, `MuroloUtil/CarLost`, `MuroloUtil/Switch`
- running without a window: `MuroloUtil/Kickmaker`, `PFS/l/ProfFileSystem`, `PFS/l/ProfFileSystem68020+`
- exit 1-20: `MuroloUtil/CDplayer`

## Disk 956

- window open: `c/MuchMore`, `DDBase/database/ddbase`, `FMsynth/fmsynth`
- exit 0: `DDBase/CopyDDbase`, `FMsynth/FMconvert/FMconvert`
- exit 1-20: `SetDefMon/SetDefMon`

## Disk 957

- window open: `c/MuchMore`, `VChess/VChess`
- exit 0: `c/XIcon`, `PARex/PARex/PARexD`, `PARex/PARex/PARexE`, `PARex/PARex/PARexF`, `PARex/PARex/PARexN`, `PARex/PARex/WildPARexD`, `PARex/PARex/WildPARexE`, `PARex/PARex/WildPARexF`, `PARex/PARex/WildPARexN`, `PARex/Return`

## Disk 958

- window open: `c/MuchMore`, `TestMaker/TM.1meg`, `TestMaker/TM.2meg`, `TestMaker/TM.512k`
- exit 0: `c/XIcon`, `Fed-CASE/code`, `Fed-CASE/fdc_demo`
- running without a window: `Alert/Alert`

## Disk 960

- window open: `c/MuchMore`, `Imperial/English/Imperial`, `Imperial/Francais/Imperial`, `Minesweeper/Minesweeper`, `PowerPlayer/PowerPlayer`
- exit 0: `PowerPlayer/PMC`

## Disk 962

- window open: `c/MuchMore`, `MuchMore/MuchMore`, `ToolAlias/ToolAlias`
- exit 0: `EnvTool/EnvTool`, `EZAsm/EZAsm`, `EZAsm/Mk`
- exit 1-20: `EZAsm/A68k`, `Touch/Touch`
- other exit code: `EZAsm/Blink`

## Disk 963

- window open: `BootPic/Prefs/BootPicPref`, `BootPic/WBStartup/BootPic`, `c/MuchMore`, `CodeCracker/Codecracker`
- running without a window: `SIOD/SIOD/siod`
- exit 1-20: `Split!/Split!`

## Disk 964

- window open: `Angie/Angie`, `c/MuchMore`
- exit 0: `Angie/MagicPubName`, `Angie/RawInsert`, `Angie/SetActiveWin`, `NewDate/NewDate`, `NewDate/NewDate_EDFN`, `NewDate/NewDate_INT`
- exit 1-20: `RIVer/RIVer`, `Stocks/Stocks`

## Disk 965

- window open: `c/MuchMore`
- exit 0: `c/XIcon`, `CDPlay/CDPlay`
- exit 1-20: `c/lha`

## Disk 967

- window open: `c/MuchMore`
- exit 0: `IconTrace/IT`

## Disk 968

- window open: `c/MuchMore`, `PowerSnap/PowerSnap`
- exit 0: `DiskInfo/DiskInfo`, `DiskInfo/DiskInfo36`, `JustLook/Examples/AmigaShell.jl`, `JustLook/Examples/GoOverIcon.jl`, `JustLook/Examples/MasterMind.jl`, `JustLook/Examples/MoveMouse.jl`, `JustLook/Examples/WBExecute.jl`
- other exit code: `PowerSnap/PowerSnap-handler`

## Disk 969

- window open: `c/MuchMore`, `LazyBench/LazyBench`, `SysInfo/SysInfo`
- exit 0: `DOSTrace/DT`

## Disk 970

- window open: `ADM/AddressMaster`, `ADM/Docs/Muchmore`, `ADM/Konvertierung/AdressUmwandler`, `c/MuchMore`, `NoNTSC/nontsc`
- exit 1-20: `UUCode/uudecode`, `UUCode/uudecode030`, `UUCode/uuencode`, `UUCode/uuencode030`

## Disk 971

- window open: `c/MuchMore`, `QDisk/QDisk`, `Yak/Convert`
- exit 0: `DiskInfo/DiskInfo`, `DiskInfo/DiskInfo36`
- running without a window: `Yak/Yak`

## Disk 972

- window open: `c/MuchMore`, `QuickFile/QFDefine`, `QuickFile/QuickFile`, `RCON/l/RCON-Server`, `RCON/Prefs/RCON-Prefs`
- exit 1-20: `RCON/c/Setkey`

## Disk 978

- window open: `c/MuchMore`, `MiserPrint/MiserPrint`
- exit 0: `MouseClock/SetMClock`, `NewEdit/Source/debug`
- running without a window: `NewEdit/NewEdit`
- exit 1-20: `Man/Man`
- other exit code: `MakeCat/MakeCat`, `MakeCat/UnMakeCat`

## Disk 979

- window open: `c/MuchMore`, `KeysPlease/KeysPlease`, `SnoopLibs/SnoopLibs_v0.9`, `StartWindow/C/MuchMore`, `StartWindow/StartWindow`, `StartWindow/StartWindowD`, `StartWindow/StartWindowE`, `SuperDuper/SD`
- exit 0: `MouseAideDEMO/MouseAideDEMO`, `QMouse/QMouse`, `SnoopLibs/fd2sl/fd2sl`, `StartWindow/C/DuMagstMich`, `StartWindow/C/YouLikeMe`, `SuperDuper/SDBootInstall`, `SuperDuper/SetTDDelay`, `SuperDuper/ToggleClick`

## Disk 982

- window open: `Bin2Hunk/Bin2Hunk`, `c/MuchMore`, `JoyRide/joy_tst`
- running without a window: `JoyRide/JoyRide`

## Disk 983

- window open: `c/MuchMore`, `FastJPEG/FJPEG_AGA`, `FastJPEG/FJPEG_ECS`, `Harridan/Harridan v1.0`, `Yass/Yass`
- running without a window: `TitleClock/TitleClock`
- exit 1-20: `CapsLockExt/CapsLockExtender`

## Disk 984

- window open: `c/MuchMore`, `ForceIcon/Prefs/ForceIcon`, `Imploder/Imploder/Imploder`, `WindowDaemon/WindowDaemon`
- exit 0: `Imploder/DImp/DImp`, `Imploder/FInf/FInf`, `Imploder/Imploder/Tools/Deplode`, `Imploder/Imploder/Tools/FImp`
- running without a window: `ForceIcon/WBStartUp/ForceIcon`, `IconToClip/IconToClip`, `TWA/TWA`
- other exit code: `AGIndex/AGIndex`, `Imploder/Imploder/Tools/ExpLoad`

## Disk 987

- window open: `c/MuchMore`, `Calc/calc`, `LhSFX/LHsfx`, `LoanCalc/LoanCalc`, `LoanCalc/MuchMore/MuchMore`
- exit 0: `History/History`, `MCalc/MCalc`

## Disk 988

- window open: `c/MuchMore`, `DQua/DQua`
- exit 0: `MemClear/MemClear`

## Disk 990

- window open: `BootWriter/BootWriter`, `c/MuchMore`
- exit 0: `BootWriter/BBBF/ListKnown`
- exit 1-20: `SCSIUtil/SCSIUtil`, `Stocks/Stocks`
- other exit code: `BootWriter/Libs/reqtools.library.13`, `BootWriter/Libs/reqtools.library.20`

## Disk 991

- window open: `c/MuchMore`, `CopColEd/CopColEd`, `Iconian/Iconian`, `MMBCommodity/MMBCommodity`
- exit 0: `Iconian/ShoveColors`, `SmartCache/SmartCache`
- running without a window: `PrtSc/PrtSc`
- exit 1-20: `ASwarmII/ASwarm`

## Disk 993

- window open: `c/MuchMore`, `Fleuch/Fleuch`, `IRMaster/IR-Editor`, `IRMaster/IR-Runner`, `IRMaster/Kick13/IR-Editor13`
- exit 0: `c/XIcon`
- exit 1-20: `IRMaster/Kick13/IR-Runner13`, `MUIFFR/MUIFidoFileRequest`
- other exit code: `Fleuch/Fonts/fleuch/12`, `MUIFFR/Fonts/IBM/11`, `MUIFFR/Fonts/IBM/8`

## Disk 994

- window open: `c/MuchMore`, `JukeBox/jukebox`, `TheGuru/Guru2.3`, `TheGuru/Guru2.3c`, `ToolType/ToolType`
- exit 0: `JukeBox/ansi.player`, `JukeBox/oldtoshi.player`
- running without a window: `AddPower/AddPower`, `TheGuru/SimErr`

## Disk 995

- window open: `BrowserII/BD`, `BrowserII/BrowserII`, `c/MuchMore`, `ParM/ParM`, `ParM/SetMouse`
- exit 0: `c/XIcon`, `WhatIs/AskReparse`, `WhatIs/c/AddIcon`, `WhatIs/c/For`
- exit 1-20: `WhatIs/c/BaseName`, `WhatIs/c/TackOn`, `WhatIs/c/tiny_For`, `WhatIs/c/VolName`, `WhatIs/c/WBInfo`, `WhatIs/c/WBRun`

## Disk 997

- window open: `c/MuchMore`, `MTool/MI`, `MTool/MTool`, `MTool/Prefs/MTool`
- other exit code: `MTool/Fonts/DatMon/8`, `MTool/Fonts/Fineline/11`, `MTool/Fonts/Fineline/8`

## Disk 999

- window open: `ADAM/ADAM_V3_1400`, `ADAM/ADAM_V3_600`, `c/MuchMore`, `HQMM/HQMM`
- exit 1-20: `ASplit/Asplit2`
- other exit code: `HQMM/fonts/heroquest/17`

## Disk 1000

- window open: `c/MuchMore`, `PolyFit/PolyFit`
- exit 0: `Enforcer/Enforcer`, `Enforcer/LawBreaker`, `Enforcer/Move4K`, `Enforcer/RebootOff`, `Enforcer/SegTracker`
- running without a window: `BTNtape/btn-handler`, `BTNtape/tapemon`
- exit 1-20: `Enforcer/FindHit`
