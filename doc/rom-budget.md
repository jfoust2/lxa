# ROM budget

lxa's ROM sits where Kickstart sits, at `$F80000`, and has the same 512 kB
(`ROM_SIZE` in `src/lxa/lxa_internal.h`, `rom.ld`). The last 20 bytes are the
trailer (`romfinish.py`), which prints the free space on every build:

    romfinish: 498580 bytes of ROM code, 25688 bytes free

When the code no longer fits, the build stops in `romfinish.py` or in the
linker (`region 'rom' overflowed`).

## Where the space goes

Measured 2026-12-21 (bebbo m68k-amigaos-gcc, `-march=68020`,
`-fno-inline-small-functions`): `.text` + `.data` of each object at `-O2` and
at `-Os`. Together with `romhdr.s` and `exceptions.s` (1.5 kB) they are the whole ROM.

| source | -O2 | -Os | saved |
|---|---:|---:|---:|
| `lxa_intuition.c` | 98192 | 83684 | 14508 |
| `lxa_graphics.c` | 74496 | 60896 | 13600 |
| `lxa_dos.c` | 65120 | 54864 | 10256 |
| `lxa_gadtools.c` | 35220 | 28572 | 6648 |
| `exec.c` | 28984 | 25120 | 3864 |
| `lxa_asl.c` | 21044 | 17464 | 3580 |
| `lxa_images.c` | 20796 | 19008 | 1788 |
| `lxa_dev_console.c` | 19128 | 16588 | 2540 |
| `lxa_diskfont.c` | 16364 | 14284 | 2080 |
| `lxa_locale.c` | 15588 | 12288 | 3300 |
| `lxa_icon.c` | 13368 | 11784 | 1584 |
| `lxa_layers.c` | 12572 | 10684 | 1888 |
| `bcpl/bcpl_globals.c` | 10036 | 9328 | 708 |
| `lxa_workbench.c` | 9580 | 8292 | 1288 |
| `lxa_commodities.c` | 8488 | 7636 | 852 |
| `lxa_iffparse.c` | 7828 | 6932 | 896 |
| `lxa_utility.c` | 6828 | 6024 | 804 |
| `util.c` | 6524 | 4268 | 2256 |
| remaining devices (audio, scsi, serial, narrator, clipboard, parallel, trackdisk, gameport, printer, ramdrive, timer, input, keyboard) | 35472 | 29876 | 5596 |
| remaining libraries (keymap, expansion, math*, translator, bcpl_cli, bcpl_entry.S, amath) | 17020 | 15936 | 1084 |
| **all compiled sources** | **522648** | **443528** | **79120** |

## Steps, in order

1. **Done: `-Os` for code outside the hot paths** (`LXA_ROM_COLD_SOURCES` in
   `src/rom/CMakeLists.txt`): asl, locale, diskfont, icon, workbench,
   commodities, iffparse, expansion, gadtools and the rarely used devices.
   25.6 kB freed. The suite fails exactly the same tests before and after,
   and tests run alone take the same time (`ref_expected_outputs_0`,
   `dos_gtest`, three runs each).
2. **Begun (asl.library, 0.17.9; iffparse.library, 0.17.25): move libraries that AmigaOS 3.1 loads from disk out of the ROM**,
   with `add_disk_library()` (`sys/CMakeLists.txt`, AGENTS.md §6.9). On 3.1
   these are not in Kickstart: asl, iffparse, diskfont, locale, commodities,
   mathtrans, mathieeedoubbas/trans, translator, and the printer, parallel,
   serial, clipboard and narrator devices. asl, locale, diskfont, iffparse and
   commodities alone are about 59 kB at `-Os`. They then
   exist as files in `LIBS:`, as on 3.1. asl went first, because the ROM with
   3.1's file requester was 8,352 bytes too large; iffparse followed when it was
   332 bytes too large. Version 0.17.25 has 6,028 bytes free. Devices need
   a `DEVS:` loader first. Interactions to check: library override mode
   (§6.26) and the stub inventory.
3. **Last resort: `-Os` for hot code.** intuition, graphics and dos would give
   38 kB more, at an emulated-time cost on every program; measure it
   (§6.6) before doing it.
4. **Not recommended:** a second ROM region. Real machines had one at
   `$E00000` (CDTV and CD32 extended ROMs), but programs that scan memory or
   check for those ROMs would see it.

Rewriting C in assembler saves the least for the effort.
