# Amiga disk images: lxa-image

`lxa-image` lists and extracts Amiga disk images, so that programs on old
floppies and hard disks can run in lxa from an ordinary host directory. It
only reads the image.

```
lxa-image info IMAGE                      partitions, file systems, volume names
lxa-image ls IMAGE [-p N] [-R] [PATH]     a directory (-R: with subdirectories)
lxa-image extract IMAGE [-p N] [PATH] DEST
```

- **Images**: ADF floppy images (DD and HD), hard disk images with a Rigid
  Disk Block (every partition; `-p N` picks one, counted from 0) and
  single-partition hardfiles without one.
- **File systems**: OFS and FFS, with or without international mode and
  directory caches (`DOS\0` to `DOS\5`). PFS, SFS and long-name FFS
  (`DOS\6`/`DOS\7`) partitions are reported, not read.
- **Non-DOS disks**: a floppy whose boot block is not `DOS` boots its own code
  (most games and demos). `info` says so; lxa runs AmigaOS programs and cannot
  run those.
- **Extraction** writes `DEST/<volume name>` (or `DEST/<drawer>` for PATH).
  Protection bits and comments go where lxa keeps them (extended attributes
  `user.amiga.protection`, `user.amiga.comment`). The file dates are the
  disk's, which are local time. Names keep their Latin-1 bytes; on Windows
  the characters Windows forbids and device names such as `AUX` are stored
  escaped, as lxa itself does, so lxa sees the Amiga name. Hard links become
  copies; soft links are listed and not extracted.

Example: run a program from a floppy image.

```
lxa-image extract "Fish 70.adf" C:\amiga\fish70
lxa --assign FISH=C:\amiga\fish70\AmigaLibDisk70 FISH:Lens/Lens
```

The reader (`src/lxa/lxa_image.c`) is written for lxa from the documented
layouts; it is meant to serve lxa itself later (mounting images as volumes,
roadmap Phase 262). Its test (`tests/image`, CTest `image_tool`) builds OFS,
FFS and RDB images with `tests/image/mkimage.py`.
