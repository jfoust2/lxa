# lxa
**Linux Amiga Emulation Layer**

lxa runs AmigaOS executables natively on Windows, macOS and Linux, similar to how WINE runs Windows programs. It combines a 68000 CPU emulator with AmigaOS library implementations, bridging system calls to the host operating system's I/O and filesystem operations.

The original long-term goal for lxa was to become a **viable development platform for Amiga software on Linux** — enabling Amiga developers to write, test, and run productivity applications and IDEs directly on commodity hardware (Linux PC, Raspberry Pi) without needing real Amiga hardware. RTG (Retargetable Graphics) via Picasso96 is the primary display strategy, targeting full true-color screens at arbitrary resolutions.

In this branch, the goal is WINE-like execution of Amiga executables under Windows and macOS. Since version 0.15 it also builds and runs natively on Windows (MinGW-w64) and since 0.16 on macOS; see [Building](doc/building.md) and, for what has been run on it, [Known-Good Programs](doc/known-good.md). 

## Features

- ✨ **Direct execution** of Amiga programs on Linux
- 🖥️ **Interactive Shell** with scripting support
- 📁 **Virtual filesystem** with case-insensitive path resolution
- 🔄 **Preemptive multitasking** with signals and message passing
- 🛠️ **Command-line tools** (DIR, TYPE, COPY, DELETE, etc.)
- ⚙️ **Flexible configuration** via INI files and environment variables

## Quick Start

### Installation

```bash
# Build and install
./build.sh
make -C build install

# Run the Amiga Shell
usr/bin/lxa
```

On first run, lxa automatically creates `~/.lxa/` with system files.

### Running Programs

```bash
# Run the interactive Shell
usr/bin/lxa

# Execute an Amiga program
usr/bin/lxa path/to/program

# Run with a script
usr/bin/lxa SYS:System/Shell myscript.txt
```

### Example Session

```bash
$ usr/bin/lxa
lxa Shell v1.0
1.SYS:> dir
S/          C/          Libs/       Devs/       T/

1.SYS:> type SYS:S/Startup-Sequence
; Startup script
echo "Welcome to lxa!"

1.SYS:> quit
```

## Building from Source

### Prerequisites

- CMake 3.16+
- GCC or Clang
- **m68k-amigaos-gcc** cross-compiler ([bebbo/amiga-gcc](https://codeberg.org/bebbo/amiga-gcc))

### Build Steps

```bash
./build.sh
make -C build install
```

See [doc/building.md](doc/building.md) for detailed build instructions.

## Configuration

### First Run

lxa automatically creates `~/.lxa/` on first run with:
- Default configuration file
- System directory structure (S/, C/, Libs/, Devs/)
- Startup script

### Custom Configuration

Create or edit `~/.lxa/config.ini`:

```ini
[system]
rom_path = /usr/share/lxa/lxa.rom

[drives]
SYS = ~/.lxa/System
Work = ~/amiga_projects
DH1 = /mnt/data/amiga

[floppies]
DF0 = ~/.lxa/floppy0

[display]
rootless_mode = true

[audio]
enabled = true

[assigns]
KP2 = /path/to/kickpascal2
LIBS = /path/to/kickpascal2/libs
```

See [doc/configuration.md](doc/configuration.md) for details.

### Running Applications from App-DB

The App-DB (`../lxa-apps/`) contains Amiga applications with environment manifests:

```bash
# List available apps
./tests/run_apps.py --list

# Run an app
./tests/run_apps.py kickpascal2

# Run with custom timeout
./tests/run_apps.py kickpascal2 --timeout 30

# Run all apps
./tests/run_apps.py --all
```

Each app has an `app.json` manifest defining its assigns, required libraries, and test configuration.

## Usage

```bash
lxa [options] [program]
```

### Common Options

- `-c <config>` - Specify configuration file
- `-r <rom>` - Specify ROM path
- `--assign <name=path>` - Replace or create an assign from the command line
- `--assign-add <name=path>` - Append a path to an existing multi-assign
- `-a <name=path>` - Legacy alias for `--assign`
- `-d` - Enable debug output
- `-v` - Verbose mode
- `--audio` / `--no-audio` - Play or mute host sound output
- `--ntsc` - The NTSC machine (60 Hz, 640x200 Workbench); PAL is the default
- `--fast-disk` - File operations take almost no emulated time (default: as long as on AmigaOS 3.1)
- `--classic` - The machine of 68000-era programs: fast RAM below 16 MB, no Zorro III RAM
- `--screen` / `--rootless` - Show whole Amiga screens, or each Amiga window as a host window

`rootless_mode = true` keeps the Workbench screen hidden and exposes application windows as separate host windows, which is the recommended default for app launches.

Sound: `[audio] enabled = false` (or `LXA_AUDIO=0`, or `--no-audio`) mutes lxa's host sound output; the emulated audio hardware keeps running, so programs behave the same. Precedence: command line > `config.ini` > `LXA_AUDIO` > default. The interactive `lxa` plays sound by default; liblxa (the test drivers, `pylxa` and the RDD twin/mass runners) is silent unless `LXA_AUDIO=1` or `[audio] enabled = true`.

Examples:

```bash
lxa --assign APPS=../lxa-apps --assign Cluster=/path/to/Cluster APPS:Cluster2/bin/Cluster2/Editor
lxa --assign LIBS=/path/to/base/libs --assign-add LIBS=/path/to/override/libs SYS:System/Shell
```

### Examples

```bash
# Interactive Shell
lxa

# Run a program
lxa myprogram

# Custom system root
lxa -s /path/to/amiga myprogram

# Debug mode
lxa -d -v myprogram
```

## Implemented Features

### AmigaOS Libraries

- **exec.library**: Memory management, multitasking, signals, messages
- **dos.library**: File I/O, locks, directories, processes, pattern matching (including `(a|b)` alternation), `SetFileSize`, `SetFileDate`, `ExAll`, `MakeLink`, `ReadLink`, `InternalLoadSeg`, `NewLoadSeg`, `RunCommand`, `GetSegListInfo`, CON:/RAW: handler, assign-backed `DeviceProc()`/`GetDeviceProc()` coverage
- **utility.library**: Tag lists, hooks, utility functions including direct regression coverage for tag-list cloning/filtering/mapping, pack/unpack helpers, named-object namespaces, date conversion helpers, 32-bit math helpers, `HookEntry`-driven hook dispatch, and unique ID generation
- **graphics.library**: BitMap, RastPort, drawing primitives (WritePixel, Draw, RectFill, ScrollRaster, AreaFill, pixel arrays), palette/pen matching coverage via `ObtainPen()`/`ObtainBestPenA()` regressions
- **intuition.library**: Screen/window management, IDCMP input (SIZEVERIFY, MENUVERIFY, REQSET/REQCLEAR, DELTAMOVE), gadgets, menus, EasyRequest, BOOPSI (icclass/modelclass/gadgetclass, ICA_TARGET/ICA_MAP inter-object communication)
- **gadtools.library**: GadTools gadgets (buttons, strings, checkboxes, cycles, sliders with rendered live level values, MX), menu layout helpers, and IDCMP/refresh wrapper coverage
- **asl.library**: File, font, and screen mode requesters, including public `AllocAslRequestTags()`/`AslRequestTags()` varargs entry-point coverage
- **locale.library**: Locale management, `.catalog` loading and lookup, character classification/case conversion, `StrConvert`/`StrnCmp`, FormatDate, FormatString, ParseDate
- **keymap.library**: Default-keymap queries/updates plus `MapRawKey()` / `MapANSI()` translation coverage, including dead-key and string-sequence handling
- **diskfont.library**: Font loading from `FONTS:` bitmap `.font` files, including proportional and multi-plane color bitmap fonts, covered `NewFontContents()` / `DisposeFontContents()` helpers and diskfont control-tag queries, plus Phase 88 outline-font wrappers (`E*Engine`, `OpenOutlineFont()` / `CloseOutlineFont()`), font-file write helpers, and built-in charset metadata queries
- **mathieeesingbas.library**: IEEE single-precision basic math (12 functions)
- **mathieeesingtrans.library**: IEEE single-precision transcendental math (17 functions)
- **mathieeedoubbas.library**: IEEE double-precision basic math (12 functions)
- **input.device**: Handler-chain management (`IND_ADDHANDLER` / `IND_REMHANDLER`), held-qualifier snapshots via `PeekQualifier()`, transient qualifier-bit preservation on injected events, repeat timing configuration, and direct event injection/dispatch coverage for `IND_WRITEEVENT` / `IND_ADDEVENT`
- **gameport.device**: Covered init/open/close/expunge lifetime semantics, controller-type and trigger query/set commands, `NSCMD_DEVICEQUERY`, pending `GPD_READEVENT` requests with `AbortIO()`, and hosted mouse-event delivery through the shared input stack
- **keyboard.device**: Covered `CMD_CLEAR`, `KBD_READEVENT`, `KBD_READMATRIX`, reset-handler registration/acknowledgement, per-open read queues, shared Intuition/raw-key event capture, and current key-matrix snapshots aligned with the hosted input stack
- **narrator.device**: Hosted speech-request validation with default V37 parameters, phoneme-stream write handling, generated mouth/word/syllable sync events for `CMD_READ`, and flush/reset coverage for translator-driven speech workflows
- **parallel.device**: Hosted shared/exclusive open semantics, `PDCMD_QUERY` / `PDCMD_SETPARAMS`, loopback-backed `CMD_READ` / `CMD_WRITE`, start/stop/flush/reset handling, pending-read abort coverage, and deferred-expunge lifetime tests
- **ramdrive.device**: Hosted in-memory `RAD:`-style block storage with `CMD_READ` / `CMD_WRITE` / `TD_FORMAT`, trackdisk-compatible geometry/status queries, ETD change-count validation, and `KillRAD()` / `KillRAD0()` coverage
- **scsi.device**: Hosted `HD_SCSICMD` support for core SCSI-direct commands (`INQUIRY`, `REQUEST SENSE`, `MODE SENSE(6)`, `READ CAPACITY`, `READ/WRITE` 6/10/12, and sync/cache no-ops), encoded unit validation, per-unit logical block storage, autosense/check-condition coverage, and deferred-expunge lifetime tests
- **console.device**: Terminal I/O with CSI escape sequences, keyboard input, `CONU_LIBRARY` access, and covered keymap command/query support
- **trackdisk.device**: Hosted `.adf`-backed sector I/O (`TD_READ` / `TD_WRITE` / `TD_FORMAT` / `TD_SEEK`, plus `ETD_*` variants and raw track `TD_RAWREAD` / `TD_RAWWRITE`) with geometry/status support, classic error handling, covered `TD_ADDCHANGEINT`/`TD_REMCHANGEINT` request lifetime semantics, and deferred-expunge plus abort coverage
- **rexxsyslib.library + ARexx**: rexxsyslib.library and rexxsupport.library (disk libraries), `SYS:System/RexxMast` and the `SYS:Rexxc` commands (`rx`, `hi`, `ts`/`te`, ...); the interpreter `SYS:System/ARexx` is Regina REXX (LGPL) with ARexx error numbers, built-ins, the Library List, function hosts, the clip list and host-port commands as on AmigaOS 3.1
- **audio.device**: Channel allocation, timed `CMD_WRITE` playback, `ADCMD_SETPREC` / `ADCMD_PERVOL` / `ADCMD_FINISH` / `ADCMD_WAITCYCLE`, and end-of-sample audio interrupt delivery

### System Commands

Built-in C: commands with full AmigaDOS template support:
- **DIR** - List directory contents
- **TYPE** - Display file contents
- **COPY** - Copy files and directories
- **DELETE** - Delete files and directories
- **MAKEDIR** - Create directories
- **RENAME** - Rename files
- **PROTECT** - Set file permissions
- **LIST** - Detailed directory listing
- **ASSIGN** - Manage drive assignments
- **And more...**

### Shell Features

- Interactive prompt with line editing
- Script execution (Execute API)
- Control flow: IF/ELSE/ENDIF, SKIP/LAB
- Built-in commands: ECHO, CD, PATH, PROMPT, ALIAS
- Argument parsing with ReadArgs

## Documentation

- **[Architecture](doc/architecture.md)** - Internal design and components
- **[Building](doc/building.md)** - Detailed build instructions
- **[Configuration](doc/configuration.md)** - Configuration guide
- **[Known-Good Programs](doc/known-good.md)** - Programs run on lxa, with the evidence for each
- **[Disk Images](doc/disk-images.md)** - Reading ADF and hard disk images with `lxa-image`
- **[Testing](doc/testing.md)** - Testing guide for developers
- **[Developer Guide](doc/developer-guide.md)** - Development workflow and standards
- **[AGENTS.md](AGENTS.md)** - AI agent development guidelines
- **[roadmap.md](roadmap.md)** - Project roadmap and status

## Current Status

**Version 0.17.34** (2027-01-01) - Sounds through datatypes.library, odd-length samples, raw mouse events.

- datatypes.library: `sound.datatype` and `8svx.datatype` load, play, save and copy IFF 8SVX sounds, plain or Fibonacci-packed, as on AmigaOS 3.1 (probes `datatypes/sound`, `soundplay`, `soundplay2`, `soundwin`: the same requests to audio.device in the same order). Workbench 3.1's MultiView shows a sound and plays it on a click. Different on purpose: the loudspeaker picture is lxa's own; streams (`SDTA_Continuous`) work as documented, where 3.1 starts with noise and never asks for the next buffer; a file with a sample rate of 0 loads, where 3.1 crashes. Animation classes and printing are still missing.
- audio.device: samples with an odd length play without their last byte; they were refused and stayed silent (probe `audio/length`).
- input: `IECLASS_RAWMOUSE` events move the pointer by their distance with or without `IEQUALIFIER_RELATIVEMOUSE`; without it the pointer jumped to a position (probe `intuition/rawmouse`).

**Version 0.17.33** (2027-01-01) - AmigaGuide: hypertext help, and the Help key in programs.

- `amigaguide.library` is complete: `OpenAmigaGuide()` and `OpenAmigaGuideAsync()` with window, menus, keys, messages and ARexx port, contexts, cross references (`LoadXRef()`), programs that supply pages themselves (`AddAmigaGuideHost()`), and the ARexx functions. It was 18 stubs. Probes `amigaguide/*`.
- `amigaguide.datatype`: layout, styles, links, buttons, `@wordwrap`/`@smartwrap`, tabs, embedded pictures and `@onopen`/`@onclose` scripts as on AmigaOS 3.1 (probes `datatypes/guide*`). Five real guides shown by Workbench 3.1's MultiView and by Commodore's AmigaGuide viewer are the same pixel for pixel except for the mouse pointer. Printing is still missing. Two differences on purpose: a link with `close` or `quit` closes the window (3.1 stops reacting), and a node without `@endnode` is accepted.
- intuition: gadget help and menu help (`HelpControl()`, `IDCMP_GADGETHELP`, `WA_HelpGroup`, `WA_MenuHelp`, `IDCMP_MENUHELP`) were never sent. Commodore's `aghelp` example opens the page for the gadget under the pointer as on 3.1 (probe `intuition/helpevents`).
- intuition: an active text field gives up the keyboard when the menu button goes down or another window becomes active. Menus stayed closed until the field was left (probe `intuition/strgleave`). A click into an old-style field reports one `IDCMP_GADGETDOWN`, not two.
- intuition: `buttongclass` and `frbuttonclass` gadgets tell their target that they are held, with every tick, so arrow buttons repeat; a window that does not read its messages keeps only `WA_RptQueue` of them (probe `intuition/btnnotify`).
- graphics: `ObtainBestPen()` chooses among shared pens as 3.1 does (probe `graphics/bestpen`).

**Version 0.17.32** (2026-12-31) - Text through datatypes.library; Workbench 3.1's MultiView shows texts and pictures.

- datatypes.library: `text.datatype` and `ascii.datatype` load, show, scroll, mark, copy and save text files with their ANSI styles and colours, tabs and word wrap as on AmigaOS 3.1 (probes `datatypes/text`, `textwin`, `textmouse`, `textwrap`, `bytes`). Two things differ on purpose: where 3.1 wraps an overlong word or a line with tabs it loses letters, and its "clear marking" inverts the visible text; lxa keeps the text and removes the marking. Sound, animation and guide classes and printing are still missing.
- Workbench 3.1's MultiView was compared with 3.1 on a text and on a picture: the windows are the same pixel for pixel when opened, the text also after scrolling, zooming and deactivating. It needed the fixes below.
- utility: `RefreshTagItemClones()` restores the whole list; it skipped filtered entries and gave values to the wrong tags, so MultiView stayed at "Loading..." (probe `utility/refreshclones`).
- datatypes: a text that was never drawn and every picture draw themselves when they are told their visible or total size (probe `datatypes/redraw`).
- intuition: `ChangeWindowBox()` and zooming keep a window with a size gadget within its size limits, and a window within the screen; a zoom box of zeros made the window vanish (probe `intuition/zoombox`).
- intuition: buttons in the border of an inactive window turn grey; `imageclass` draws its image itself; disabled buttons are ghosted only by classes that do so on 3.1 (probes `intuition/btnstate`, `imgdraw`).
- The Workbench screen's four colours are shared pens. Pictures shown there were reduced to grey and black. Fish 90's RainBench now looks the same as on 3.1. `FindColor()` measures colour distance as 3.1 does (probe `graphics/wbpens`).

**Version 0.17.31** (2026-12-31) - Pictures through datatypes.library, window backgrounds, GIMMEZEROZERO windows.

- datatypes.library: objects are real BOOPSI objects now. `picture.datatype` and `ilbm.datatype` load, recolour for the screen, show, scroll, copy and save IFF pictures as on AmigaOS 3.1 (probes `datatypes/picture`, `formats`, `deep`, `window`, `types`). Aladdin 4D 5 crashed when it loaded its backdrop picture; it starts and shows it. Type descriptions in `DEVS:DataTypes` are read. Text, sound, animation and guide classes and printing are still missing: `NewDTObject()` fails for them.
- intuition: `WA_BackFill`: a window's background drawn by the program's own hook, also where the window grows or is uncovered (probe `intuition/winbackfill`). A new window is cleared once instead of twice.
- intuition: GIMMEZEROZERO windows move, size and change depth with their border; only the contents did, and the border stayed where it was (probe `intuition/gzzlayers`).
- intuition: closing a window no longer repeats the refresh message of windows that were damaged before; `QueryOverscan()` of an unknown overscan type returns the text size (probe `intuition/badoverscan`).

**Version 0.17.30** (2026-12-31) - ARexx as on AmigaOS 3.1, Art Department Professional's scripts, parent paths, `SER:` and `PAR:`.

1,841 ARexx scripts from Amiga disks were run on AmigaOS 3.1 and on lxa with a stand-in for the programs they control. 1,315 gave the same result before, 1,730 do now. What is left are endless loops stopped at a different point, random numbers, the clock and memory addresses, and a few C header files that are no scripts.

- Art Department Professional 2 and the scripts of its frame editor FRED: 28 scripts were run with the real program on both systems. 18 gave the same pictures, log and messages, except for the time in the file header. The other ten use operators built for a math coprocessor, which the 3.1 reference machine does not have; they could not be compared.
- rexxsyslib.library: 44 functions that ARexx's include files document and 3.1's fd file calls private (`StcToken`, `StrcmpU`, `CVa2i`, `OpenF`, `AddClipNode` ...). Programs can read and set variables of the script that controls them with `GetRexxVar()` and `SetRexxVar()`; they wrote into foreign memory before (probes `rexx/strings`, `rexx/nodes`, `rexx/doscalls`, `rexx/vars`).
- ARexx: a running program takes about 400 KB instead of 1.3 MB, and all of them share one copy of the interpreter. Function calls may nest as deep as memory allows; lxa crashed after about 40 (probe `rexx/deep`).
- exec: the interrupt stack is no longer free memory. When a program had taken all fast RAM, the next process was overwritten (probe `exec/sysstack`).
- dos: `System()` with `SYS_Asynch` closes the files it was given when the command ends; they stayed open, and what was written to them could not be read (probe `dos/asyncout`).
- ARexx: a mistake in a program is an error only when the clause is reached, with 3.1's error number and line; programs with a mistake in an unused part now run. A clause has the number of the line it ends in.
- ARexx: new or corrected clauses: `BREAK`, `ECHO`, `SHELL`, `DO FOR n`, `PARSE NUMERIC`, `SIGNAL ON BREAK_C` to `BREAK_F` and `IOERR`, `CALL 'name'(args)`, and expressions such as `5=5` used as a command.
- ARexx: an error in a function goes on in the clause that called it, where `SIGNAL ON SYNTAX` can catch it. `SIGNAL` inside `INTERPRET` no longer returns to the old place afterwards.
- ARexx: `DATE()`, `TIME()`, `TRUNC()`, `STRIP()`, `WORD()`, `C2D()`, `X2D()`, `XRANGE()`, `SOURCELINE()`, `READLN()`, `READCH()`, `EOF()` and number formatting give 3.1's results. Waiting with `DO WHILE TIME('E') < n` ends, and Ctrl-C stops a `DO` with nothing in it. `SAY` after `CLOSE('STDOUT')` no longer crashes.
- ARexx: `TRACE` output has 3.1's layout (probes `rexx/language2`, `rexx/functions`, `rexx/functions2`, `rexx/trace`: 392 small programs).
- dos: two slashes in a path mean the parent drawer anywhere in it (`Drawings//Textures/x`), also behind an assign, and there is nothing above the root of a volume: a path can no longer leave the folder a volume stands for. `name/` opens a file (probe `dos/parentpath`).
- dos: `SER:` and `PAR:` can be opened, each once at a time; what is written goes nowhere. lxa asked for a volume of that name. `IsInteractive()` returns -1 (probe `dos/portfiles`).

**Version 0.17.29** (2026-12-31) - `rexxsupport.library`, and ARexx details compared with AmigaOS 3.1.

- New disk library `rexxsupport.library`, the ARexx support library of Workbench 3.1, with all 23 functions: message ports (`OPENPORT`, `WAITPKT`, `GETPKT`, `GETARG`, `TYPEPKT`, `REPLY`, `FORWARD`, `CLOSEPORT`), files (`SHOWDIR`, `STATEF`, `MAKEDIR`, `DELETE`, `RENAME`), system lists (`SHOWLIST`), memory and addresses, `FORBID`/`PERMIT` and `DELAY`. Results and error numbers are 3.1's (probe `rexx/support`). Packets a program leaves unanswered are returned with code 10 when it closes the port or ends, and `HI` stops a program waiting in `WAITPKT()`. `FORWARD()` to an existing port crashes 3.1; here it works.
- ARexx: a file name used in `OPEN()` can be used again after `CLOSE()`. The second `OPEN()` failed and the program could crash.
- ARexx: an error in a function library's function stops the program with the library's own error number (17, 18, ...), not always 12.
- ARexx: `PARSE` keeps the blanks in front of the last word, and tabs do not separate words. Omitted arguments at the end count in `ARG()`. `RESULT` keeps its value after a command that returned a code. `SHOW('F')` lists only the open files, and appending needs an existing file (probe `rexx/language`).
- dos: `fib_NumBlocks` in RAM: counts 1 KB blocks plus one, and files created within the same moment are listed newest first there, as on 3.1.

**Version 0.17.28** (2026-12-31) - `mathieeesingtrans.library`.

- New disk library `mathieeesingtrans.library`: sine, logarithm, power and the other 14 functions in IEEE single precision. Its results are those of AmigaOS 3.1's library on a machine with an FPU: special cases in probe `math/singtrans`, and 3,000 pseudo-random arguments per function, bit for bit.

**Version 0.17.27** (2026-12-31) - Lattice C 4.0, the debugger MetaScope and Express Paint 2.0 compared with AmigaOS 3.1 (`doc/known-good.md`).

- A child process that returns now ends whatever it stored in `pr_ReturnAddr`. Lattice C 4.0's `lc` puts a code address there in every process it starts, and each of its compiler and linker runs crashed when it had finished: the output was complete, but the process and its memory were never freed (probe `dos/childreturn`).
- `pr_ReturnAddr` of a new process points at the stack size above its return address, as on 3.1, and `Exit()` returns through it.
- A process's `NP_ExitCode` routine gets the return code in D0 and `NP_ExitData` in D1. It got neither.
- The `ILLEGAL` instruction ($4AFC) always belongs to the program: lxa's calls to the host have an opcode of their own ($4AFB). Debuggers set breakpoints with `ILLEGAL`, and with a small number in D0 lxa took them for host calls, so MetaScope lost them (probe `exec/illegal`).
- `SetRGB4()` and `SetRGB4CM()` treat values above 15 as 3.1 does. Express Paint passes -6 for 10 and got slightly darker colours (probe `graphics/rgb4range`), and both `SetRGB4()` and `LoadRGB4()` leave zero in D1 (Fish 549 Reversi, probe `graphics/rgb4regs`).
- The borders of a borderless window are filled like any other window's, and a top border made higher by the program's gadgets is filled below the title bar's own gadgets too (Express Paint, probe `intuition/widebord`).

**Version 0.17.26** (2026-12-29) - Compilers, assemblers, linkers, TeX and Gizmoz compared with AmigaOS 3.1 (`doc/known-good.md`). What Aztec C 5.2 and 3.6a write (objects, programs, debug files) is byte for byte the same as on 3.1.
- dos: `fh_Buf`, `fh_Pos` and `fh_End` of a FileHandle are the buffer in use, as on 3.1. Aztec C's `make` and `cc` hand a program its arguments through them; that crashed lxa (probe `dos/fhbuf`).
- exec: library and device vectors are called where they are, whatever instruction is there. Aztec C's `set` keeps a library whose vectors are branches; its second use crashed (probe `exec/brvector`).
- CPU: trace mode works. Aztec C's source level debugger `sdb` stops at `main` and steps (probe `exec/tracemode`).
- dos: two calls of the BCPL runtime: the stack check (`jsr 22(a5)`; MetaComCo's Macro Assembler overwrote itself) and storing a number in fewer than four bytes (its linker wrote wrong library offsets) (probes `dos/bcplstk`, `dos/bcplpack`).
- Intuition: titles, borders and gadgets are drawn whatever clip region the program has installed in the window (Gizmoz MemoPad's title and position display did not change; probe `intuition/clipregion`). `OnGadget()` and `OffGadget()` redraw the gadgets after theirs too (probe `intuition/offgadlist`).
- Shell: a drawer's name alone changes to that drawer. A command is loaded before its redirection files are opened, so an unknown command no longer empties the output file. Files that are not programs are reported as such and end the search. Return codes of redirection errors and of `CD` as on 3.1.
- `List QUICK` prints no heading; `List QUICK DATES` prints the dates.
- `lxa` started without a configured `RAM:` has one: an empty directory that is removed at the end.
- `lxa-image` extracts disks and files whose names contain `/` (written as `_`).

**Version 0.17.25** (2026-12-29) - Productivity programs: twelve commercial programs of 1985 to 1989 compared with AmigaOS 3.1 (`doc/known-good.md`). All of them start and look the same.
- Menus: the menu button opens the menus of the active window, wherever the pointer is, and no longer those of another window; a window with a requester or with `WFLG_RMBTRAP` opens none, also on the title bar; an active window without menus hears `MENUNULL`; `WFLG_MENUSTATE` is set while the button is held (probe `intuition/menureq`).
- Menus: the box, check mark and Amiga key are drawn exactly where 3.1 draws them, on low and high resolution screens and with any screen font; low resolution screens have their own narrow check mark and Amiga key; `JazzX` to `BeatY` hold the box (probes `intuition/menusym`, `intuition/menubox`). `DrawInfo` has its check mark and Amiga key images.
- Menus: a window that covers the screen's title bar gets its top rows back when the menus close (A-Talk, OnLine!). The menu bar stayed there.
- Input: `IntuitionBase->MouseX/MouseY` and the positions of input events count in 640x400 units on every screen, as on 3.1, so that mouse tools move the pointer to the right place on low resolution screens (probe `intuition/pointerpos`).
- graphics: `Move()`, `Draw()`, `RectFill()` and other calls leave the RastPort in A1, which old compilers' code relies on (probe `graphics/drawregs`). FontEditor 1.19 hung and drew no grid.
- dos: `Examine()`, `ExNext()` and `ExamineFH()` write the first 228 bytes of a FileInfoBlock only, so the C: commands of Workbench 1.x (Dir, Protect, Search, Assign) run (probe `dos/fibbytes`). Assigns that a program links into or takes out of the DOS list by hand take effect (probe `dos/assignlink`).
- Shell: every command gets the Shell's own input and output again after a program that changed them; `System()` runs a string of several lines line by line (probe `dos/runselect`).
- console.device: no more stray coloured cells where the cursor was, when an interrupt came between a write and drawing the cursor (Fish 162 Labyrinth II).
- iffparse.library is a file in `LIBS:`, as on 3.1, no longer part of the ROM.

**Version 0.17.24** (2026-12-28) - Music players.
- Programs get the audio interrupts: a handler set with `SetIntVector()` for AUD0-AUD3 (or put into the vector at $70) runs when a channel starts its buffer. Order of the channels, registers, `Disable()`, `Signal()` and `Cause()` from a handler as on AmigaOS 3.1 (probe `exec/audiovec`).
- The timers and clocks of the two CIA chips (`src/lxa/lxa_cia.c`), which most music players use for their tempo, with the interrupts of `ciaa.resource` and `ciab.resource`, `AddIntServer()` for PORTS and EXTER, and the vectors at $68 and $78 (probe `exec/ciatimer`). Before, such players loaded their song and stayed silent.
- A single byte written to a custom chip register works, in both halves of the word as on the machine; such writes were ignored.
- Tested against recordings from AmigaOS 3.1: OctaMEDPlayer 1.01 and 3.00 (four and eight channels, Fish 533 and 688) and the SMUS player of Fish 269 keep exactly the same tempo, also in real time.

**Version 0.17.23** (2026-12-28) - Sound and speech.
- Sound output is new (`src/lxa/lxa_audio.c`): four voices in stereo at their real pitch, loudness and length, without gaps between queued sounds. Before, every sound was played at one fixed speed, long ones were cut off, and programs that use the sound registers directly were silent. `LXA_AUDIO_WAV=<file>` records it. Checked against a recording of the same program on AmigaOS 3.1 (test `ToneTest`).
- Commodore's own `translator.library` and `narrator.device` (31 and 33, 1985/86), which many programs have on their disks, are used when they are in `LIBS:` and `DEVS:`, and speak as on AmigaOS 3.1: same phonemes, same length, matching sound. lxa's stand-ins, which make no sound, are used only when there are no originals.
- exec: `OpenDevice()` loads devices from `DEVS:`, the current directory or a full path; it knew only the built-in ones. Libraries and devices without a RomTag, as the first Amiga disks have them, start (probe `exec/diskdev`).
- audio.device: queued sounds follow each other without drifting; `ADCMD_PERVOL` changes a sound that is playing; a write without `ADIOF_PERVOL` keeps the channel's period and volume.

**Version 0.17.22** (2026-12-28) - More system calls compared with AmigaOS 3.1. The change log of vamos (amitools, read for ideas only, no code taken) and the rest of the list from the AROS tests showed which ones. Expected output of every new test comes from AmigaOS 3.1.
- dos: programs that send packets to a file system themselves, as many from before AmigaOS 2.0 do, can open, read, write, close, examine and resize files, lock records, compare locks and ask for the volume; lxa answered most of these packets with "not known" (probe `dos/pktfile`, on RAM: and a FastFileSystem disk). A replied packet carries the handler's port (probe `dos/asyncpkt`).
- dos: `ReadLink()` looks from the lock it is given and returns 0 for a file that is no link; `ChangeMode()` takes `Open()`'s modes for a file; `LockRecord()` with an unknown mode (probe `dos/links`). `SetPrompt()`, `SetProgramName()`, `GetCurrentDirName()` and `PutStr()` in a process without a CLI or output (probe `dos/clinames`).
- graphics: `LockLayerRom()` and `UnlockLayerRom()` lock the layer; they did nothing. layers: the order `SortLayerCR()` gives equal rectangles (probe `layers/locks`).
- intuition: the busy pointer leaves the window's own pointer in its structure (probe `intuition/pointer`). exec: new probe `exec/devlist`.

**Version 0.17.21** (2026-12-28) - System calls that no test had compared with AmigaOS 3.1 yet. The test programs of AROS (read for ideas only, no code taken) showed which ones; the new probes are lxa's own and their expected output comes from AmigaOS 3.1.
- dos: `SetVar()` without `GVF_GLOBAL_ONLY` sets a local variable only (lxa also wrote a file to ENV:); `GetVar()` returns the variable's full length in `IoErr()`, stops at the first line feed for global variables too and never takes a global variable for an alias; `SetVar()` without a value deletes; names with a directory; `DeleteVar()` deletes one variable, not both. `StrToLong()` with numbers beyond 31 bits, dates with leading blanks and the locale's date format, `FindDosEntry()` (probe `dos/parse`).
- dos: error codes and results of `Lock()`, `Open()`, `Close()`, `ParentDir()`, `NameFromLock()`, `NameFromFH()`, `DupLockFromFH()`, `OpenFromLock()`, `ExamineFH()`, `ChangeMode()`, `SetFileSize()` and `IsFileSystem()`; protection bits stop reading and writing on a disk but not in RAM: (probe `dos/fhlocks`).
- dos: file notification: messages arrive at the moments and in the number they do on 3.1, for RAM: and for a FastFileSystem disk; `NRF_WAIT_REPLY`; `EndNotify()`. Started as `lxa`, notifications were lost (probe `dos/notify`).
- exec: task exceptions run at once, inside the `Signal()` or `SetExcept()` that causes them (probe `exec/except`). `Cause()` queues software interrupts by priority until interrupts are enabled. `MakeLibrary()` returns 0 when the library's init function refuses; `OpenDevice()` leaves `io_Unit` alone when it fails (probe `exec/builders`). `OpenLibrary()` and `OldOpenLibrary()` leave the base in A0 too and the name in A1, which Fish 590 EquiLog relies on (probe `exec/openregs`).
- layers: a clip region also clips the hidden parts of a smart refresh layer; backfill hooks for areas that a layer uncovers get that layer and the position in it (probe `layers/hooks`).
- graphics: `WeighTAMatch()` was missing; `SetMaxPen(0)`, `RPTAG_MaxPen`, the extent `TextFit()` returns when nothing fits (probe `graphics/gfxext`).

**Version 0.17.20** (2026-12-28) - The speed of fills and dots. Expected output of every new test comes from AmigaOS 3.1.
- graphics: pens, single pixels, `RectFill()`, area patterns, `BltPattern()`, polygons, ellipses and `Flood()` take about the time they take on AmigaOS 3.1. In emulated time a rectangle took two to five times as long, a patterned one fourteen times, a polygon about ten times and a small `BltPattern()` mask more than twenty times (probe `graphics/filltime`; `src/lxa/lxa_gfxhost.c`).
- graphics: the edges of polygons follow each side in the direction the program drew it: 41 of 150 random polygons had a dot too many or too few. An area pattern with `JAM2|COMPLEMENT` inverts the whole rectangle (probe `graphics/fillmix`: random fills of all kinds in bitmaps and in partly covered windows).

**Version 0.17.19** (2026-12-28) - Fred Fish rounds 44 to 46 (36 disks, 363 programs; 549 disks and 5,067 programs in all; 165 of them compared with AmigaOS 3.1 side by side). Expected output of every new test comes from AmigaOS 3.1.
- graphics: `Text()`, `BltTemplate()` and slanted and vertical lines take about the time they take on AmigaOS 3.1; a line of text took thirty times as long in emulated time.
- graphics: `BltBitMap()` and its relatives do not clip at the edges of the source bitmap, the blitter goes on in memory (Fish 543 AudioScope's frame; probe `graphics/bltover`).
- GadTools: `GT_RefreshWindow()` leaves `GENERIC_KIND` gadgets and buttons with imagery of their own alone: requesters of reqtools.library have the frame around their text again (Fish 747 ADoc, Fish 781 TKEd). `GTTX_Clipped` and `GTNM_Clipped`; long text without a border runs on, right-aligned text loses its start (Fish 716 BCount; probe `gadtools/textclip`).
- Intuition: system requesters on interlaced and superhires screens have 3.1's spacing (Fish 599 MoG; probe `intuition/reqscreens`); window titles end where they end on 3.1 (Fish 417 Alert; probe `intuition/titlefit`); `ScreenPosition(SPOS_MAKEVISIBLE)` (Fish 964 Angie slid its screen down; probe `intuition/scrvisible`); an untitled public screen has its name as title (probe `intuition/pubtitle`).
- dos: `*` and `CONSOLE:` open the console of the process when that is a CON: window, and the window stays until its last handle is closed (Fish 747 AUSH's shell ended at once; probe `dos/constar`); several processes can use one CON: window at a time; a process has a copy of its name, and the shells of `System()` and `Run` are called "Background CLI" (probe `dos/procname`).

**Version 0.17.18** (2026-12-28) - The font requester. Expected output of every new test comes from AmigaOS 3.1.
- asl: the font requester is laid out, drawn and used as on 3.1: the lists of names and sizes with their string gadgets, the sample, Plain/Bold/Italic/Underlined, the pens, the draw mode, the Control menu, all `ASLFO_*` tags of V40 and what it returns after OK and Cancel. lxa had a simple window that only knew one font. The pictures of 58 layouts are identical (probes `asl/fontreqlayout`, `asl/fontreq`, `asl/fontreq2`, `asl/fontreq3`).
- GadTools: palettes with `GTPA_NumColors` and `GTPA_ColorTable`; the check mark of scaled checkboxes at every height (probe `gadtools/checkscale`); button texts in proportional fonts are centred as on 3.1; a click below the last line of a list selects the last line.
- graphics: `AddFont()` sorts fonts by priority, new ones behind older ones, so `OpenFont()` finds the same one as on 3.1 (probes `graphics/addfont`, `diskfont/namecase`).

**Version 0.17.17** (2026-12-27) - Fred Fish rounds 41 to 43 (36 disks, 337 programs; 513 disks and 4,704 programs in all; 193 of them compared with AmigaOS 3.1 side by side). Each fix has a test whose expected output comes from AmigaOS 3.1.
- graphics: programs that build a display of their own with `MakeVPort()`, `MrgCop()` and `LoadView()` are shown: every screen mode, several ViewPorts, HAM, two playfields, 256 colours, scrolling, user copper lists, swapped lists (Fish 32 Spin3, Fish 33 bigmap and memview, Fish 835 SuperDark; `graphics_gtest` `OwnView*`).
- graphics: gels as on 3.1: VSprites are shown by the hardware sprites, Bobs with a `DBufPacket` can be double buffered, overlapping Bobs keep their background when their order changes, `InitGels()` leaves the program's settings alone (programs made with the RKM's geltools lost their collisions), `DoCollision()` and `SortGList()` follow 3.1's rules (Fish 33 dbuf.gels; `graphics_gtest` `VSprites*`, probes `graphics/bobdbuf`, `graphics/gelcoll`, `graphics/initgels`).
- graphics: `Flood()` works without a TmpRas (Fish 474 Imperium Romanum; probe `graphics/floodtmp`); `AreaEnd()` is several times faster.
- exec: a task whose `ln_Type` was never set gets its signals (Fish 449 HandShake hung at the start; probe `exec/tasktype`); a PutChProc of `RawDoFmt()` can count in D7 (Fish 853 PhxAss; probe `exec/rdfcount`).
- dos: `MatchFirst()` on the plain name of a directory, a volume or an assign can enter it with `APF_DODIR`, as directory walkers do (Fish 701 Du found nothing; probe `dos/matchdodir`).
- console.device draws with a RastPort of its own and leaves the window's alone (HandShake's banner; probe `console/rastport`).
- Intuition: `RefreshGList()`, `AddGList()` and `RemoveGList()` take 0 and negative counts as "all" (Fish 853 MapTrix); negative `WA_InnerWidth`/`WA_InnerHeight` (Fish 948 VirusZ; probe `intuition/zerocounts`); frames and system images do not depend on the pattern, draw mode or Mask of the RastPort (Fish 812 PPMC; probe `gadtools/bevelport`).
- GadTools: no underline under labels that have no underscore (Fish 879 WatcherPrefs).
- `less` 1.1 to 1.3 (on many Fish disks) stops on machines with memory above 16 MB, on AmigaOS 3.1 too; it runs with `--classic`.

**Version 0.17.16** (2026-12-26) - Fast disk option, and Workbench colours set with `SetPrefs()`.
- `lxa --fast-disk` (or `LXA_FAST_DISK=1`): file operations cost a fiftieth of the emulated time measured on AmigaOS 3.1, for programs that read files byte by byte. Fish 90 PrtDrvGen has its index after 6.5 seconds instead of 80. Without the option nothing changes (`ntsc_gtest` `FastDiskTest`).
- Intuition: `SetPrefs()` gives the Workbench its four colours and the pointer colours at once, as the colour tools of the 1.x days expect, and screens opened later start with them (Fish 90 PrtDrvGen; probe `intuition/setprefs`).
- dos: a program could sleep forever when the time of a file operation was over before it had gone to sleep.

**Version 0.17.15** (2026-12-26) - Fred Fish rounds 38 to 40 (36 disks, 472 programs; 477 disks and 4,367 programs in all; 180 of them compared with AmigaOS 3.1 side by side). Each fix has a test whose expected output comes from AmigaOS 3.1.
- Double buffering: a screen's RastPort and ViewPort have a bitmap of their own, apart from the header inside `struct Screen`; a program that puts another bitmap into `RasInfo->BitMap` and calls `MakeScreen()` sees it on the display while drawing goes on in the first one, and can swap back (lxa redirected both and never came back). `AllocScreenBuffer()` allocates and copies bitmaps, `ChangeScreenBuffer()` and `ChangeVPBitMap()` send their messages at the next frame (`graphics_gtest` `DoubleBuffer*`, probes `intuition/screenbitmap`, `intuition/screenbuffer`).
- Intuition: `RemakeDisplay()` rebuilds every screen, so a replaced ColorMap shows (Fish 90 Sizzlers).
- Intuition: backdrop windows have no size, drag and depth gadgets (Fish 257 ColorTEST; probe `intuition/scrdepthgad`); window frames no longer depend on the Mask and pattern a program left in its RastPort (Fish 776 JEd).
- Intuition and GadTools: the text of a string gadget with a StringExtend stands in the middle of its height; a string gadget removed from its window while active goes inactive (Fish 922 AllKindsDemo; probes `intuition/strtall`, `gadtools/tallstrings`).
- GadTools: the arrows of scrollers and lists are drawn as 3.1 draws them at any size; `GENERIC_KIND` gadgets are highlighted like any other (Fish 922 ToggleDemo); a list without a selection empties its string gadget (Fish 563 Kpri; probe `gadtools/lvstring`).
- exec: TRAP handlers that a program writes into the vector table at $80 run, as Blitz Basic 2 programs need (Fish 937 Knit; probe `exec/trapvector`).
- graphics: `Text()` takes any address, also 0 (Fish 498 YatZ's high score).

**Version 0.17.14** (2026-12-25) - Hardware sprites. Expected pixels and probe output come from AmigaOS 3.1.
- graphics and display: simple sprites (`GetSprite()`, `ChangeSprite()`, `MoveSprite()`, `FreeSprite()`) and extended ones (`GetExtSpriteA()`, `ChangeExtSpriteA()`, 16, 32 and 64 pixels wide) are shown on the screen, in every screen mode, with attached pairs and several images in one sprite's data, also when a program writes the data itself (Fish 268 SpriteAdjust, now pixel-identical; `graphics_gtest` `Sprites*`). In rootless mode they are not drawn into the windows of the Workbench.
- graphics: `MoveSprite()` keeps half and quarter pixels on hires and superhires screens and `SPRITE_ATTACHED`, and places extended sprites one pixel further left than simple ones; `AllocSpriteDataA()` accepts a bitmap larger than the sprite and lays wide sprites out as the hardware reads them; `GfxBase->SimpleSprites` lists the sprites shown (probes `graphics/spritepos`, `graphics/spriteslots`).
- Intuition: screens of fewer than 32 colours have the pointer colours in pens 17 to 19 too, which sprites use (probe `graphics/spritepos`).

**Version 0.17.13** (2026-12-25) - User copper lists. Expected colours and probe output come from AmigaOS 3.1.
- graphics and display: colour changes in a ViewPort's user copper list (`CINIT`, `CWAIT`, `CMOVE`, `CEND`, `UCopIns`) show on the screen from their place on, also on HAM, half-brite, hires and interlaced screens, after `RethinkDisplay()`, `RemakeDisplay()` or `MrgCop()`. Photon Paint gives its tool box and the picture below it separate palettes this way and is now pixel-identical with a picture loaded (`graphics_gtest` `UserCopperList*`, seven cases read from 3.1's display).
- graphics: `CWait()` and `CMove()` allocate the first block of a list that never saw `UCopperListInit()` (Photon Paint; probe `graphics/ucopnoinit`).
- graphics: `FreeVPortCopLists()` frees the user copper list as well (probe `graphics/freeucop`).

**Version 0.17.12** (2026-12-25) - Drawing with hand-written minterms, console text at its edges. Expected output of all probes comes from AmigaOS 3.1.
- graphics: `WritePixel()`, `Draw()`, `PolyDraw()`, `BltPattern()`, `Text()` and `RectFill()` with a pattern render through minterms a program wrote into its RastPort, as solid `RectFill()` did already; in COMPLEMENT mode the vertex shared by two lines is toggled back first (probe `graphics/mintermprims`).
- console.device: bold and italic characters are cut off at the edges of the text area and no longer draw into the window border; an 8-bit character that starts a run is drawn alone (Fish 597 FloatIcon, now pixel-identical; probe `console/styleedge`).
- New probes that found lxa equal to 3.1: styled `Text()` pixel by pixel (`graphics/stylecells`), the dither of disabled GadTools gadgets in 32 positions (`gadtools/ghostphase`).

**Version 0.17.11** (2026-12-25) - Timing, and what the Fish rounds had left open. Expected output of all probes comes from AmigaOS 3.1.
- Intuition and input.device: `IDCMP_INTUITICKS` come every 6 frames on PAL and every 7 on NTSC, as on 3.1, not every 10: programs that repeat or scroll on ticks ran at about 60 % of their speed (probe `intuition/tickrate`).
- Intuition: the clock in `IntuitionBase`, which `CurrentTime()` and IntuiMessages report, moves with input.device's timer events, also when nobody touches mouse or keyboard (Fish 346 CassEti waited for it forever; probe `intuition/basetime`).
- dos: `Delay()` ends at the frame in which its time runs out, not one frame later: `Delay(1)` took three frames instead of two (probe `dos/delayticks`).
- Host: with the virtual clock the waiting functions of the library no longer raise ten times too many vertical blanks; that had hidden the `Delay()` fault from the tests.
- console.device: text, scrolling and inserting write only the bitplanes of the pens selected since the display was last cleared; erasing writes all of them (CassEti's frame lines; probe `console/planes`).
- Intuition: a bordered `PROPNEWLOOK` knob has dark ends only when it moves along exactly one axis; with none or both it is a raised box (Fish 668 Textra; probe `intuition/propnofree`).
- Classic mode (`--classic`, `LXA_CLASSIC=1`): the Workbench screen has plain bitplanes of 80 bytes a row, as a 3.1 without screen mode preferences, for programs that write into it directly (Fish 421 EZAsm's `window`; probe `graphics/bmattr`, `ntsc_gtest`). The default machine keeps the interleaved Workbench.

**Version 0.17.10** (2026-12-24) - Fred Fish rounds 32 to 37 (72 disks, 690 programs; 441 disks and 3,895 programs in all; 168 of them compared with AmigaOS 3.1 side by side). Each fix has a probe whose expected output comes from AmigaOS 3.1.
- Intuition: `WA_Flags` adds to the NewWindow's flags and the boolean window tags win, in any order (Fish 929 WBvwm had no close and depth gadgets, Fish 875 ReqTools no zoom gadget; probe `intuition/waflags`).
- Intuition: `WA_CustomScreen` wins over the public screen tags, `WA_PubScreenName` over `WA_PubScreen` (Fish 924 HD_Frequency opened on the Workbench; probe `intuition/wascreen`).
- Intuition: closing the active window activates the next window as on 3.1, also after `ActivateWindow()` and for windows opened inactive (probe `intuition/closeactive`).
- Intuition: `AddGList()` and `RemoveGList()` work on requesters (Fish 668 Textra's welcome text was missing); requesters are placed and cut as on 3.1, also in GIMMEZEROZERO windows (Fish 461 DiskPrint); `EndRequest()` no longer draws the window's gadgets (probes `intuition/reqaddg`, `intuition/reqgzz`).
- Intuition: a new screen title shows after `ShowTitle(FALSE)` too (Fish 517 Hex; probe `intuition/bartitle`).
- Intuition: `NewModifyProp()` of one gadget redraws only what the knob's move changes, `PROPNEWLOOK` cannot be changed later (Fish 804 TrueED), knob positions are exact to the pixel, scroll bars found in a border take its colours (Fish 843 BrowserII; probes `intuition/newmodprop`, `intuition/propflags`, `intuition/propborder`, `intuition/borderprop`).
- Intuition and GadTools: a string gadget clears only `MaxChars` characters (Fish 517 CWToy); centred and right justified text leaves room for the cursor (Fish 35 DirUtil; probes `intuition/strmax`, `gadtools/strjust`).
- GadTools: the selected colour of a palette with an indicator is visible (Fish 929 MDPalette); `GTSL_Level` -1 works; scroller positions round as on 3.1 (Fish 1000 PolyFit); labels of mutual exclude gadgets are underlined (Fish 742 CloseWD); buttons ignore `NG_HIGHLABEL`; a list leaves room for its string gadget's label (Fish 480 TplEdit; probes `gadtools/palettegrid`, `gadtools/sliderknob`, `gadtools/labelpens`, `gadtools/lvlabel`).

**Version 0.17.9** (2026-12-24) - The file requester of AmigaOS 3.1. Expected output of all probes comes from AmigaOS 3.1.
- asl: the file requester is laid out, drawn and used as on 3.1: list with sizes and dates, Volumes and Parent, Control menu with its shortcuts, cursor keys, multi-selection, save mode, drawers only, patterns, Delete, any number of files, all V38 `ASLFR_*` tags and results (Fish 642 EditKeys and MuchMore; probes `asl/filereqlayout`, `asl/filereq`, `asl/filereq2`). The font requester is still a simplified one.
- asl.library is a disk library, `LIBS:asl.library`, as on 3.1; it no longer takes space in the ROM. Existing installations get the file at the next start.
- Intuition and GadTools: string gadgets call their `EditHook` (`SGWork`, `SGA_*` actions, `GTST_EditHook`); Tab cycles among `GFLG_TABCYCLE` gadgets; Shift with the cursor keys, Backspace and Del; Amiga-Q undoes; number gadgets refuse letters (probe `intuition/strhook`).
- Intuition: Left-Amiga-V and Left-Amiga-B answer a system requester with its first and its last button (probe `intuition/reqkeys`).
- Intuition: keys go to the active window wherever the pointer is, and a click elsewhere always ends the active string gadget.

**Version 0.17.8** (2026-12-24) - Fred Fish round 31 (12 disks, 79 programs; 369 disks and 3,205 programs in all). Each fix has a probe whose expected output comes from AmigaOS 3.1.
- dos: `WaitForChar()` works on `CON:` and `RAW:` windows - a key in raw mode, a whole line in cooked mode; it used to say no every time (probe `dos/conwait`).
- dos: the `AUTO` option of `CON:`/`RAW:` - the window opens with the first read or write (Fish 970 AddressMaster showed an empty output window; probe `dos/conauto`).
- dos: `Info()` reports `RAM:` as exactly full, in 1K blocks (Fish 508 DirWork; probe `dos/ramfree`).
- Intuition: `SizeWindow()` and `ChangeWindowBox()` send IDCMP_NEWSIZE and IDCMP_CHANGEWINDOW also when nothing changes, and IDCMP_REFRESHWINDOW also when the window shrinks (Fish 608 FastLife waited for ever; probe `intuition/sizezero`).
- Intuition: `MoveScreen()` moves a screen sideways within 3.1's limits, `ViewPort.DxOffset` follows `Screen.LeftEdge`, and a tall screen may open further down (probe `intuition/screenpos`).
- Intuition: an empty line in a system requester is two pixels lower than the others (Fish 970 AddressMaster; probe `intuition/easyblank`).

**Version 0.17.7** (2026-12-24) - Fred Fish round 30 (12 disks, 110 programs; 357 disks and 3,126 programs in all). Each fix has a probe whose expected output comes from AmigaOS 3.1.
- console.device: the text area holds whole characters only and never reaches over the window's borders, whatever offsets, page or line length a program sets (Fish 186 SimCPM erased its window's borders); in a GIMMEZEROZERO window it starts at the inner area's corner (Fish 347 Cursor); `ESC c` resets the text area, clears it and turns the cursor on (probe `console/offsets`).
- Intuition: a gadget's label is drawn in its own `ITextFont`, or in the screen's font, whatever font and style the window's RastPort has (Fish 685 Yat-Z; probe `intuition/gadtextfont`).
- dos: the "Please insert volume" requester has 3.1's size and layout (Fish 547 VideoMaxe, Fish 849 CDTV-Player; probe `dos/volreq`).

**Version 0.17.6** (2026-12-24) - The two differences left from Fred Fish rounds 27 to 29. The probes' expected output comes from AmigaOS 3.1.
- Intuition: when a window is drawn, the lines of its border go over the program's gadgets again (Fish 514 GearCalc has its background picture in a gadget as large as the window; probe `intuition/borderorder`).
- Intuition: `SetWindowTitles()` repaints the title's text and what is left of the previous title, not the whole title bar and its system gadgets (same probe).
- console.device: opening the device on a window clears the text area and shows the cursor at once (Fish 40 AmigaHost; probe `console/opencursor`).

**Version 0.17.5** (2026-12-24) - Fred Fish rounds 27 to 29 (36 disks, 274 programs; 345 disks and 3,016 programs in all). Each fix has a probe whose expected output comes from AmigaOS 3.1.
- graphics: an area pattern is lined up with the window it is drawn in, not with the screen (probe `graphics/patalign`; three places that had worked around it no longer do).
- Intuition: a system requester wider than its screen is cut off at the screen's edge instead of not opening, requesters on low-resolution screens have 3.1's narrower spacing, and an untitled reference window gives an untitled requester (Fish 40 SpriteEd's two `AutoRequest()` calls were answered "yes" unseen; probe `intuition/reqwide`).
- Intuition: outline mode, patterns, draw mode and write mask that a program leaves in its window's RastPort no longer reach the gadgets Intuition draws (Fish 793 SOUNDEffect; probe `intuition/gadrpstate`).
- Intuition: `Screen.ExtData` and `Window.ExtData` belong to the program; lxa kept its display handle and zoom box there (Fish 514 TLog's screen stayed in the default colours; probe `intuition/reqwide`).
- Intuition and gadtools: a string gadget scrolls its text the way 3.1 does when a program sets the cursor position itself (Fish 928 MiserPrint's "Port" field was empty; probe `gadtools/strrefresh`).
- gadtools: `GT_RefreshWindow()` draws only what GadTools itself owns - listview lines, slider levels, text and number values - and `RefreshGList()` leaves those alone (Fish 890 SltChr's characters were painted over; probe `gadtools/refreshwin`).
- gadtools: the colour grid of a palette gadget has 3.1's rows, cell sizes and selection frame, and a listview joined to a string gadget keeps its full height (Fish 731 GadToolsBox; probes `gadtools/palettegrid`, `gadtools/lvstring`). A cycle gadget without labels is refused.
- asl: the file requester lists the drawer it was opened with, not a name that is being typed while it is still drawing (`filereq_gtest`).
- console.device: the cursor of an inactive window is dithered (Fish 129 MRBackup; probe `console/inactivecursor`).

**Version 0.17.4** (2026-12-24) - Fred Fish rounds 24 to 26 (36 disks, 321 programs; 309 disks and 2,742 programs in all). Each fix has a probe whose expected output comes from AmigaOS 3.1.
- Intuition: a `PREDRAWN` requester shows the program's `ImageBMap` and nothing else (Fish 801 Convert's "about" panel was missing; probe `intuition/reqpredrawn`).
- Intuition: an IntuiText is drawn in the style of its `ITextFont` - bold, underlined, italic - and the RastPort gets its own style back (Fish 346 TextPaint; probe `intuition/itextstyle`).
- graphics: `LoadRGB4()`, `SetRGB4()` and `SetRGB32()` through a copy of a screen's ViewPort recolour that screen, and `ColorMap.cm_vp` keeps pointing at the screen's ViewPort (Fish 129 MRBackup 2.1 stayed in the default colours; probe `graphics/loadrgb4copy`).
- graphics: Bobs and VSprites are drawn through the RastPort's layer, at layer coordinates and clipped at its edge (Fish 586 The Gallows drew its Bobs 11 rows too high in a GIMMEZEROZERO window; probe `graphics/bobwindow`).
- graphics: `SetRGB4()` and `SetRGB4CM()` treat gun values above 15 as 3.1 does - they differ from each other (Fish 958 Test Maker; probe `graphics/setrgb4wide`).
- gadtools: a slider's level text is placed by its own width unless `GTSL_MaxPixelLen` is given, and it is part of the gadget's bounds (Fish 928 MiserPrint showed "14" left of the label instead of beside the slider; probe `gadtools/sliderlevel`).
- `MoveSprite()` now reports that simple sprites are not displayed (stub inventory; roadmap Phase 256).

**Version 0.17.3** (2026-12-24) - Three more Fred Fish rounds (36 disks, 295 programs; 273 disks and 2,421 programs in all, `doc/sweeps/2026-12-23-fish-programs.md`). Each fix below has a probe whose expected output comes from AmigaOS 3.1.
- console.device: a line feed that directly follows an automatic wrap at the last column does not move down a second time, and a backspace in column 0 goes to the end of the line above (Fish 527 PicBase showed an empty line in its information window; probe `console/lastcol`).
- Intuition: `ActivateGadget()` of a `GACT_IMMEDIATE` string gadget sends IDCMP_GADGETDOWN, and it refuses while another gadget is active (Fish 574 NewZAP waited for that message; probe `intuition/actgadmsg`).
- Intuition and layers: a `WFLG_SUPER_BITMAP` window shows what its bitmap holds when it opens, also when the bitmap is smaller than the window (NewZAP draws its whole window into the bitmap first; probe `intuition/superinit`).
- Intuition: a system requester on a screen that is not in front brings that screen to the front, and `FreeSysRequest()` sends it to the back again (Fish 943 JIStoJi opened its own screen over "Please insert volume Nihongo"; probe `intuition/sysreqfront`).
- Intuition: a `PROPNEWLOOK` proportional gadget in a window border takes the border's colours - knob and dither ground in the fill pen while the window is active, in the background pen when it is not - and the right border's inner edge stays on top of a gadget that reaches it; on old-look screens that edge runs on past the size gadget (Fish 669 Leggi's scroll bar was white; probe `intuition/propborder`).
- Intuition: `OpenScreenTags()` honours `SA_Colors` (a ColorSpec array; ignored when `SA_Colors32` is given too; probe `intuition/sacolors`).
- utility: `CloneTagItems()` of a tag list without items returns an empty list, not NULL (the gadget loop GadToolsBox generates gave up: Fish 731 `Oberon/AllInOneTest` now opens its screen and windows; probe `utility/cloneempty`).

**Version 0.17.2** (2026-12-24) - The close button of a host window always leads somewhere. An Amiga window with a close gadget (or IDCMP_CLOSEWINDOW) gets the request as before. A window without one ignored it, so a program such as DigiPaint, none of whose windows has a close gadget, could not be closed from the desktop: lxa now asks whether to quit. Closing the Workbench (its screen's host window, or its backdrop window in rootless mode) quits lxa at once. `LXA_CLOSE_CONFIRM=yes|no` answers the question without a dialog (`hostwindow_gtest`).

**Version 0.17.1** (2026-12-24) - Drawing on large interleaved screens. In an interleaved bitmap a row is BytesPerRow x Depth bytes, so on a 640-pixel screen of 8 planes a pixel's offset passes 65535 at row 103; `WritePixel()`, `ReadPixel()`, `RectFill()` and clipped pixel reads computed it in 16 bits and drew the lower rows over the upper ones. ADPro's frame editor FRED opens such a screen (`SA_Interleaved`, hires interlaced, 8 planes): its title bar was missing and its window frame appeared five times across the top; it now matches AmigaOS 3.1 (probe `graphics/ilvbig`).

**Version 0.17.0** (2026-12-23) - The NTSC machine, and a round of commercial programs. `lxa --ntsc` (or `LXA_NTSC=1`) selects the NTSC A4000 as AmigaOS 3.1 reports it: 60 Hz VBlank and power supply, E clock 715909 Hz, a 640x200 Workbench, `ntsc.monitor` as default monitor and NTSC mode timing. PAL stays the default (probe `intuition/wbvideo`, captured on the reference in both standards; `ntsc_gtest`). Imagine 2.0 (NTSC), which refuses a PAL machine, opens its title screen as on 3.1. `doc/known-good.md` is new: the programs run on lxa, with the evidence for each. The rest was found by starting commercial programs and Fred Fish samples side by side with 3.1; each item has a probe captured on the reference.
- Intuition: old-look screens whose DetailPen equals the BlockPen get the pens of a 0,1 screen (Photon Paint); prop gadgets are drawn in the window's or screen's pens (DiskMaster); `SetWindowTitles()` repaints only the title bar and redraws the program's gadgets in it (Photon Paint, Scribble!); disabled gadgets get 3.1's ghost pattern (3-D Professional); a window that does not fit its screen is not opened unless `WA_AutoAdjust` applies (DynaCADD); a frame redraw draws the gadget list last to first (Sculpt-Animate 4D); `ModifyProp()` redraws the gadget and those after it (Aegis Draw); `WA_ScreenTitle` works and the screen bar returns to its own title when the active window closes; custom knob images are placed from the Pot (ConcertCraft); imageclass objects start with PlanePick 0; a screen without a depth has one plane; `SCREENBEHIND` screens open at the back of the list.
- graphics: `MakeVPort()` and `MakeScreen()` load the ViewPort's ColorMap.
- dos: `PROGDIR:` follows `pr_HomeDir` (DynaCADD started from a script); an assign whose lock a program replaces in the DosList takes effect (Project D); `Lock()` on `CON:`/`RAW:` fails with ERROR_ACTION_NOT_KNOWN; the "No disk present" requester has 3.1's text.
- commodities: `AttachCxObj()` and `ClearCxObjError()` leave in D0 what 3.1 leaves, and a scan of `GfxBase->copinit` ends on every word phase (Fish KCommodity runs).

**Version 0.16.1** (2026-12-22) - Programs with their own drawers, and Fred Fish sample rounds.
- The ROM and lxa's disk libraries never use A4 (`-ffixed-a4`): programs built with small data rely on A4 arriving unchanged in their hooks, as it does through 3.1's assembler libraries. Aladdin 4D 2.1 loads its scenes (probe `iffparse/hooka4`). Exception reports print all registers.
- lxa records every library, device, font, volume and assign a program asks for and does not get: first hit in `lxa.log`, a summary at the end of the run, `lxa_get_missing_log()` for tests, JSON with `LXA_MISSING_JSON`. `tools/rdd/appmanifest.py` keeps the list in an application manifest across runs. A program's own `fonts/` drawer joins `FONTS:`.
- Shell and dos: commands are found in every directory of a multi-directory `C:` (Commodore's Installer completes the Caligari24 install); `ENV:Sys`, `LOCALE:`, `HELP:`, `KEYMAPS:` and `PRINTERS:` exist as after a 3.1 boot; `Open()` brings up the "Please insert volume" requester as `Lock()` does; `System()`, `NewShell` and `NP_ConsoleTask` give a child its console task.
- Intuition: menu boxes reach to the end of wide item text and a sub-menu box starts at its first sub-item (Professional Draw); the screen bar shows the active window's screen title; `DrawImage()` takes its planes by PlanePick; selected GADGHCOMP and GADGHIMAGE gadgets are drawn selected; a string gadget clears only its text area; `CUSTOMBITMAP` screens show the program's own planes (VistaPro); `ShowTitle()` redraws the windows it uncovers; the bar of a `SCREENQUIET` screen is never drawn.
- GadTools: a listview reports its item on the GADGETUP only and `GTLV_ShowSelected` shows the label (LightRAVE); string gadgets honour centre and right justification; TEXT_KIND/NUMBER_KIND and replaced button imagery are drawn as on 3.1 (reqtools requesters).
- console.device: the cursor is shown after every write and never drawn inside one; a unit starts in LF mode; a run of characters is drawn with one `Text()` so bold and italic glyphs keep their overhang.
- audio.device: `ADCMD_LOCK`. ARexx: a host command's return code is parsed within its string.

**Version 0.16.0** (2026-12-21) - macOS, disk images, and three 3-D programs.
- lxa's host side builds and passes its suite natively on an Apple Silicon Mac (`doc/building.md`); `SPAsin()`/`SPAcos()` are computed in double so they match 3.1 there too.
- `lxa-image`, a read-only reader and extractor for ADF floppies, RDB hard disks and hardfiles (OFS and FFS): commands `info`, `ls` and `extract`, with protection bits, comments and dates kept (`doc/disk-images.md`).
- ROM budget: code outside the hot paths is built with `-Os`, which freed 25.6 kB; every build prints the free space (`doc/rom-budget.md`).
- Display: a front screen that starts below the top of the display shows the screens behind it above it, each in its own resolution and colours. `MoveScreen()`, `ScreenPosition()` and `OpenScreen()` keep 3.1's limits (Sculpt 3D's Observer strip, VideoScape 3D).
- Intuition: requester gadgets take mouse and keyboard input (Sculpt 3D's dialogs); the menu button is no IDCMP_MOUSEBUTTONS without `WFLG_RMBTRAP`, and qualifiers carry every held button; `CloseWindow()` repaints the title bar it uncovers; a sub-menu box covers only its sub-items; `DisplayAlert()` shows the alert on a screen of its own.
- graphics: `ClipBlit()` and `BltBitMapRastPort()` honour the destination's write mask; RastPort minterms are computed as on 3.1 and `RectFill()` honours minterms a program wrote (Deluxe Paint II/III).
- dos: the file-system port answers packets sent with `DoPkt()` (set date, protect, comment, locate, examine, rename, delete, ...) and `DeviceProc()` resolves relative names (LHArc sets file dates); RAM: lists newest entries first.
- audio.device: a write cycle takes its real time (VideoScape 3D's render no longer stalls the system).
- Host keyboard: numeric keypad and punctuation keys; Control+Alt (Control+Option) turns the digit row into the keypad for keyboards without one; auto-repeat carries IEQUALIFIER_REPEAT; `LXA_KEYTRACE=1` prints each key event.
- exec: `WaitIO()`/`DoIO()` leave 3.1's value in D1, and a write to an FPU control register leaves the FPU in its null state.

**Version 0.15.1** (2026-12-20) - Behaviour of Kickstart 1.3 and 3.1 that old programs depend on, found with the AMICUS disks and a Fred Fish sample (`doc/sweeps/2026-12-20-fish-sample.md`).
- dos and Shell: a command in a script gets the shell's standard input, not the script; the CLI unloads what `cli_Module` holds when a command ends (PowerPacker- and Imploder-crunched programs, detaching programs); `RunCommand()` keeps the longword below `tc_SPLower` free (Aztec C) and starts with IoErr 0; a `CreateNewProc()` child sees the stack it asked for; file dates are in local time; `Info()` reports sizes that fit 32 bits.
- exec: library calls return with N/Z set from D0 where 3.1 does (probe `exec/retflags`, 63 calls); `MEMF_REVERSE` works; `GetSysTime()` never repeats or goes backwards; the CIA resources have 3.1's IntVector layout and the system's own vectors are taken (Fish StopWatch).
- Intuition: prop gadgets are grabbed on the knob, drag along each free axis and page by one knob, with Pots computed as on 3.1 (probe `intuition/propclick`); borderless windows keep their filled title strip (Turbo Silver); `SetWindowTitles()` and `WindowLimits()` set their fields as on 3.1.
- Math: mathffp keeps D1 as 1.3 and 3.1 do; mathieeedoubbas rounds like the FPU on the default 68040 machine and like Kickstart's software routines with `--classic`.
- asl: a file requester without a drawer lists the current directory.
- Windows host: a directory can be renamed while files inside it are open; `MakeLink(LINK_SOFT)` fails cleanly where the host cannot make symbolic links.

**Version 0.15.0** (2026-12-19) - Native Windows port. `lxa.exe`, `liblxa.dll` and the test drivers build with MinGW-w64 and run without WSL (`doc/building.md`). The POSIX calls lxa uses are provided by `src/lxa/win32`: host paths, Amiga file names that Windows forbids, NTFS streams for protection bits and comments, 64-bit file IDs for locks, console input and the frame timer. Also new:
- Classic mode, `lxa --classic` (or `LXA_CLASSIC=1`), for programs of the 68000 era: fast RAM at $200000, no Zorro III RAM, MOVE from SR allowed in user mode. The A4000 of the reference stays the default.
- Display: HAM and Extra-Halfbrite screens show their colours; host windows have the pixel shape of the Amiga screen mode; the front screen is the one shown after `ScreenToBack()`/`ScreenToFront()`/`CloseScreen()`; Escape is a key of the Amiga program instead of quitting lxa; `--screen` and `--rootless` choose the window mode.
- Intuition: window dragging with an outline, windows kept on the screen, IDCMP_MOUSEMOVE only when asked for, redraw of uncovered frames with one IDCMP_REFRESHWINDOW per window (measured on Kickstart 1.3 and AmigaOS 3.1); `WBENCHSCREEN` windows open on the frontmost screen of that type; backdrop windows get input last; redrawing a frame or gadget leaves the program's RastPort alone.
- Math: mathffp `SPMul()`, `SPDiv()`, `SPFix()` and the overflow cases are bit-exact with Kickstart 1.3 and 3.1 (InterChange wrote 199 for 200).
- narrator.device and printer.device accept the shorter requests of 1.x programs.

**Version 0.14.0** - Phase 252: BOOPSI class completeness. itexticlass, frbuttonclass, groupgclass and pointerclass exist, sysiclass draws every image as on AmigaOS 3.1 (old look, scaled to the screen font, window and screen gadgets stretched to the title bar height), and buttongclass/propgclass objects are 3.1's custom gadgets. Intuition drives custom gadgets with GM_HITTEST/GM_GOACTIVE/GM_HANDLEINPUT, so colorwheel, gradientslider and tapedeck gadgets follow the mouse with 3.1's event sequence, and ObtainGIRPort hands out a RastPort copy. System requesters are built like 3.1's (frbuttonclass buttons on the caller's IntuiTexts, the body drawn by a trailing gadget's image), and old-look screens, window titles and menus in larger fonts match the reference pixel for pixel.

**Version 0.13.1** - Phase 251: commodities.library and Exchange. input.device runs its handler chain in its own task, as on AmigaOS 3.1, so input handlers and commodities' custom objects may allocate memory and call libraries, and Intuition respects handlers that swallow mouse events. The Workbench 3.1 Exchange commodity lists, hides, shows, disables, enables and removes brokers exactly as on 3.1 (CXCMD_LIST_CHG, BrokerCommand to the controller, commodities' reserved vectors). GfxBase->copinit is 3.1's copper table (Fish KCommodity no longer hangs), GadTools cycle gadgets post one GADGETUP per click, disabled gadgets are ghosted with 3.1's pattern phase, and a task woken by an interrupt during Forbid() runs at Permit().

**Version 0.13.0** - Phase 250: rexxsyslib.library and ARexx. rexxsyslib.library is lxa's own disk library, `SYS:System/RexxMast` opens the REXX port and runs each ARexx program in its own interpreter process, and `SYS:Rexxc` has RX, RXC, RXSET, RXLIB, HI, TS, TE, TCO, TCC and WaitForPort. The interpreter is Regina REXX 3.9.6 (LGPL, `src/regina/`) with ARexx behaviour: error numbers and texts, the ARexx 1.15 built-in functions, the Library List with function hosts and libraries, the clip list, RESULT/RC/FAILAT, PARSE SOURCE and the REXX: search. Commands sent to a program's ARexx port, results and errors equal AmigaOS 3.1 in the probes `rexx/syslib` and `rexx/rexxmast`. LoadSeg reads relocation tables in blocks.

**Version 0.12.54** - Phase 246: Picasso96 / CyberGraphX residue; milestone M4 (RTG) is complete. `p96RequestModeIDTagList()` and `CModeRequestTagList()` open the board's own screen mode requester (Board, Mode list, Ok/Cancel, Project menu) as Picasso96 2.0 does, with equal windows and pixels in three reference goldens. `p96BestModeIDTagList()` ranks modes like the reference for every captured query, and the undocumented colour conversions (cleared bitmaps, CLUT arrays, ReadPixelArray, ScalePixelArray, the R5G5B5 alpha bit) match. Only the frontmost RTG screen is shown (VP_HIDE and the private screen flag on the others), `GetColorMap()` fills pens 32-255 with the default colour table, and `SA_LikeWorkbench` implies `SA_FullPalette`.

**Version 0.12.11** - Phase 243: RTG apps. With RTG and screenmode prefs naming an RTG mode (the reference's `rtg` profile: UAE 800x600 8 bit), the Workbench opens in that mode with the View offsets, GfxBase display limits and DisplayClip that 3.1 gives it, and `SA_LikeWorkbench` screens follow it. Final Writer reaches its editor on the 800x600 Workbench, Deluxe Paint V lists the uaegfx modes in its Screen Format dialog, and Personal Paint and ProWrite run there. Each of them, and 19 gallery scenarios, has an `rtg` reference golden. The screen title bar is now a layer in front of backdrop windows (`ShowTitle()` moves it).

**Version 0.12.8** - Phases 241/242: RTG. With `--rtg` (or `LXA_RTG=1`, `config.rtg`) lxa offers the uaegfx display modes of the reference's `rtg` profile (320x200 to 1344x1080 in CLUT, 15/16/24/32 bit formats) through the display database, `OpenScreenTagList()` opens chunky screens of those modes, and the host display shows them through an RGBA path. `AllocBitMap()` deeper than 8 planes or with an RTG friend bitmap gives chunky bitmaps; graphics, layers (backing store, backfill, ClipBlit) and Intuition draw into them. `Picasso96API.library` and `cybergraphics.library` are lxa's own disk libraries (bitmaps, locks, pixel arrays, mode info, BestModeID, RequestModeID); their behaviour is checked against the reference by the `tests/probes/rtg` probes. The rest (exact BestModeID ranking, requester windows, undocumented colour conversions) is Phase 246.

**Version 0.11.97** - Phase 240: lxa is the A4000/040 with AGA that the AmigaOS 3.1 reference runs. The CPU is a 68040 with FPU (AttnFlags, CACR/VBR, CINV/CPUSH, the FPU starts in its null state) and lxa's own `68040.library` is open from boot. GfxBase, MonitorInfo, the View and the display database are AGA (24-bit palette); bitmaps and the Workbench are interleaved; 256-colour screens share pens as on 3.1. Memory is laid out as on the A4000: 2 MB chip RAM, 8 MB fast RAM at $07800000 and 16 MB Zorro III RAM at $40000000, each with its MemHeader at the start of the region. Each change is checked by a probe captured on the reference (`exec/machine`, `exec/fpu`, `exec/memlist`, `graphics/modedb`, `graphics/mntrdb`, `graphics/bmattr`, `graphics/rgb32`).

**Version 0.11.78** - Sound output is configurable: `--audio`/`--no-audio`, `LXA_AUDIO=0/1` or `config.ini` `[audio] enabled`. Automated tests and the RDD runners (everything built on liblxa) now run silently by default; the emulated audio hardware is unaffected.

**Version 0.11.90** - icon.library's built-in default icons (disk, drawer, tool, project, trashcan) are lxa's own artwork instead of copies of the AmigaOS 3.1 images: a floppy, a file folder, a window with a cog, a page and a wire waste basket, drawn by `tools/gen_icon_defaults.py` in the 3.1 sizes and Workbench pens. The `icon/diskobj` probe now compares only the structure of the default icons, not their pixels (re-captured on the reference).

**Version 0.11.89** - Fixes two suite flakes. `dos_gtest` and the `ref_expected_outputs` shards ran the same DOS test programs in the same build directory at the same time, deleting each other's files. `dos_gtest` now runs a private copy in its RAM: directory, FileIOAdvanced and SoftLink use `PROGDIR:`, and DeleteRename no longer shares `testfile.txt` with FHUtils (output re-captured on the reference). RealtimeClockIsOptIn, the one test on the wall clock, accepts timers that fire late under host load but still fails on early ones.

**Version 0.11.88** - Phase 237e closed, and with it M3. Of the 9943 Fred Fish programs, those that hang or lack the window they open on AmigaOS 3.1 went from 32 to 14 (`doc/sweeps/2026-10-11-fish-residue3.md`); the rest is owned by later phases. Two causes of suite flakes are gone. An emulator run no longer depends on the run before it in the same process: CPU registers, FPU state, host file descriptors and host tables used to carry over. A stray write no longer starts the interactive debugger on the shared stdin. New, each checked by a probe on the reference: RastPort blits take their 3.1 time. A missing volume brings up the "Please insert volume" requester. Lock(NULL) and Lock(":") resolve as on 3.1, and ExNext() stays at the end of a directory. Commands get pr_WindowPtr 0. Offset 4 of a FileHandle is the interactive flag. DF0:/DF1: have handlers that answer with "no disk", and DoIO() hands D0 to the device. BltClear(), WA_PubScreenName NULL, serial.device and trackdisk status commands also behave as on 3.1.

**Version 0.11.77** - Phase 237d closed: the Fred Fish residue II. Of the 9943 Fish programs, those that hang or lack the window they open on AmigaOS 3.1 went from 68 to 32, and no lxa-only crash happens to more than one program (`doc/sweeps/2026-10-10-fish-residue2.md`). New since 0.11.75, each checked by a probe on the reference: a task now sleeps during the time a file operation takes, so other tasks run meanwhile. System() sleeps until its child ends, Execute() runs a single shell, and Run starts a background CLI that loads the command itself. ReadArgs() keeps the defaults a program put in its array. AllocRemember() accepts a NULL key. There are two floppy drives with their trackdisk tasks and DF0:/DF1: nodes. A RawDoFmt() PutChProc can no longer upset RawDoFmt's registers. SetTaskPri() stores the low byte of the priority, and commands see the shell variables process, RC and Result2. Mass runs now run each batch of 25 programs as the reference does: a fresh system directory per batch, each program as LXAREF:p/<id>/<name>.

**Version 0.11.75** - Phase 237d (Fred Fish residue II, still open): of the 9943 Fish programs, those that hang or lack the window they open on AmigaOS 3.1 went from 68 to 52, and no lxa-only crash happens to more than one program (`doc/sweeps/2026-10-10-fish-residue2.md`). New, each checked by a probe on the reference: Delay() ends at the end of the tick in which it runs out, file operations take their 3.1 time, files and CON:/RAW: windows have handler ports that answer packets, Info() names the volume node, AllocMem() leaves its registers as 3.1 does, asynchronous System() runs through the shell, and potgo.resource exists. Mass runs now give programs the reference's real 12 s run time, and the Cluster2 golden compares the blinking cursor exactly.

**Version 0.11.64** - Phase 237c closed: the Fred Fish residue. Of 9943 Fish programs, those that hang or lack the window they open on AmigaOS 3.1 went from 194 to 68 and the lxa-only crashes from 13 to 6 (`doc/sweeps/2026-10-10-fish-residue.md`). Every fix is checked by a probe captured on the reference: overlaid executables and the rarer hunk types, dos results in D1, a real DosList with FileLocks, disk.resource, AllocTrap, Paula audio interrupt requests, BltClear patterns, the registers the text and drawing functions leave behind, disk libraries whose init returns no base, and OpenWindow() on the Workbench for WBENCHSCREEN windows. commodities.library is now lxa's own complete implementation.

**Version 0.11.62** - Phase 245 closed: no AROS-derived code remains in lxa (AROS is a reference only). Besides the rewritten BCPL support and gadget classes, every former "based on AROS" site was audited (`doc/aros-audit.md`): area fills, AddFont/RemFont, FontExtent, DrawBorder, DoubleClick, MakeFunctions, semaphore hand-over, Exception and WaitIO are rewritten as lxa's own code with unchanged behaviour.

**Version 0.11.61** - colorwheel.gadget, gradientslider.gadget and tapedeck.gadget rewritten as lxa's own code (Phase 245; `doc/gadget-classes.md`): the 3.1 probes still match, HSB/RGB conversion is bit-identical to before on ~250 million inputs, and no AROS-licensed file remains in lxa.

**Version 0.11.60** - BCPL support rewritten as lxa's own code (Phase 245, licensing: AROS code is a reference only). The BCPL global vector, call/return, runtime routines, rdargs and CLI start-up of 1.x BCPL programs are lxa's MIT code (`src/rom/bcpl/`, `doc/bcpl.md`); all probes and BCPL programs behave as before, and DeliTracker's 1.3 `EndCLI` now exits as on AmigaOS 3.1.

**Version 0.11.45** - Corpus residue (Phase 244 closed): 25 of 36 corpus apps are now gold, 2 platinum, 9 silver (was 15 gold, 19 silver; `doc/sweeps/2026-10-10-sweep.md`) - the rest waits for BOOPSI classes, console handler ports and RTG. Library functions that return a BOOL leave a clean 32-bit D0 (42 entry points in dos, intuition, gadtools, icon, locale, workbench, asl, commodities, rexxsyslib); AmiBlitz3's template menu no longer lists StormWizard_App.wizard (probe dos/boolret).

**Version 0.11.44** - Corpus residue (Phase 244): GetScreenData() ignores the screen argument for WBENCHSCREEN and OpenScreen() refuses negative sizes other than STDSCREENWIDTH/HEIGHT as on AmigaOS 3.1 - GFA-BASIC opens its editor screen instead of 146 Workbench windows (probe intuition/screenzero).

**Version 0.11.43** - Corpus residue (Phase 244): Intuition's fillrectclass image class exists, so reqtools.library requesters open (FontView's shareware requester, tree-equal to AmigaOS 3.1; probe intuition/fillrect).

**Version 0.11.42** - Corpus residue (Phase 244): IntuiTextLength() and PrintIText() use the IntuiText's own font (FinalWriter's dialog now has 3.1's geometry), system requesters opened before the Workbench measure their text and visit the Workbench screen (ACE's AIDE alert). New probes for requester fonts, proportional text metrics and missing fonts.

**Version 0.11.41** - Corpus residue (Phase 244): ADPro, MaxonBASIC, ProWrite and ReSource are tree-equal to AmigaOS 3.1 - GadTools labels with GT_Underscore always carry the underline text, windows opened by tags take their screen's pens, and "input.device" and "ramlib" exist as system tasks (each verified with a probe); MaxonBASIC and ProWrite now run with the Workbench 3.1 fonts as on the reference.

**Version 0.11.40** - Corpus residue (Phase 244): OpenWindow widens the borders around an application's border gadgets and marks them GACT_BORDERSNIFF as AmigaOS 3.1 does (SIGMAth, BECKERtext II), and GadTools keeps menus on the screen - items move left at the right edge, long menus continue in a second column (ADPro, MaxonBASIC, Scout). Both verified with new reference probes.

**Version 0.11.34** - Full Fred Fish mass run (Phase 237b closed): all 9943 Fish programs ran on lxa and, for the first time completely, on AmigaOS 3.1 (`doc/sweeps/2026-10-10-fish-massrun.md`). Only 13 programs still crash on lxa alone (was 299). Exception vectors now live in fast RAM as on the 68040 reference, misc.resource exists, foreign library and device code may clobber registers, `GetCC()`, the math libraries' condition codes and `BltBitMap()`'s cost match 3.1, and a stray ILLEGAL instruction is a program crash instead of a silent stop.

**Version 0.11.32** - Corpus apps (Phase 238 closed): all 36 corpus apps now open their windows as on AmigaOS 3.1 - none is rated garbage or untested any more (2 platinum, 15 gold, 19 silver; `doc/sweeps/2026-10-09-sweep.md`). AmiBlitz3 starts (exec's Disable/Enable/Forbid/Permit and semaphore calls keep all registers, as documented), asl.library's screen-mode requester is identical to 3.1's, files are named by their volumes ("System:C", "Ram Disk:T") and the test harnesses get a Workbench laid out like the reference's.

**Version 0.11.31** - Fred Fish compatibility (Phase 237 closed): of the 299 Fish programs that crashed only on lxa, 9 still do (`doc/sweeps/2026-10-09-fish-crashlist.md`). The FPU is reported and complete, low memory and the vector table look like AmigaOS 3.1's, new processes, custom gadgets, input handlers, `InitResident()`, `SuperState()`, `DisplayAlert()`, `PRT:`, the console unit's font and Intuition's View now behave as on the reference, each verified with a probe.

**Version 0.11.30** - Corpus apps (Phase 238): Scout (MUI), Oberon, ADPro, Asm-One, AQB, BTII and SIGMAth reach their windows as on AmigaOS 3.1; memory is laid out as on the reference (2 MB chip plus fast RAM), exec memory pools and memory handlers are complete, and the colorwheel, gradientslider and tapedeck gadgets are ported from AROS.

**Version 0.11.29** - Legacy app items validated on AmigaOS 3.1 (Phase 234): BlitzBasic 2's editor, Cluster2's EXIT button, Directory Opus copying and its palette, and SysInfo's startup now end in reference goldens; blitter shifts and masks fixed.

**Version 0.11.28** - Milestone M2 complete (Phase 222 closed): GELs, copper lists, PaletteExtra, VideoControl, CON: window options, InitResident and library versions now match AmigaOS 3.1; about 60 reference probes and 40 goldens guard the system libraries.

**Version 0.11.27** - BCPL programs run (Phase 239, AROS m68k BCPL support): 1.x C: commands behave as on AmigaOS 3.1. Prefs fidelity (Phase 236): `C:IPrefs` applies `ENV:Sys/*.prefs` (screen mode, fonts, palette, input, locale, overscan, pointer) and lxa's defaults equal 3.1's.

**Version 0.11.26** - Fred Fish compatibility (Phase 237): exec returns sign-extended results and keeps a1/d1 like AmigaOS 3.1 across device I/O, `ParentDir()` stops at assign roots; the mass-run harness now recognises crashes on the reference (Software Failure requester). 241 of the 299 programs that crashed only on lxa now behave as on 3.1 (`doc/sweeps/2026-10-04-fish-crashlist.md`).

**Version 0.11.25** - dos.library conformance (Phase 222a): ReadArgs matches AmigaOS 3.1 over ~180 probe cases, commands read their argument line from `Input()`'s buffer, buffered I/O reads and writes in 3.1's block sizes, CacheControl is complete, and libraries report 3.1's revisions.

**Version 0.11.24** - ROM font fidelity (Phase 225): topaz 8 and a new topaz 9 are generated from a dump of AmigaOS 3.1's fonts and match it glyph for glyph, soft styles included; 15 rendering goldens are now identical to the reference. Fred Fish compatibility (Phase 237): dos.library works with any a6, `OpenLibrary()` compares versions like 3.1, bootstrapped programs get the 3.1 shell's stack and `pr_ReturnAddr`.

**Version 0.11.23** - `C:NewShell`/`C:NewCLI` (WINDOW, FROM), CON: windows are interactive, CON: specifications with an empty title open; the twin runner's lxa side starts programs with non-interactive stdin/stdout like the reference's `RUN >file` (`LXA_STDIO_FILE`): vim 5.3 re-launches itself in its own console window as on AmigaOS 3.1.

**Version 0.11.22** - API conformance (Phase 222d/e/f): Intuition windows, screens, requesters and string gadgets, every GadTools gadget kind and menu layout, locale, keymap (the complete 3.1 usa map), iffparse, icon, diskfont and clipboard.device match AmigaOS 3.1 in 22 new reference probes.

**Version 0.11.21** - Commands start with the AmigaOS 3.1 register convention (D2 = stack size, D3/D4 = arguments, A0 = the caller's buffer, requested stack size at 4(sp)): Lattice 3.03-compiled programs no longer take a false stack overflow - 99 of 299 Fred Fish programs that crashed only on lxa now run.

**Version 0.11.20** - Legacy app tests validated on AmigaOS 3.1 (Phase 224): reference goldens for DPaint, Devpac (incl. typing and Settings), Directory Opus and Typeface (incl. Preview) replace five pixel-count heuristics.

**Version 0.11.19** - console.device no longer takes over the window's IDCMP: as on AmigaOS 3.1 it receives the input events the window's own IDCMP does not request (a window with `IDCMP_RAWKEY` gets the keys, its console none), follows window resizes by itself, and reports the window address in size-window raw events. `raw_events_unit` and the new `idcmp_console` test are validated on the reference; the DPaint startup golden now waits for the 4 s ownership splash.

**Version 0.11.18** - Graphics and layers conformance (Phase 222b/c): lines, areas, flood fill, blits, Text()/TextExtent/TextFit and soft styles, layer ClipRects, damage, backfill hooks and refresh modes match AmigaOS 3.1 in six reference probes. `pr_SegList` is a segment array as on AmigaOS (detaching programs such as Directory Opus find their code at `[3]`).

**Version 0.11.17** - App sweep (Phase 231): every corpus app is launched on lxa and AmigaOS 3.1 with each menu opened; divergences are ranked and clustered, and every cluster seen in two or more apps is owned by a roadmap phase (`doc/sweeps/2026-10-03-sweep.md`).

**Version 0.11.16** - Fred Fish mass run (Phase 232): all 9932 executables from the Fred Fish collection run under lxa without crashing or stalling the emulator itself; crashes inside emulated programs behave like AmigaOS (held task / Guru) and are classified against a real AmigaOS 3.1 run (`doc/sweeps/2026-10-03-fish-massrun.md`).

**Version 0.11.15** - Rendering matches AmigaOS 3.1 (Phase 223): Workbench screen and window chrome, system gadgets, menus, requesters, BOOPSI images and GadTools gadgets are checked pixel-by-pixel against the reference in 15 gallery goldens - the remaining differences are the ROM font's glyphs (Phase 225). API conformance probes for utility/exec/dos (Phase 222a) and fixes for Fred Fish programs (`Open("*")`, CLI stack-size convention).

**Version 0.11.14** - Shell and C: commands match Workbench 3.1 (Phase 221): 11 parity scripts produce identical output on lxa and AmigaOS 3.1; 13 missing commands added (Which, SetDate, Lock, Relabel, IconX, ...). CPU faults now behave like AmigaOS (held tasks, Guru for faulting interrupt code), and several more emulator stalls found by the Fred Fish mass run are fixed.

**Version 0.11.13** - Phase 220 complete: all 236 lxa test programs were run on a real AmigaOS 3.1 system; 197 now produce identical output on both, the rest are justified lxa-only or interactive tests. Hundreds of compatibility fixes across dos, exec, graphics, intuition, gadtools, layers, console and the devices came out of it. Several emulator crashes and stalls found by the Fred Fish mass run are fixed.

**Version 0.11.12** - Reference-validated test programs (Phase 220, in progress): the dos, intuition, gadtools, icon, iffparse and datatypes test programs now produce the same output as on AmigaOS 3.1, with many compatibility fixes in those libraries. CPU exceptions follow the AmigaOS trap convention (a crashed task is held), several emulator crashes found by the Fred Fish mass run are fixed, and `LXA_OVERRIDE` can load a user's real Workbench 3.1 disk library for debugging (Phase 235).

**Version 0.11.11** - App corpus (Phase 230): 36 applications are catalogued in `apps/` with compatibility ratings derived from twin runs against AmigaOS 3.1 (`apps/compat.yaml`, `python3 -m rdd dashboard`). liblxa now reports CPU exceptions (`lxa_get_exception_log`).

**Version 0.11.10** - Relay trace (Phase 233): `LXA_TRACE` logs library calls, and `python3 -m rdd tracediff` finds the first call where lxa and AmigaOS 3.1 differ. dos.library `Close()`/`Seek()` return values now match AmigaOS; the first API probe (utility.library) and reference-captured outputs for 54 test programs are in the suite.

**Version 0.11.9** - RDD loop (Phase 216): `python3 -m rdd loop` twin-runs all scenarios, replays the goldens, clusters divergences by root cause and writes a sweep report (`doc/sweeps/`); skills `rdd-reference` and `compat-sweep`. Milestone M1 (reference oracle) is complete.

**Version 0.11.8** - Reference goldens (Phase 215): `tests/golden/` holds AmigaOS 3.1 snapshot bundles for 6 scenarios; `ctest -L golden` replays them on lxa and fails on any new divergence from the reference.

**Version 0.11.7** - Comparator and report (Phase 214): `python3 -m rdd report` diffs lxa against the reference (Intuition tree, pen-index pixels, palette, text, output) and renders side-by-side composites; reviews are recorded as `findings.yaml` (first review: `doc/findings/`).

**Version 0.11.6** - Twin runner (Phase 213): one YAML scenario (`tests/scenarios/`) runs unchanged on lxa and on real AmigaOS 3.1 (`cd tools && python3 -m rdd run ../tests/scenarios/*.yaml`), producing comparable snapshot bundles from both. The first runs already exposed divergences in Directory Opus and Deluxe Paint V startup.

**Version 0.11.5** - Snapshot bundles (Phase 212): lxa and the real-AmigaOS reference now emit identical artefacts (Intuition tree JSON, pen-index snapshots, Text() logs; format in `doc/rdd-snapshot.md`). `tools/rdd/pylxa.py` drives lxa from Python through the new `liblxa.so`.

**Version 0.11.4** - Reference guest agent (Phase 211): `lxaprobe` runs on the real AmigaOS 3.1 reference machine and, over the serial line, launches programs, waits for windows, dumps the Intuition tree as JSON, takes pen-index snapshots, injects input, hooks `Text()`, traces library calls and lists display modes. The `rtg` reference profile runs Workbench on an 800×600 uaegfx mode.

**Version 0.11.3** - Menu/input scripting (Phase 204): tests select menu entries by path (`lxa_select_menu_path(0, "Project/Save As...")`) using the live MenuStrip geometry, split drags into begin/step/end to inspect state mid-drag, and read the current input qualifier. Completes milestone M0.

**Version 0.11.2** - Reference system builder (Phase 210): `tools/refsys/` builds a fresh AmigaOS 3.1 hard-disk system from the user's Workbench ADFs and boots headless FS-UAE reference instances (A4000/040, warp mode) in about 1.6 s, as the oracle for reference-driven development.

**Version 0.11.1** - Stub telemetry (Phase 203): every stub, partial implementation and empty library vector reports through `LXA_UNIMPLEMENTED`; `lxa.log` summarises which ones a run hit, `lxa --strict-unimplemented` stops at the first stub, and `doc/stub-inventory.md` is the generated work list for the remaining system-library gaps.

**Version 0.11.0** - Deterministic virtual time and measurable coverage (Phases 201–202). Test drivers now run on a deterministic virtual clock (25 MHz virtual CPU, cycle-derived VBlank/timer/DateStamp, idle time skipped): the same scenario produces byte-identical results, the full suite runs in ~22 s (was ~110 s) and passes 20/20 runs under load. `lxa --deterministic` gives the same clock on the command line. `make coverage` (with `-DLXA_COVERAGE=ON`) measures ROM and host line coverage and writes the per-LVO table to `doc/coverage/lvo-coverage.md`.

**Version 0.10.15** - Roadmap & agent-docs reset (Phase 200): new reference-driven roadmap (Phases 200+), AGENTS.md updated for Claude Code with the RDD and clean-room rules, `apps/README.md` documents the manifest requirement.

**Version 0.10.14** - DOpus text-hook test fixture fix (Phase 159c): re-enabled `TextHookCapturesDefaultPageButtonLabels` (formerly `DISABLED_TextHookCapturesKnownDOpusLabels`). Originally scoped as a "BltBitMap glyph-blit hook + glyph atlas detector" phase under the assumption that DOpus button-bank labels rendered via a custom blit path that bypassed `_graphics_Text()`. m68k-amigaos-objdump disassembly of `bin/DOPUS/libs/dopus.library` (per AGENTS.md §6.20) disproved the hypothesis — labels render via standard `graphics.library/Text()` (LVO -60) at file offset `0x4b6e` inside per-button paint helper `0x4a3e`, called from bank-window dispatcher `0x4902`. Root cause was two compounding test-fixture defects: (a) `DOpusTextHookTest` extended `LxaTest` instead of `LxaUITest`, denying it `WaitForEventLoop()`; (b) the bare 600-iter VBlank loop didn't give dopus.library's bank-paint dispatcher time to run. Switched the fixture to `LxaUITest` and adopted the proven `WaitForWindowDrawn + WaitForEventLoop(150) + RunCyclesWithVBlank(600) + flush+settle` sequence used by the working startup smoke test. Hook now captures `DOPUS.1`, `B/R/S/A`, `?/E/F/C/I/Q`, `All`, `Copy`, `Makedir`, `Hunt`, `Run` — every visible label on the default page. `Move`/`Rename` live on additional button pages reached by clicking page-navigation gadgets and are intentionally out of scope. End-of-SetUp screenshot capture added at `/tmp/dopus_text_hook_test.png` for visual triage of future regressions. No new ROM code, no new host API.

**Version 0.10.13** - DirectoryOpus deeper workflows (Phase 159b): four new `dopus_gtest.cpp` interaction tests landed — `ZPathEntryAreaRespondsToClick` (lister-pane click survives without window loss), `ZButtonBankClickPreservesUI` (button-bank click does not crash; window count non-decreasing), `ZProjectMenuFirstItemActivates` (RMB-drag through Project menu Item[0] using `lxa_get_menu_info` for coordinates, ESC-dismiss any popup), and `ZWindowTitleDocumentsDOpusRTAbsence` (pins the "DOPUS.1" title and documents the DOpusRT/Phase 167 dependency for the version+memory string). Phase 159b item 3 (BltBitMap glyph hook to re-enable `DISABLED_TextHookCapturesKnownDOpusLabels`) promoted to its own **Phase 159c** because the implementation requires a glyph atlas detector + glyph→char mapping infrastructure that is multi-day work in its own right. 18/18 DOpus tests pass; full suite 77/77.

**Version 0.10.12** - DirectoryOpus structural characterization (Phase 159).

**Version 0.10.9** - `SetWindowTitles()` title-bar repaint (Phase 158): `_intuition_SetWindowTitles()` now redraws the window frame immediately after changing `window->Title`, so runtime title changes are visible without moving or refreshing the window. New `SetWindowTitles` sample, `setwindowtitles_gtest.cpp`, and DPaint Screen Format title-bar regression coverage.

**Version 0.10.8** - Button / menu accelerator underline (Phase 157): `_graphics_Text()` renders `FSF_UNDERLINED` text with a 1-pixel underline, and GadTools labels now translate accelerator markers into underlined button/menu text. New `text_underline_gtest.cpp` coverage.

**Version 0.10.4** - PROPGADGET recessed track-frame rendering (Phase 152): `_render_gadget()` PROPGADGET branch now draws a 3D recessed frame (shadow pen on top/left, shine pen on bottom/right) on the outer perimeter of every prop gadget that does not opt out via `PROPBORDERLESS`. Frame applies independently of `AUTOKNOB` so custom-knob prop gadgets also receive standard chrome. New `samples/intuition/propgadget.c` and `tests/drivers/propgadget_chrome_gtest.cpp` (7 tests) plus full-suite regression check (74/74 pass).

**Version 0.10.3** - DPaint Screen Format custom-panel refresh validation (Phase 151): tightened `ScreenFormatDialogSectionsContainVisibleContent` to assert the Choose Display Mode custom list contains >200 non-background pixels, the Display Information and Credits headings are visible, and the text hook captures all three semantic headings. This confirms the existing initial `IDCMP_REFRESHWINDOW` path in `OpenWindow()` triggers DPaint's custom panel paint. Targeted DPaint regression passes.

**Version 0.10.2** - `OpenMonitor()` / `CloseMonitor()` + `GfxBase->MonitorList` real implementation (Phase 150b): implemented monitor list initialization and lookup for default/PAL/NTSC monitor specs, added monitor-list coverage, and fixed DPaint Screen Format capture timing after window creation.

**Version 0.10.0** - Deferred-paint trigger / forced full redraw (Phase 149): added `lxa_force_full_redraw()` host API with `EMU_CALL_INT_FORCE_FULL_REDRAW` (3030) — ROM VBlank hook walks FirstScreen→FirstWindow chain and sends `IDCMP_REFRESHWINDOW` to all eligible windows on demand. Fixed `display_read_pixel()` rootless-mode bug: in rootless mode `g_active_display` is NULL so all `CountScreenContent` calls silently returned 0; added fallback that reads from `display_window_t` pixel buffers with correct `host_x/host_y` coordinate translation. Added `lxa_set_active_window()` / `display_set_active_by_index()` API. Re-enabled `MaxonBasicTest.ZMenuDragPixelStability` with corrected scan region. 72/72 pass.

**Version 0.9.32** - Typeface deeper workflows — textfield.gadget integration and Preview window (Phase 147c): root-caused `BGUI_EXTERNAL_GADGET` class failure (ExternalObject wrapping textfield.gadget was NULL because `InitExtClass()` fallback in `libfunc.c` was never reached); fixed by removing orphaned debug kprintfs that masked the control flow — `InitExtClass()` now correctly initialises in-process when the gadget file is absent. With ExternalObject working, `PreviewWndObj` is non-NULL and `WindowOpen` succeeds. Three new Typeface tests: `TextFieldGadgetLoads`, `PreviewWindowOpens`, `ZPreviewWindowHasContent`. 70/72 pass (2 pre-existing: maxonbasic_gtest, dopus_gtest).

**Version 0.9.31** - Typeface window geometry investigation (Phase 147b): root-cause analysis confirmed that 194×138 is the correct BGUI minimum window size for Typeface on a first-run PAL/topaz-8 system. The 280×195 reference came from a saved-prefs state on FS-UAE, not a comparable baseline. Mathematical proof: `Box.Height=138` from Typeface's do-while loop; BGUI WinSize min-width=194 from CharGadget (8 cols × 20px) + PropObject(16) + borders. `WindowGeometryMatchesTarget` test asserts 194×138 ±4px. 72/72 pass.

**Version 0.9.30** - Typeface custom-screen window chrome (Phase 147a): fixed per-screen-type host-window architecture; rootless+Workbench → each child window is its own X11 window; rootless+custom-screen → screen owns one host window with chrome rendered into the screen bitmap. New `WindowChromeIsRendered` test. 72/72 pass.

**Version 0.9.27** - Intuition WZOOM gadget and Devpac border rendering (Phase 145): added `case GTYP_WZOOM:` to `_render_window_frame()` with outlined-rectangle imagery; WZOOM gadget created in `_create_window_sys_gadgets()` when `WFLG_HASZOOM` is set; `WA_Zoom` tag now sets `WFLG_HASZOOM`; `ZipWindow` behavior wired in `_handle_sys_gadget_verify`. New `ZoomWindow` sample. New `devpac_scrollbar_gtest.cpp` (3 tests). 71/71 pass.

**Version 0.9.26** - ProWrite About dialog re-enabled (Phase 140): fixed View-menu drag coordinates (was using Project-menu x+240, now correctly targets View menu at x+396; item y was y+150 hitting Quit, now y+15 for the About item). `DismissWindow` now iterates gadgets in reverse order and clicks the first non-zero-size gadget, correctly targeting ProWrite's OK button (gadget[0], size 60×15). Diagnostic helper tests removed. Full suite 68/68.

**Version 0.9.21** - GadTools submenu pixel test re-enabled (Phase 139): `GadToolsMenuPixelTest.SubmenuHoverDoesNotCorruptLowerMainItems` re-enabled with no code change required; the hang was already resolved by the Phase 132/133 menu compose + backing-store work. Verified stable across 5 consecutive runs. Full suite 68/68.

**Version 0.9.20** - Resize-rendering test reliability fix (Phase 138): re-enabled `GadToolsGadgetsPixelTest.ResizeKeepsSizeGadgetBordersClean`. The size-gadget chrome WAS being re-rendered correctly after a resize — the test simply sampled the screen too early. `_intuition_SizeWindow` updates `Window->Width/Height` *before* invoking `_render_window_frame`, so polling `GetWindowInfo` for the final dimensions is not proof of rendering completion. Replaced the fixed 20-VBlank settle wait with an event-driven loop that polls the size-gadget pixel area until non-background pixels appear (proof that `_render_gadget` for `GTYP_SIZING` has executed). Also reverted a stray `LPRINTF(LOG_INFO)` in `_graphics_Draw` left over from Phase 134 debugging (per AGENTS §6.3). CMakeLists `gadtoolsgadgets_pixels_c_gtest` shard FILTER updated to include the re-enabled test. Full suite 68/68.

**Version 0.9.19** - RunCommand exit-code propagation (Phase 137): `_dos_RunCommand` previously installed `pr_ExitCode`/`pr_ExitData` *after* `_dos_CreateNewProc` had already enqueued the child and yielded to it, so a fast child could call `Exit(rc)` before the runcommand cleanup was wired up — the child's return code was lost and the parent always saw `result == -1`. `_dos_CreateNewProc` now honours the RKRM `NP_ExitCode` / `NP_ExitData` tags and threads a user-supplied exit callback through `lxa_dos_process_exit_cleanup` (so internal teardown still runs first), and `_dos_RunCommand` passes its result-capture callback via those tags atomically as part of process construction. `DosTest.LoadSegRuntime` re-enabled; full suite 68/68.

**Version 0.9.9** - BlitzBasic 2 ted editor deep dive (Phase 135): original blitter/copper hypothesis invalidated by instrumentation — BB2 emits zero blitter and zero copper writes during startup. Real root cause: BB2 opens an "About BlitzBasic 2" requester with garbage requested coordinates (LE=32614, TE=32729) and `WaitPort()`s on its UserPort, blocking the editor until the user clicks "OKEE DOKEE". The pre-existing off-screen clamp in `_intuition_OpenWindow` clipped the requester to a single pixel at (639,255), making the dismiss button unreachable. Fix: when a requested window position would place the window mostly off-screen, recentre it on the screen instead of clipping to the edge. Also: RAWKEY events now route to `IntuitionBase->ActiveWindow` instead of the window under the mouse pointer (real Amiga semantics), so BB2 receives keyboard input correctly after the requester is dismissed. `StartupOpensVisibleIdeWindow` flipped from upper-bound (`<10` non-grey pixels) to lower-bound (`>1000`) assertion. All 10 BB2 driver tests pass; About requester + PROJECT menu render correctly (verified via `tools/screenshot_review.py`).

**Version 0.9.8** - DirectoryOpus button bank rendering (Phase 134): root cause diagnosed via Phase 130 text hook — DOpus renders its main button bank (Copy/Move/Rename/Makedir/Hunt/Run/Comment etc.) via a VBlank-driven timer event that fires ~400 VBlanks after startup, beyond the previous 150-iteration settle window. Fixed by bumping settle to 600 VBlank iterations. `TextHookCapturesKnownDOpusLabels` now asserts specific button-bank label words. All diagnostic LPRINTFs from the previous investigation session cleaned up.

**Version 0.9.7** - Menu double-buffering (Phase 133): `_render_menu_bar()` and `_render_menu_items()` in `lxa_intuition.c` now render into a persistent off-screen compose BitMap and atomic-`BltBitMap` the completed frame to the screen, eliminating pixel flicker during menu drags on ASM-One and MaxonBASIC. `ZMenuFlickerCheck` upgraded to a ±5% pixel-stability assertion; new `ZMenuDragPixelStability` test guards the MaxonBASIC editor area against menu residue. Full suite 67/67 pass.

**Version 0.9.6** - SMART_REFRESH backing store validation (Phase 132): new `BackingStoreTest` sample (`samples/intuition/backingstoretest.c`) drives a dialog-over-window obscure/uncover cycle through three deterministic stages; new `backingstore_gtest.cpp` driver (4 tests) probes pixels in the formerly-obscured region and proves Phase 111's backing store correctly restores SMART_REFRESH content on uncover. Defensive `IS_SMARTREFRESH` skip in `DamageExposedAreas()` removed; apps now receive correct IDCMP_REFRESHWINDOW messages on uncover (matching real Amiga behaviour) without losing pixels. Full suite 67/67 pass.

**Version 0.9.5** - Intuition event log + menu introspection (Phase 131): circular 256-entry event log (`lxa_push_intui_event`, `lxa_drain_intui_events`) records `OpenWindow`/`CloseWindow`/`OpenScreen`/`CloseScreen` events from `lxa_dispatch.c`; `lxa_get_menu_strip()` traverses the emulated Intuition `MenuStrip` linked list to expose menu titles, item names, enabled/checked state, and geometry; `LxaTest::DrainEvents()`, `GetMenuStrip()`, `GetMenuNames()` helpers added to the test framework. Tests in simplemenu, maxonbasic, devpac, and api drivers.

**Version 0.9.4** - Text() interception (Phase 130): `lxa_set_text_hook()` / `lxa_clear_text_hook()` via `EMU_CALL_GFX_TEXT_HOOK`; ROM `_graphics_Text()` fires the hook on every render call; semantic text assertions in api, dopus, and kickpascal drivers.

**Version 0.9.3** - Screen-mode emulation (Phase 128 + Phase 129 partial): display pipeline optimization with dirty-region scanline tracking and SSE2 planar-to-chunky acceleration; ROM-side screen-mode virtualization complete — `g_known_display_ids[]` expanded to 36 ECS entries, `GetDisplayInfoData(DTAG_DIMS)` returns realistic raster ranges, `BestModeIDA()` honours `DIPFMustHave`/`MustNotHave`, `OpenScreenTagList()` accepts RTG-depth requests and maps unknown display IDs to the closest physical mode (Wine strategy). PPaint and FinalWriter validation deferred to Phase 139 (RTG app validation via Picasso96).

**Version 0.9.1** - Memory access fast paths (Phase 127): direct bswap-based 16/32-bit RAM and ROM reads/writes; `__builtin_expect` hints on hot paths.

**Version 0.9.0** - Profiling infrastructure (Phase 126): per-EMU_CALL counters + timing; `--profile` flag; `tools/profile_report.py`; baseline latency tests across six app drivers.

**Version 0.8.90** - `lxa.c` decomposition (Phase 125): 9,960-line monolith split into `lxa_custom.c`, `lxa_dispatch.c`, `lxa_dos_host.c`, `lxa_internal.h`, `lxa_memory.h`; `lxa.c` reduced to ~1,658 lines.

See [roadmap.md](roadmap.md) for detailed status and future plans.

## Known Limitations

- Machine: the A4000/040 of the reference is emulated (68040 with FPU, no MMU; AGA chipset; 2 MB chip, 8 MB fast and 16 MB Zorro III RAM). The 68040 MMU and the A4000 gate arrays (Ramsey, Gary) are not emulated.
- Third-party libraries such as `dopus.library` are not shipped and must be installed on disk in `LIBS:`. Stub disk libraries are provided for `req.library`, `reqtools.library`, `powerpacker.library`, and `arp.library` (apps can OpenLibrary them but all functions return safe failure values).
- RTG: enabled per run (`--rtg`, `LXA_RTG=1`, `config.rtg`). `Picasso96API.library` and `cybergraphics.library` are lxa's own; menus of windows on the 8-bit RTG Workbench still highlight differently from the reference (Phase 256).
- Networking: Not implemented.
- Audio: the four voices are mixed at their real pitch and volume; ADKCON modulation and writes to AUDxDAT are missing.

## Troubleshooting

### "failed to open lxa.rom"

**Solution**: Specify ROM path:
```bash
lxa -r /path/to/lxa.rom myprogram
```

Or install to system location:
```bash
sudo cp build/target/rom/lxa.rom /usr/share/lxa/
```

### Commands not found in Shell

**Solution**: Set system root:
```bash
lxa -s . usr/share/lxa/System/Shell
```

### Case sensitivity issues

lxa handles case-insensitive Amiga paths automatically. If experiencing issues, enable debug mode:
```bash
lxa -d myprogram
```

See documentation for more troubleshooting tips.

## Development

### Running Tests

```bash
ctest --test-dir build --output-on-failure --timeout 60 -j16
```

### Code Coverage

```bash
cmake -S . -B build -DCOVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
cmake --build build --target coverage
firefox build/coverage_report/index.html
```

### Contributing

Contributions welcome! Please:
1. Read [doc/developer-guide.md](doc/developer-guide.md)
2. Write tests for new features (target 100% coverage)
3. Follow coding standards in [AGENTS.md](AGENTS.md)
4. Update documentation



## Project Information

### What is lxa?

lxa (Linux Amiga) is an emulation layer that runs AmigaOS programs on Linux without requiring a full Amiga system. Think of it as **WINE for Amiga** — it translates AmigaOS system calls to Linux equivalents on-the-fly.

The strategic goal is to become a **development platform for Amiga software on Linux**: productivity apps (Wordsworth, Amiga Writer, PageStream), IDEs (Storm C, BlitzBasic 3), and GUI toolkit applications (MUI, ReAction) should all run and be testable on commodity hardware. Because lxa targets OS-compliant applications only, it can use RTG (Retargetable Graphics) via Picasso96 rather than emulating ECS/AGA chip registers — enabling full true-color displays at any resolution.

**How it works:**
- Emulates the Motorola 68000 CPU (via Musashi)
- Implements AmigaOS libraries (exec.library, dos.library, graphics.library, intuition.library, etc.)
- Maps Amiga filesystem calls directly to Linux (WINE-like approach)
- Provides preemptive multitasking and message passing
- RTG display via Picasso96 (`Picasso96API.library`) on SDL2 — no chip-register emulation needed

### Architecture Highlights

- **No hardware emulation** — Direct Linux I/O, no floppy/hard drive emulation
- **RTG-first display** — Picasso96 for true-color at arbitrary resolution; ECS planar modes supported for legacy apps
- **Case-insensitive VFS** — Amiga paths work on Linux filesystem
- **Native performance** — Most operations run at native speed
- **Fully preemptive** — Timer-driven task switching at 50Hz

See [doc/architecture.md](doc/architecture.md) for technical details.

## License

lxa's own code is under the MIT License - see [LICENSE](LICENSE) for details.

Some parts are third-party code under other licences and are **not** MIT licensed: BGUI (`src/bgui/`) and the Regina REXX interpreter that lxa uses for ARexx (`src/regina/`) are under the LGPL. Each such part keeps its original licence in its own directory; [doc/third-party-code.md](doc/third-party-code.md) lists them all.

## Contribution Areas

We welcome contributions! Priority areas:
- **RTG / Picasso96**: the remaining divergences on the RTG Workbench recorded in goldens (Phase 256)
- **GUI toolkits**: MUI and ReAction/ClassAct hosting support (Phases 141–142)
- **Productivity app coverage**: Wordsworth, Amiga Writer, PageStream, Storm C, BlitzBasic 3 drivers
- **AmigaOS library completeness**: filling gaps in existing exec/dos/graphics/intuition implementations
- **Test coverage**: new host-side GTest drivers for untested apps
- Command-line tool enhancements

Please read [doc/developer-guide.md](doc/developer-guide.md) before contributing.

## Acknowledgments

- **Musashi** - 68000 CPU emulator by Karl Stenerud
- **bebbo/amiga-gcc** - m68k AmigaOS cross-compiler
- **AROS** - Open-source AmigaOS implementation (reference)
- AmigaOS community for documentation and support
