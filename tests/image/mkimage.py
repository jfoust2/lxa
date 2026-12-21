"""Build small Amiga disk images for the lxa-image tests.

An OFS or FFS volume (DOS\\0 / DOS\\1) with files, a directory, a file
large enough to need extension blocks, a comment, protection bits, a hard
link and a soft link; as an 880 KB floppy image or inside a hard disk
image with a Rigid Disk Block.  Besides what a reader needs there is one
allocation bitmap block, so that other tools accept the images too.
"""
import struct

BS = 512
N = BS // 4
HT = N - 56                       # 72 hash slots
T_HEADER, T_DATA, T_LIST = 2, 8, 16
ST_ROOT, ST_USERDIR, ST_SOFTLINK, ST_FILE, ST_LINKFILE = 1, 2, 3, -3, -4


def upper(c, intl=False):
    if 97 <= c <= 122 or (intl and 224 <= c <= 254 and c != 247):
        return c - 32
    return c


def hash_name(name):
    h = len(name)
    for c in name:
        h = (h * 13 + upper(c)) & 0x7FF
    return h % HT


def checksum(block):
    longs = list(struct.unpack(">%dI" % N, block))
    longs[5] = 0
    return (-sum(longs)) & 0xFFFFFFFF


class Volume:
    """blocks of one partition, numbered from its start"""

    def __init__(self, name, nblocks=1760, ffs=False, reserved=2):
        self.ffs, self.n = ffs, nblocks
        self.blocks = {}
        self.root = (nblocks - 1 + reserved) // 2
        self.next = self.root + 1
        self.dirs = {self.root: [0] * HT}
        self.date = (5000, 600, 100)                  # 1991-09-09 10:00:02
        self.boot = b"DOS" + bytes([1 if ffs else 0]) + bytes(BS * 2 - 4)
        self.meta = {self.root: dict(type=ST_ROOT, name=name, parent=0)}

    def alloc(self):
        b = self.next
        self.next += 1
        return b

    def _header(self, blk, info, table, high_seq=0, first=0, ext=0, nchain=0):
        L = [0] * N
        L[0], L[1], L[2], L[4] = T_HEADER, blk, high_seq, first
        if info["type"] == ST_ROOT:
            L[3] = HT
            L[N - 50] = 0xFFFFFFFF                    # bitmap valid
            L[N - 49] = self.bitmap
        for i, v in enumerate(table):
            L[6 + i] = v
        L[N - 48] = info.get("prot", 0)
        L[N - 47] = info.get("size", 0)
        L[N - 23], L[N - 22], L[N - 21] = info.get("date", self.date)
        L[N - 11] = info.get("real", 0)
        L[N - 4], L[N - 3], L[N - 2] = nchain, info["parent"], ext
        L[N - 1] = info["type"] & 0xFFFFFFFF
        b = bytearray(struct.pack(">%dI" % N, *L))
        c = info.get("comment", "").encode("latin-1")
        b[BS - 184:BS - 184 + 1 + len(c)] = bytes([len(c)]) + c
        nm = info["name"].encode("latin-1")
        b[BS - 80:BS - 80 + 1 + len(nm)] = bytes([len(nm)]) + nm
        if info["type"] == ST_SOFTLINK:
            t = info["link"].encode("latin-1") + b"\0"
            b[24:24 + len(t)] = t
        return b

    def _add(self, parent, info):
        blk = self.alloc()
        info["parent"] = parent
        self.meta[blk] = info
        slot = hash_name(info["name"].encode("latin-1"))
        table = self.dirs[parent]
        info["chain"] = table[slot]                   # new entries go first
        table[slot] = blk
        return blk

    def mkdir(self, parent, name, **kw):
        blk = self._add(parent, dict(type=ST_USERDIR, name=name, **kw))
        self.dirs[blk] = [0] * HT
        return blk

    def link(self, parent, name, target):
        return self._add(parent, dict(type=ST_LINKFILE, name=name, real=target))

    def softlink(self, parent, name, path):
        return self._add(parent, dict(type=ST_SOFTLINK, name=name, link=path))

    def file(self, parent, name, data, **kw):
        blk = self._add(parent, dict(type=ST_FILE, name=name, size=len(data), **kw))
        per = BS if self.ffs else BS - 24
        chunks = [data[i:i + per] for i in range(0, len(data), per)]
        dblocks = [self.alloc() for _ in chunks]
        for i, (d, c) in enumerate(zip(dblocks, chunks)):
            if self.ffs:
                self.blocks[d] = c.ljust(BS, b"\0")
            else:
                nxt = dblocks[i + 1] if i + 1 < len(dblocks) else 0
                L = [T_DATA, blk, i + 1, len(c), nxt, 0]
                b = bytearray(struct.pack(">6I", *L) + c.ljust(BS - 24, b"\0"))
                struct.pack_into(">I", b, 20, checksum(bytes(b)))
                self.blocks[d] = bytes(b)
        self.meta[blk]["data"] = dblocks
        return blk

    def build(self):
        self.bitmap = self.alloc()
        for blk, info in self.meta.items():
            if info["type"] in (ST_ROOT, ST_USERDIR):
                table = self.dirs[blk]
                b = self._header(blk, info, table, nchain=info.get("chain", 0))
            elif info["type"] == ST_FILE:
                d = info["data"]
                groups = [d[i:i + HT] for i in range(0, len(d), HT)] or [[]]
                exts = [self.alloc() for _ in groups[1:]]
                tab = [0] * (HT - len(groups[0])) + list(reversed(groups[0]))
                b = self._header(blk, info, tab, high_seq=len(groups[0]),
                                 first=d[0] if d else 0, ext=exts[0] if exts else 0,
                                 nchain=info["chain"])
                for i, (e, g) in enumerate(zip(exts, groups[1:])):
                    L = [0] * N
                    L[0], L[1], L[2] = T_LIST, e, len(g)
                    for j, v in enumerate([0] * (HT - len(g)) + list(reversed(g))):
                        L[6 + j] = v
                    L[N - 3], L[N - 2] = blk, exts[i + 1] if i + 1 < len(exts) else 0
                    L[N - 1] = ST_FILE & 0xFFFFFFFF
                    eb = bytearray(struct.pack(">%dI" % N, *L))
                    struct.pack_into(">I", eb, 20, checksum(bytes(eb)))
                    self.blocks[e] = bytes(eb)
            else:
                b = self._header(blk, info, [], nchain=info["chain"])
            b = bytearray(b)
            struct.pack_into(">I", b, 20, checksum(bytes(b)))
            self.blocks[blk] = bytes(b)
        # allocation bitmap (1 = free), from the first block after the boot blocks
        used = set(self.blocks) | {self.bitmap}
        bits = [0] * (N - 1)
        for blk in range(2, self.n):
            if blk not in used:
                i = blk - 2
                bits[i // 32] |= 1 << (i % 32)
        bm = bytearray(struct.pack(">%dI" % N, 0, *bits))
        struct.pack_into(">I", bm, 0, (-sum(bits)) & 0xFFFFFFFF)
        self.blocks[self.bitmap] = bytes(bm)
        img = bytearray(self.n * BS)
        img[0:len(self.boot)] = self.boot
        for blk, b in self.blocks.items():
            img[blk * BS:(blk + 1) * BS] = b
        return bytes(img)


def sample(ffs=False, name="TestDisk"):
    """the volume the tests extract; returns (Volume, expected files)"""
    v = Volume(name, ffs=ffs)
    big = bytes((i * 7 + i // 300) & 0xFF for i in range(40000))   # > 72 blocks: extension block
    files = {
        "Readme": b"Hello from an Amiga disk.\n",
        "C/Tool": b"\0\0\x03\xf3" + bytes(range(256)) * 3,
        "C/Big": big,
        "Empty": b"",
    }
    c = v.mkdir(v.root, "C")
    v.file(v.root, "Readme", files["Readme"], comment="the first file", prot=0x10)
    t = v.file(c, "Tool", files["C/Tool"], prot=0x40 | 0x04)          # s, write forbidden
    v.file(c, "Big", big)
    v.file(v.root, "Empty", b"")
    v.link(v.root, "ToolLink", t)
    v.softlink(v.root, "Soft", "TestDisk:C/Tool")
    files["ToolLink"] = files["C/Tool"]
    return v, files


def rdb_image(volume_bytes, part_name="DH0", heads=1, secs=32, lowcyl=2):
    """a hard disk image: RDSK at block 0, one PART at block 1"""
    cyls = len(volume_bytes) // (heads * secs * BS)
    img = bytearray((lowcyl + cyls) * heads * secs * BS)
    rdsk = [0] * 64
    rdsk[0] = 0x5244534B                              # RDSK
    rdsk[1] = 64
    rdsk[4] = BS
    rdsk[6] = 0xFFFFFFFF                              # no bad blocks
    rdsk[7] = 1                                       # partition list
    rdsk[8] = rdsk[9] = 0xFFFFFFFF
    b = bytearray(struct.pack(">64I", *rdsk) + bytes(BS - 256))
    struct.pack_into(">I", b, 8, (-sum(struct.unpack(">64I", b[:256]))) & 0xFFFFFFFF)
    img[0:BS] = b
    part = [0] * 64
    part[0] = 0x50415254                              # PART
    part[1] = 64
    part[4] = 0xFFFFFFFF                              # no next
    p = bytearray(struct.pack(">64I", *part))
    nm = part_name.encode()
    p[36:37 + len(nm)] = bytes([len(nm)]) + nm
    env = [16, 128, 0, heads, 1, secs, 2, 0, 0, lowcyl, lowcyl + cyls - 1, 30, 0, 0xFFFFFF,
           0x7FFFFFFE, 0, struct.unpack(">I", volume_bytes[:4])[0]]
    p[128:128 + 4 * len(env)] = struct.pack(">%dI" % len(env), *env)
    struct.pack_into(">I", p, 8, (-sum(struct.unpack(">64I", bytes(p[:256])))) & 0xFFFFFFFF)
    img[BS:BS + 256] = p
    start = lowcyl * heads * secs * BS
    img[start:start + len(volume_bytes)] = volume_bytes
    return bytes(img)
