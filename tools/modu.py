#!/usr/bin/env python3
"""Beetle Adventure Racing code modules (IFF `FORM MODU`) <-> ELF relocatable objects.

ROM layout: `FORM UVFT` file table at 0x237D0; its UVMO chunk lists module offsets
relative to MODULE_BASE.  Each module is

    FORM <size> MODU
      PAD  4      zero
      COMM 0x28   hdr (interface header size), entry (text offset), text, rodata, data,
                  bss, nrel, tag, stamp, 0
      CODE        text + rodata + data, every section linked at 0
      MDBG 0x20   original object file name, zero padded
      RELA        nrel words (padded to 8 bytes):
                  [31:28] target section 0 text 1 rodata 2 data 3 bss
                  [27:24] patch site 0 text instruction, 9 rodata word, 5 data word
                  [23:22] type: instruction 0 HI16 1 LO16 2 26; word 1
                  [21:0]  offset / 2 inside the patch site's section

Every in-place address in CODE is relative to the start of its target section.
Relocations appear text, data, rodata, each in the object's own relocation order.

Subcommands
  list ROM                         print the module table
  extract ROM OUTDIR               write OUTDIR/<obj>.o for every module plus OUTDIR/modules.json
  pack OBJ OUT --meta JSON --name N [--syms FILE] [--order-ref ROM]
                                   build a module FORM from a relocatable ELF object
  roundtrip ROM                    ROM -> ELF -> FORM for all modules, compare bytes
"""
import argparse, json, os, re, struct, sys

FILE_TABLE = 0x237D0
MODULE_BASE = 0x25FD0

SEC_NAMES = ['.text', '.rodata', '.data', '.bss']
SITE_KIND = {0: 0, 1: 9, 2: 5}          # section index of the patched word -> kind nibble
KIND_SITE = {v: k for k, v in SITE_KIND.items()}
R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_PC16 = 2, 4, 5, 6, 10


# ----------------------------------------------------------------------------------------------
# ROM side

def iff_chunks(data, p, end):
    while p < end:
        tag = data[p:p + 4]
        size, = struct.unpack('>I', data[p + 4:p + 8])
        yield tag.decode('latin1'), p + 8, size
        p += 8 + size + (size & 1)


def module_offsets(rom):
    assert rom[FILE_TABLE:FILE_TABLE + 4] == b'FORM' and rom[FILE_TABLE + 8:FILE_TABLE + 12] == b'UVFT'
    tag, p, size = next(iff_chunks(rom, FILE_TABLE + 12, len(rom)))
    assert tag == 'UVMO'
    return list(struct.unpack('>%dI' % (size // 4), rom[p:p + size]))


class Module:
    def __init__(self, rom, index, rom_offset):
        self.index = index
        self.rom = rom_offset
        assert rom[rom_offset:rom_offset + 4] == b'FORM' and rom[rom_offset + 8:rom_offset + 12] == b'MODU'
        size, = struct.unpack('>I', rom[rom_offset + 4:rom_offset + 8])
        self.form = rom[rom_offset:rom_offset + 8 + size]
        ch = {t: rom[b:b + s] for t, b, s in iff_chunks(rom, rom_offset + 12, rom_offset + 8 + size)}
        self.order = [t for t, b, s in iff_chunks(rom, rom_offset + 12, rom_offset + 8 + size)]
        w = struct.unpack('>10I', ch['COMM'])
        self.hdr, self.entry, self.text_size, self.rodata_size, self.data_size, self.bss_size, nrel = w[:7]
        self.tag = ch['COMM'][0x1C:0x20].decode('latin1')
        self.stamp = w[8]
        self.comm_tail = w[9]
        self.objname = ch['MDBG'].rstrip(b'\0').decode('latin1')
        self.code = ch['CODE']
        self.rela = list(struct.unpack('>%dI' % nrel, ch['RELA'][:4 * nrel]))
        self.pad = ch['PAD ']

    @property
    def name(self):
        return self.objname[:-2] if self.objname.endswith('.o') else self.objname

    def sections(self):
        t, r, d = self.text_size, self.rodata_size, self.data_size
        return [self.code[:t], self.code[t:t + r], self.code[t + r:t + r + d]]

    def meta(self):
        return {'index': self.index, 'tag': self.tag, 'obj': self.objname, 'hdr': self.hdr,
                'entry': self.entry, 'stamp': self.stamp, 'bss': self.bss_size}


def rom_modules(rom):
    return [Module(rom, i, MODULE_BASE + off) for i, off in enumerate(module_offsets(rom))]


def decode_rela(x):
    tgt = x >> 28
    kind = (x >> 24) & 15
    typ = (x >> 22) & 3
    off = (x & 0x3FFFFF) * 2
    site = KIND_SITE[kind]
    if site == 0:
        etype = {0: R_MIPS_HI16, 1: R_MIPS_LO16, 2: R_MIPS_26}[typ]
    else:
        assert typ == 1
        etype = R_MIPS_32
    return site, off, etype, tgt


def encode_rela(site, off, etype, tgt):
    assert off % 2 == 0 and off // 2 < (1 << 22)
    if site == 0:
        typ = {R_MIPS_HI16: 0, R_MIPS_LO16: 1, R_MIPS_26: 2}[etype]
    else:
        assert etype == R_MIPS_32
        typ = 1
    return (tgt << 28) | (SITE_KIND[site] << 24) | (typ << 22) | (off // 2)


# ----------------------------------------------------------------------------------------------
# ELF writer

class StrTab:
    def __init__(self):
        self.data = bytearray(b'\0')
        self.idx = {'': 0}

    def add(self, s):
        if s not in self.idx:
            self.idx[s] = len(self.data)
            self.data += s.encode() + b'\0'
        return self.idx[s]


def write_elf(sections, bss_size, rels, symbols):
    """sections: [text, rodata, data] bytes; rels: {site: [(off, etype, symidx)]};
    symbols: list of (name, value, size, info, shndx) after the four section symbols."""
    shstr = StrTab(); strtab = StrTab()
    # section header order
    names = ['', '.text', '.rodata', '.data', '.bss', '.rel.text', '.rel.rodata', '.rel.data',
             '.symtab', '.strtab', '.shstrtab']
    syms = [(0, 0, 0, 0, 0, 0)]
    for i in range(4):
        syms.append((0, 0, 0, 3, 0, 1 + i))          # STT_SECTION, STB_LOCAL
    local = [s for s in symbols if (s[3] >> 4) == 0]
    glob = [s for s in symbols if (s[3] >> 4) != 0]
    first_global = len(syms) + len(local)
    for nm, val, size, info, shndx in local + glob:
        syms.append((strtab.add(nm), val, size, info, 0, shndx))
    symtab = b''.join(struct.pack('>IIIBBH', *s) for s in syms)
    relsec = []
    for site in range(3):
        relsec.append(b''.join(struct.pack('>II', off, (sym << 8) | et) for off, et, sym in rels.get(site, [])))
    for n in names:
        shstr.add(n)
    body = bytearray(b'\0' * 52)
    offs = {}

    def put(key, blob, align):
        while len(body) % align:
            body.append(0)
        offs[key] = len(body)
        body.extend(blob)
    put('.text', sections[0], 16)
    put('.rodata', sections[1], 16)
    put('.data', sections[2], 16)
    for i, n in enumerate(['.rel.text', '.rel.rodata', '.rel.data']):
        put(n, relsec[i], 4)
    put('.symtab', symtab, 4)
    put('.strtab', bytes(strtab.data), 1)
    put('.shstrtab', bytes(shstr.data), 1)
    while len(body) % 4:
        body.append(0)
    shoff = len(body)
    SHT = {'.text': 1, '.rodata': 1, '.data': 1, '.bss': 8, '.rel.text': 9, '.rel.rodata': 9, '.rel.data': 9,
           '.symtab': 2, '.strtab': 3, '.shstrtab': 3}
    FLG = {'.text': 6, '.rodata': 2, '.data': 3, '.bss': 3}
    shdrs = [b'\0' * 40]
    for i, n in enumerate(names[1:], 1):
        if n == '.bss':
            hdr = (shstr.idx[n], 8, 3, 0, offs['.shstrtab'], bss_size, 0, 0, 16, 0)
        elif n.startswith('.rel.'):
            target = names.index(n[4:])
            blob = relsec[['.rel.text', '.rel.rodata', '.rel.data'].index(n)]
            hdr = (shstr.idx[n], 9, 0, 0, offs[n], len(blob), names.index('.symtab'), target, 4, 8)
        elif n == '.symtab':
            hdr = (shstr.idx[n], 2, 0, 0, offs[n], len(symtab), names.index('.strtab'), first_global, 4, 16)
        elif n in ('.strtab', '.shstrtab'):
            blob = strtab.data if n == '.strtab' else shstr.data
            hdr = (shstr.idx[n], 3, 0, 0, offs[n], len(blob), 0, 0, 1, 0)
        else:
            sz = len(sections[['.text', '.rodata', '.data'].index(n)])
            hdr = (shstr.idx[n], SHT[n], FLG[n], 0, offs[n], sz, 0, 0, 16, 0)
        shdrs.append(struct.pack('>10I', *hdr))
    body.extend(b''.join(shdrs))
    ident = b'\x7fELF\x01\x02\x01' + b'\0' * 9
    ehdr = ident + struct.pack('>HHIIIIIHHHHHH', 1, 8, 1, 0, 0, shoff, 0x10000000, 52, 0, 0, 40,
                               len(names), names.index('.shstrtab'))
    body[:52] = ehdr
    return bytes(body)


def module_to_elf(m, func_starts=None):
    """Synthetic object: sections as stored, relocations from RELA against section symbols."""
    rels = {0: [], 1: [], 2: []}
    for x in m.rela:
        site, off, et, tgt = decode_rela(x)
        rels[site].append((off, et, 1 + tgt))
    symbols = []
    for off, size in (func_starts or []):
        symbols.append(('func_%s_%05X' % (m.tag, off), off, size, (1 << 4) | 2, 1))
    return write_elf(m.sections(), m.bss_size, rels, symbols)


# ----------------------------------------------------------------------------------------------
# ELF reader + packer

class Elf:
    def __init__(self, blob):
        self.b = blob
        assert blob[:4] == b'\x7fELF' and blob[5] == 2
        shoff, = struct.unpack('>I', blob[0x20:0x24])
        shentsize, shnum, shstrndx = struct.unpack('>HHH', blob[0x2E:0x34])
        self.sh = [struct.unpack('>10I', blob[shoff + i * shentsize: shoff + i * shentsize + 40]) for i in range(shnum)]
        st = self.sh[shstrndx]
        self.names = [self._str(st, s[0]) for s in self.sh]
        self.symtab_idx = next(i for i, s in enumerate(self.sh) if s[1] == 2)
        symsh = self.sh[self.symtab_idx]
        strsh = self.sh[symsh[6]]
        self.syms = []
        for k in range(symsh[5] // 16):
            nm, val, size, info, oth, shndx = struct.unpack('>IIIBBH', blob[symsh[4] + 16 * k: symsh[4] + 16 * k + 16])
            self.syms.append((self._str(strsh, nm), val, size, info, shndx))

    def _str(self, sec, off):
        p = sec[4] + off
        return self.b[p:self.b.index(b'\0', p)].decode('latin1')

    def section(self, name):
        if name not in self.names:
            return None
        return self.names.index(name)

    def data(self, idx):
        s = self.sh[idx]
        return bytearray(self.b[s[4]:s[4] + s[5]]) if s[1] != 8 else bytearray()

    def size(self, idx):
        return self.sh[idx][5]

    def rels(self, target_idx):
        for i, s in enumerate(self.sh):
            if s[1] == 9 and s[7] == target_idx:
                for k in range(s[5] // 8):
                    off, info = struct.unpack('>II', self.b[s[4] + 8 * k: s[4] + 8 * k + 8])
                    yield off, info & 0xFF, info >> 8
            if s[1] == 4 and s[7] == target_idx:
                raise ValueError('RELA sections are not supported')


def read_syms_file(path):
    """`name = 0xADDR;` lines (linker script style) or `name 0xADDR` pairs."""
    out = {}
    for line in open(path):
        line = line.split('//')[0].strip().rstrip(';')
        if not line:
            continue
        if '=' in line:
            n, v = [x.strip() for x in line.split('=', 1)]
        else:
            n, v = line.split()[:2]
        out[n] = int(v, 0)
    return out


def pack(elf_blob, meta, boot_syms=None, order_ref=None):
    """Link an object into a MODU form.  Every relocation against a symbol defined in the
    object becomes section-relative (in place) plus a RELA entry; every undefined symbol is
    resolved from boot_syms (absolute, no RELA entry)."""
    e = Elf(elf_blob)
    sec_idx = [e.section(n) for n in SEC_NAMES]
    secs = [e.data(i) if i is not None else bytearray() for i in sec_idx[:3]]
    bss_size = e.size(sec_idx[3]) if sec_idx[3] is not None else 0
    shndx_to_sec = {i: k for k, i in enumerate(sec_idx) if i is not None}
    boot_syms = boot_syms or {}

    def target_of(symidx):
        nm, val, size, info, shndx = e.syms[symidx]
        if shndx in shndx_to_sec:
            return shndx_to_sec[shndx], val
        if shndx == 0:
            if nm in boot_syms:
                return None, boot_syms[nm]
            mt = re.match(r'^(?:D|func)_([0-9A-F]{8})$', nm)
            if mt:                                   # address-named boot symbol
                return None, int(mt.group(1), 16)
            raise KeyError('undefined symbol %s' % nm)
        if shndx == 0xFFF1:                      # SHN_ABS
            return None, val
        raise ValueError('symbol %s in unsupported section %d (%s)' % (nm, shndx, e.names[shndx]))

    entries = []
    for site in range(3):
        if sec_idx[site] is None:
            continue
        buf = secs[site]
        rl = list(e.rels(sec_idx[site]))
        k = 0
        while k < len(rl):
            off, et, sym = rl[k]
            if et == R_MIPS_HI16:
                # AHL: the addend is (HI << 16) + (s16)LO of the next LO16 against the same symbol
                j = k + 1
                while j < len(rl) and not (rl[j][1] == R_MIPS_LO16 and rl[j][2] == sym):
                    j += 1
                hi_ins, = struct.unpack('>I', buf[off:off + 4])
                # no LO16 against the same symbol: the high half alone carries the addend
                lo_ins = struct.unpack('>I', buf[rl[j][0]:rl[j][0] + 4])[0] if j < len(rl) else 0
                ahl = ((hi_ins & 0xFFFF) << 16) + struct.unpack('>h', struct.pack('>H', lo_ins & 0xFFFF))[0]
                tsec, sval = target_of(sym)
                v = (sval + ahl) & 0xFFFFFFFF
                struct.pack_into('>I', buf, off, (hi_ins & 0xFFFF0000) | (((v + 0x8000) >> 16) & 0xFFFF))
                if tsec is not None:
                    entries.append((site, off, et, tsec))
                k += 1
                continue
            ins, = struct.unpack('>I', buf[off:off + 4])
            tsec, sval = target_of(sym)
            if et == R_MIPS_LO16:
                a = struct.unpack('>h', struct.pack('>H', ins & 0xFFFF))[0]
                v = (sval + a) & 0xFFFFFFFF
                struct.pack_into('>I', buf, off, (ins & 0xFFFF0000) | (v & 0xFFFF))
            elif et == R_MIPS_26:
                a = (ins & 0x3FFFFFF) << 2
                v = (sval + a) & 0x0FFFFFFF if tsec is not None else (sval + a)
                struct.pack_into('>I', buf, off, (ins & 0xFC000000) | ((v >> 2) & 0x3FFFFFF))
            elif et == R_MIPS_32:
                v = (sval + ins) & 0xFFFFFFFF
                struct.pack_into('>I', buf, off, v)
            elif et == R_MIPS_PC16:
                # branch to a global label in the same section: resolve here, nothing to emit
                if tsec != site:
                    raise ValueError('PC16 across sections at %s+%x' % (SEC_NAMES[site], off))
                a = struct.unpack('>h', struct.pack('>H', ins & 0xFFFF))[0] << 2
                v = (sval + a - off) >> 2
                struct.pack_into('>I', buf, off, (ins & 0xFFFF0000) | (v & 0xFFFF))
                k += 1
                continue
            else:
                raise ValueError('relocation type %d at %s+%x' % (et, SEC_NAMES[site], off))
            if tsec is not None:
                entries.append((site, off, et, tsec))
            k += 1
    # IDO pads every section to 16; keep what the object says
    rela = [encode_rela(*x) for x in entries]
    site_order = {0: 0, 2: 1, 1: 2}                   # text, data, rodata
    if order_ref is not None:
        pos = {x: i for i, x in enumerate(order_ref)}
        missing = [x for x in rela if x not in pos]
        if missing or len(set(rela)) != len(rela):
            raise ValueError('relocation set differs from the reference (%d not in reference)' % len(missing))
        rela.sort(key=lambda x: pos[x])
    else:
        rela.sort(key=lambda x: site_order[KIND_SITE[(x >> 24) & 15]])   # stable: object order inside a site
    text, rodata, data = (bytes(s) for s in secs)
    tagb = meta['tag'].encode('latin1')
    assert len(tagb) == 4
    comm = struct.pack('>7I', meta['hdr'], meta['entry'], len(text), len(rodata), len(data), bss_size, len(rela)) \
        + tagb + struct.pack('>II', meta['stamp'], 0)
    mdbg = meta['obj'].encode('latin1')
    mdbg = mdbg + b'\0' * (0x20 - len(mdbg))
    relb = b''.join(struct.pack('>I', x) for x in rela)
    relb += b'\0' * (-len(relb) % 8)

    def chunk(tag, blob):
        return tag.encode() + struct.pack('>I', len(blob)) + blob + (b'\0' if len(blob) & 1 else b'')
    body = b'MODU' + chunk('PAD ', b'\0' * 4) + chunk('COMM', comm) + chunk('CODE', text + rodata + data) \
        + chunk('MDBG', mdbg) + chunk('RELA', relb)
    return b'FORM' + struct.pack('>I', len(body)) + body


# ----------------------------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    p = sp.add_parser('list'); p.add_argument('rom')
    p = sp.add_parser('extract'); p.add_argument('rom'); p.add_argument('outdir')
    p = sp.add_parser('pack'); p.add_argument('obj'); p.add_argument('out')
    p.add_argument('--meta', required=True); p.add_argument('--name', required=True)
    p.add_argument('--syms'); p.add_argument('--order-ref', help='ROM to borrow relocation order from')
    p = sp.add_parser('roundtrip'); p.add_argument('rom')
    a = ap.parse_args()
    if a.cmd == 'list':
        rom = open(a.rom, 'rb').read()
        for m in rom_modules(rom):
            print('%3d %06X %-4s %-22s text %6X rodata %5X data %5X bss %5X rel %4d hdr %3X entry %4X' % (
                m.index, m.rom, m.tag, m.objname, m.text_size, m.rodata_size, m.data_size, m.bss_size,
                len(m.rela), m.hdr, m.entry))
    elif a.cmd == 'extract':
        rom = open(a.rom, 'rb').read()
        os.makedirs(a.outdir, exist_ok=True)
        metas = []
        for m in rom_modules(rom):
            open(os.path.join(a.outdir, m.name + '.o'), 'wb').write(module_to_elf(m))
            metas.append(dict(m.meta(), name=m.name, rom=m.rom, size=len(m.form)))
        json.dump(metas, open(os.path.join(a.outdir, 'modules.json'), 'w'), indent=1)
    elif a.cmd == 'pack':
        metas = {x['name']: x for x in json.load(open(a.meta))}
        meta = metas[a.name]
        syms = read_syms_file(a.syms) if a.syms else None
        ref = None
        if a.order_ref:
            rom = open(a.order_ref, 'rb').read()
            ref = next(m for m in rom_modules(rom) if m.name == a.name).rela
        open(a.out, 'wb').write(pack(open(a.obj, 'rb').read(), meta, syms, ref))
    elif a.cmd == 'roundtrip':
        rom = open(a.rom, 'rb').read()
        bad = 0
        for m in rom_modules(rom):
            assert m.order == ['PAD ', 'COMM', 'CODE', 'MDBG', 'RELA'] and m.pad == b'\0' * 4 and m.comm_tail == 0
            out = pack(module_to_elf(m), m.meta())
            if out != m.form:
                bad += 1
                print('MISMATCH %s' % m.name)
        print('%d modules, %d mismatches' % (len(rom_modules(rom)), bad))
        sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
