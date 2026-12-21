# Fred Fish sample - 12 disks on the Windows build (2026-12-20)

A random sample of twelve Fred Fish disks (53, 120, 216, 334, 340, 470, 581, 628, 733, 818, 923, 951;
110 executables) run on the native Windows build of lxa in classic mode (`LXA_CLASSIC=1`), each without
input for about 12 emulated seconds. Programs that did not exit cleanly or open a window were compared
with AmigaOS 3.1 (Copperline, A4000) by their output and return code. Each program that opened a window
was also screenshotted 15 s after start on both systems: 31 programs, once each where several disks carry
the same program (MuchMore, less).

The 3.1 side was booted with the standard environment of the Workbench Startup-Sequence (ENV:, CLIPS:,
LOCALE:, IPrefs); without ENV:, six programs stop on 3.1 at a "Please insert volume ENV" requester.

## Outcome on lxa

| status | programs |
|---|---|
| window open | 46 |
| exit 0 | 34 |
| exit 1-20 (usage message, missing argument or file) | 14 |
| running without a window (spool-handler, Sushi) | 2 |
| exit -1 (font files run as programs) | 2 |
| exit with a non-0..20 code (VirusX/kv returns D0 unset, on 3.1 as well) | 1 |

The non-zero exits are usage messages or missing files. Five were compared with 3.1 by output and return
code: Arp break and chmod (1), MagicClip (20, "failed!" on both), VirusX/kv (D0 is garbage on both) and
`c/lha` (20 on lxa; on 3.1 its usage text paused at "Press any key", the same program behaviour).

## Fixed

| fix | test | Fish program |
|---|---|---|
| ciaa/ciab.resource: one struct IntVector per ICR bit at offset 64 (iv_Node = owner), lib_PosSize 136; the vectors 3.1's timer.device, keyboard.device, graphics.library and disk.resource hold after boot are taken | probe `exec/ciavectors` | StopWatch (581) read ciab.resource+72 and reported "Timer-Resource occupied" |
| asl file requester without a drawer lists the current directory | `FileReqCwdTest.EmptyDrawerListsCurrentDirectory` | MuchMore (470 ...) showed an empty list |
| liblxa with `realtime_clock`: an idle pass hands a VBlank that came due to the caller at once (Amiga time ran about 5 times slower than the wall clock after the first busy frames: `Wait 2` took 10 s) | `RealtimeClockTest.OneFrameStepsKeepPace` | - |

## Differences that are not lxa bugs

- Eleven 1.x-era programs (Hoser, EgyptianRun, BackDrop, C64Emul, Cloud, VirusX, Aegis player, vc,
  FileLocator, StripANSI_WB, UUCoderWin) open nothing within 15 s on the A4000/68040 reference but run
  on lxa's classic (68000) machine. Not investigated on the reference; the likely cause is the 68040 or
  AGA machine, not lxa.
- `less` (disk 120) shows a black screen on 3.1, its window on lxa.

## Residue

- MuchMore's asl file requester: lxa draws its own simplified requester (no Volumes/Parent buttons, no
  sizes and dates) - roadmap Phase 258.

## Second sample: 12 early disks (2026-12-21)

Disks 20, 23, 26, 37, 41, 70, 95, 119, 141, 157, 189 and 198 (random, 1986-1989), 102 hunk files
run the same way on the Windows build, after the fixes of `exec/fpu`, `exec/scratchregs` and
`dos/exall`:

| status | count |
|---|---|
| window open | 34 |
| exit 0 | 32 |
| exit 1-40 (usage message, missing argument or file) | 18 |
| CPU exception | 13 |
| running without a window (Mackie, lrecv, cpuhog, GOMF) | 4 |
| exit with a non-0..40 code (DiskSalv) | 1 |

None of the CPU exceptions is an lxa bug:

- `c/less` (6 disks, 3 builds) jumps to address 0 after opening its RAW: window; on 3.1 (Copperline
  A4000) it ends in "Software Failure 8000 0006" too.
- SetKey's `clikeys`, `edkeys` and `zorkkeys` (disk 70) are keymaps SetKeyDemo loads, not programs.
- GOMF's `Err3` and `Hey!` (disk 95) are the crash demonstrations of a guru catcher.
- `PortHandler` (disk 20) is a DOS handler; `MultiTasking/example.manx` needs its partner program
  ("Can't find SUB_PORT.").
