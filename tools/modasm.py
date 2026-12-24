#!/usr/bin/env python3
"""Disassemble Beetle Adventure Racing code modules into GNU as source.

Symbolization is exact for module-internal references because RELA lists every one of
them.  References into the boot segment carry no relocation in the ROM; they are found
by pairing `lui` (0x8000..0x8003) with the following %lo user of the same register and
written as %hi/%lo of an undefined symbol that tools/modu.py resolves when packing.

Names: functions `func_<TAG>_<OFF>`, labels `.L<TAG>_<OFF>`, data `D_<TAG>_<S><OFF>`
with S = R (rodata), D (data), B (bss); boot symbols `D_<ADDR>` / `func_<ADDR>`.

usage: modasm.py ROM OUTDIR [--only NAME ...]
writes OUTDIR/<obj>.s for each module and OUTDIR/boot_refs.txt (every boot symbol used)
"""
import argparse, os, struct, sys
import rabbitizer

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modu

rabbitizer.config.pseudos_enablePseudos = False
rabbitizer.config.regNames_fprAbiNames = rabbitizer.Abi.NUMERIC
rabbitizer.config.misc_opcodeLJust = 11
rabbitizer.config.regNames_userFpcCsr = False

BOOT_LO, BOOT_HI = 0x80000000, 0x80040000
SECN = ['text', 'rodata', 'data', 'bss']
SECL = ['T', 'R', 'D', 'B']


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


class ModuleAsm:
    def __init__(self, m):
        self.m = m
        self.tag = m.tag
        self.secs = m.sections()
        self.words = list(struct.unpack('>%dI' % (m.text_size // 4), self.secs[0]))
        # relocation lookup: (site, off) -> (etype, tgt)
        self.rel = {}
        for x in m.rela:
            site, off, et, tgt = modu.decode_rela(x)
            self.rel[(site, off)] = (et, tgt)
        self.boot_refs = {}

    # --- analysis ------------------------------------------------------------------------
    def value_at(self, site, off, et):
        """section-relative target of the relocation at (site, off)."""
        if et == modu.R_MIPS_32:
            return struct.unpack('>I', self.secs[site][off:off + 4])[0]
        w = self.words[off // 4]
        if et == modu.R_MIPS_26:
            return (w & 0x3FFFFFF) << 2
        if et == modu.R_MIPS_LO16:
            return None
        return None

    LO_USERS = (0x09, 0x20, 0x21, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2B, 0x31, 0x35, 0x39, 0x3D)

    def writes_gpr(self, i, reg):
        ins = self.ins[i]
        d = ins.getDestinationGpr()
        if d is None or d.value != reg or reg == 0:
            return False
        x = self.words[i]
        # `addu reg, reg, index` keeps the %hi base live for an indexed %lo access
        if (x >> 26) == 0 and (x & 0x3F) in (0x20, 0x21) and reg in ((x >> 21) & 31, (x >> 16) & 31):
            return False
        return True

    def forward_lo_users(self, i, rt, accept):
        """Instructions reachable from the lui at word i that use rt as a %lo base before rt is
        overwritten.  accept(j) says whether word j is the right kind of user (relocated or not)."""
        n = len(self.words)
        found = []
        seen = set()
        stack = [i + 1]
        if i > 0 and self.ins[i - 1].hasDelaySlot():
            # the lui sits in a delay slot: continue on the previous branch's successors
            prev = self.ins[i - 1]
            stack = []
            if prev.isBranch() and not prev.isJump():
                stack.append(prev.getBranchVramGeneric() // 4)
                if not prev.isUnconditionalBranch():
                    stack.append(i + 1)
        while stack:
            j = stack.pop()
            while 0 <= j < n and j not in seen:
                seen.add(j)
                x = self.words[j]
                ins = self.ins[j]
                is_user = (x >> 26) in self.LO_USERS and ((x >> 21) & 31) == rt and accept(j)
                if is_user:
                    found.append(j)
                if self.writes_gpr(j, rt):
                    break
                if ins.hasDelaySlot() and ins.isBranchLikely():
                    # the delay slot runs only when the branch is taken
                    d = j + 1
                    y = self.words[d]
                    if (y >> 26) in self.LO_USERS and ((y >> 21) & 31) == rt and accept(d):
                        found.append(d)
                    if not self.writes_gpr(d, rt):
                        stack.append(ins.getBranchVramGeneric() // 4)
                    j += 2
                    continue
                if ins.hasDelaySlot():
                    d = j + 1
                    if d < n and d not in seen:
                        seen.add(d)
                        y = self.words[d]
                        if (y >> 26) in self.LO_USERS and ((y >> 21) & 31) == rt and accept(d):
                            found.append(d)
                        if self.writes_gpr(d, rt):
                            break
                    if ins.isJump() or ins.doesLink():
                        break                                   # calls clobber, jr ends the path
                    if ins.isBranch():
                        stack.append(ins.getBranchVramGeneric() // 4)
                        if ins.isUnconditionalBranch():
                            break
                        j += 2
                        continue
                j += 1
        return sorted(found)

    def analyze(self):
        m = self.m
        n = len(self.words)
        self.ins = [rabbitizer.Instruction(w, vram=i * 4) for i, w in enumerate(self.words)]
        sizes = [m.text_size, m.rodata_size, m.data_size, m.bss_size]
        self.target = {}                      # text off, or (site, off) for words -> (tgt section, value)
        self.hi_expr_of = {}                  # hi text off -> lo text off whose expression it shares
        # module-internal HI16/LO16 pairs, by forward dataflow from every relocated lui
        lo_hi = {}
        for off in range(0, m.text_size, 4):
            r = self.rel.get((0, off))
            if r and r[0] == modu.R_MIPS_HI16:
                tgt = r[1]
                rt = (self.words[off // 4] >> 16) & 31
                users = self.forward_lo_users(off // 4, rt, lambda j, t=tgt: self.rel.get((0, j * 4)) == (modu.R_MIPS_LO16, t))
                for j in users:
                    lo_hi.setdefault(j * 4, off)
                if users:
                    self.hi_expr_of[off] = users[0] * 4
        for off in range(0, m.text_size, 4):
            r = self.rel.get((0, off))
            if r and r[0] == modu.R_MIPS_LO16:
                w = self.words[off // 4]
                h = lo_hi.get(off)
                hi = (self.words[h // 4] & 0xFFFF) << 16 if h is not None else 0
                if h is None:
                    print('warning: %s LO16 at %05X has no reaching HI16' % (m.name, off), file=sys.stderr)
                self.target[off] = (r[1], (hi + s16(w & 0xFFFF)) & 0xFFFFFFFF)
        for off in range(0, m.text_size, 4):
            r = self.rel.get((0, off))
            if r and r[0] == modu.R_MIPS_HI16:
                if off in self.hi_expr_of:
                    self.target[off] = self.target[self.hi_expr_of[off]]
                else:
                    print('warning: %s HI16 at %05X has no LO16 user' % (m.name, off), file=sys.stderr)
                    self.target[off] = (r[1], (self.words[off // 4] & 0xFFFF) << 16)
        for (site, off), (et, tgt) in self.rel.items():
            if et in (modu.R_MIPS_26, modu.R_MIPS_32):
                self.target[(site, off) if site else off] = (tgt, self.value_at(site, off, et))

        # branch targets and jump-table targets are labels
        self.labels = set()
        branches = []
        for i, ins in enumerate(self.ins):
            if ins.isBranch() and not ins.isJump():
                t = ins.getBranchVramGeneric()
                self.labels.add(t)
                branches.append((i * 4, t))
        jt_targets = set()
        for key, (tgt, v) in self.target.items():
            if isinstance(key, tuple) and key[0] == 1 and tgt == 0:
                jt_targets.add(v)
        self.labels |= jt_targets
        # functions: relocation evidence first (calls, function pointers), then `jr ra` boundaries
        # that no branch crosses
        funcs = {0}
        for key, (tgt, v) in self.target.items():
            if tgt == 0 and v is not None and v < m.text_size and v not in jt_targets:
                funcs.add(v)
        for i, w in enumerate(self.words):
            if w == 0x03E00008:
                j = i + 2
                while j < n and self.words[j] == 0:
                    j += 1
                s = j * 4
                if j < n and not any(min(p, t) < s <= max(p, t) for p, t in branches):
                    funcs.add(s)
        self.funcs = sorted(f for f in funcs if f < m.text_size)
        self.syms = [dict() for _ in range(4)]      # off -> name
        for f in self.funcs:
            self.syms[0][f] = 'func_%s_%05X' % (self.tag, f)
        for key, (tgt, v) in self.target.items():
            if tgt != 0 and v is not None and v <= sizes[tgt]:
                self.syms[tgt].setdefault(v, 'D_%s_%s%05X' % (self.tag, SECL[tgt], v))
        for s in (1, 2, 3):
            self.syms[s].setdefault(0, 'D_%s_%s%05X' % (self.tag, SECL[s], 0))
        # jump tables (rodata words relocated against text) are named jtbl_ so m2c recognises them
        import bisect
        rstarts = sorted(self.syms[1])
        for (site, off), (et, tgt) in self.rel.items():
            if site == 1 and tgt == 0 and et == modu.R_MIPS_32:
                base = rstarts[bisect.bisect_right(rstarts, off) - 1]
                if self.syms[1][base].startswith('D_'):
                    self.syms[1][base] = 'jtbl_%s_R%05X' % (self.tag, base)
        self.sizes = sizes

        # boot references: lui 0x8000-0x8003 (no relocation) and its %lo users (no relocation)
        self.boot = {}
        self.boot_hi = {}
        for i, w in enumerate(self.words):
            if (w >> 26) == 0x0F and (0, i * 4) not in self.rel and 0x8000 <= (w & 0xFFFF) < 0x8004:
                rt = (w >> 16) & 31
                users = self.forward_lo_users(i, rt, lambda j: (0, j * 4) not in self.rel)
                for j in users:
                    x = self.words[j]
                    self.boot.setdefault(j * 4, (((w & 0xFFFF) << 16) + s16(x & 0xFFFF)) & 0xFFFFFFFF)
                if users:
                    x = self.words[users[0]]
                    self.boot_hi[i * 4] = (((w & 0xFFFF) << 16) + s16(x & 0xFFFF)) & 0xFFFFFFFF

    boot_names = {}

    def boot_name(self, addr, is_func=False):
        n = self.boot_names.get(addr) or ('func_%08X' if is_func else 'D_%08X') % addr
        self.boot_refs[n] = addr
        return n

    def sym_expr(self, sec, v):
        """name[+off] for section-relative value v in section sec."""
        if v in self.syms[sec]:
            return self.syms[sec][v]
        if v & 0x80000000:
            return '%s - 0x%X' % (self.syms[sec][0], (1 << 32) - v)
        cands = [o for o in self.syms[sec] if o <= v]
        base = max(cands) if cands else 0
        name = self.syms[sec].get(base) or 'D_%s_%s%05X' % (self.tag, SECL[sec], 0)
        return '%s + 0x%X' % (name, v - base) if v >= base else '%s - 0x%X' % (name, base - v)

    # --- emission ------------------------------------------------------------------------
    def emit_text(self, out, start=0, end=None, header=True):
        m = self.m
        if header:
            out.append('.section .text, "ax"')
            out.append('.align 4')
        end = m.text_size if end is None else end
        for i in range(start // 4, end // 4):
            w = self.words[i]
            off = i * 4
            if off in self.syms[0]:
                out.append('')
                out.append('glabel %s' % self.syms[0][off])
            elif off in self.labels:
                out.append('.L%s_%05X:' % (self.tag, off))
            ins = rabbitizer.Instruction(w, vram=off)
            r = self.rel.get((0, off))
            text = None
            if r:
                et, tgt = r
                sv = self.target.get(off)
                if et == modu.R_MIPS_26:
                    text = '%-11s %s' % (ins.getOpcodeName(), self.sym_expr(tgt, sv[1]))
                elif et in (modu.R_MIPS_HI16, modu.R_MIPS_LO16):
                    expr = self.sym_expr(tgt, sv[1])
                    text = self.reloc_operand(ins, '%%%s(%s)' % ('hi' if et == modu.R_MIPS_HI16 else 'lo', expr))
            elif off in self.boot:
                text = self.reloc_operand(ins, '%%lo(%s)' % self.boot_name(self.boot[off]))
            elif off in self.boot_hi:
                text = self.reloc_operand(ins, '%%hi(%s)' % self.boot_name(self.boot_hi[off]))
            elif (w >> 26) == 3:
                text = '%-11s %s' % ('jal', self.boot_name(0x80000000 | ((w & 0x3FFFFFF) << 2), True))
            elif ins.isBranch() and not ins.isJump():
                tgt = ins.getBranchVramGeneric()
                lab = self.syms[0].get(tgt) or '.L%s_%05X' % (self.tag, tgt)
                text = ins.disassemble(immOverride=lab)
            if text is None:
                text = ins.disassemble()
            out.append('    /* %05X %08X */ %s' % (off, w, text))

    def reloc_operand(self, ins, expr):
        return ins.disassemble(immOverride=expr)

    def emit_data(self, out, sec, start=0, end=None, directive=None):
        m = self.m
        blob = self.secs[sec]
        name = SECN[sec]
        if directive != '':
            out.append('')
            out.append(directive if directive is not None else '.section .%s, "a%s"' % (name, 'w' if sec == 2 else ''))
        if directive is None:
            out.append('.align 4')
        size = len(blob)
        end = size if end is None else end
        bounds = sorted(o for o in self.syms[sec] if o < size)
        off = start
        while off < end:
            if off in self.syms[sec]:
                out.append('glabel %s' % self.syms[sec][off])
            r = self.rel.get((sec, off))
            nxt = min([b for b in bounds if b > off] + [size])
            if r:
                et, tgt = r
                v = struct.unpack('>I', blob[off:off + 4])[0]
                if tgt == 0 and sec == 1:
                    lab = self.syms[0].get(v) or '.L%s_%05X' % (self.tag, v)
                    out.append('    .word %s' % lab)
                else:
                    out.append('    .word %s' % self.sym_expr(tgt, v))
                off += 4
                continue
            if off % 4 == 0 and off + 4 <= nxt and not any((sec, off + k) in self.rel for k in (1, 2, 3)):
                out.append('    .word 0x%08X' % struct.unpack('>I', blob[off:off + 4])[0])
                off += 4
            else:
                out.append('    .byte 0x%02X' % blob[off])
                off += 1
        if end == size and size in self.syms[sec]:
            out.append('glabel %s' % self.syms[sec][size])

    def emit_bss(self, out):
        out.append('')
        out.append('.section .bss, "wa"')
        out.append('.align 4')
        size = self.m.bss_size
        bounds = sorted(o for o in self.syms[3] if o < size) + [size]
        for a, b in zip(bounds, bounds[1:]):
            out.append('glabel %s' % self.syms[3][a])
            out.append('    .space 0x%X' % (b - a))
        if size in self.syms[3] and size > 0:
            out.append('glabel %s' % self.syms[3][size])

    def render(self):
        self.analyze()
        out = ['.include "macro.inc"', '', '.set noat', '.set noreorder', '']
        self.emit_text(out)
        self.emit_data(out, 1)
        self.emit_data(out, 2)
        self.emit_bss(out)
        return '\n'.join(out) + '\n'


class SplitModule(ModuleAsm):
    """One file per function (with the read-only data only it uses), for #pragma GLOBAL_ASM."""

    def rodata_plan(self):
        import bisect
        m = self.m
        size = m.rodata_size
        starts = sorted(o for o in self.syms[1] if o < size)
        if size and (not starts or starts[0] != 0):
            starts = [0] + starts
        fstarts = self.funcs

        def func_of(off):
            return fstarts[bisect.bisect_right(fstarts, off) - 1]

        def sym_of(v):
            return starts[bisect.bisect_right(starts, v) - 1]
        owners = {o: set() for o in starts}
        kinds = {o: set() for o in starts}
        for key, (tgt, v) in self.target.items():
            if tgt != 1 or v is None:
                continue
            if isinstance(key, tuple):
                if v < size:
                    owners[sym_of(v)].add('data')
                continue
            if v >= size:
                continue
            o = sym_of(v)
            owners[o].add(func_of(key))
            if self.rel[(0, key)][0] == modu.R_MIPS_LO16:
                op = self.words[key // 4] >> 26
                kinds[o].add('load' if op in (0x23, 0x31, 0x35) else 'addr')
        for (site, off), (et, tgt) in self.rel.items():
            if site == 1 and tgt == 0:
                kinds[sym_of(off)].add('jtbl')
        # late read-only data: a suffix of single-function float constants and jump tables in function order
        late = size
        prev = None
        for o in reversed(starts):
            own = owners[o]
            if len(own) == 1 and 'data' not in own and kinds[o] and (kinds[o] == {'load'} or 'jtbl' in kinds[o]):
                f = next(iter(own))
                if prev is None or f <= prev:
                    prev = f
                    late = o
                    continue
            break
        # early read-only data: a shared prefix, then single-function items in function order
        early = [o for o in starts if o < late]
        k = 0
        while k < len(early) and not (len(owners[early[k]]) == 1 and 'data' not in owners[early[k]]):
            k += 1
        tail = early[k:]
        ok = all(len(owners[o]) == 1 and 'data' not in owners[o] for o in tail)
        seq = [next(iter(owners[o])) for o in tail] if ok else []
        if not ok or seq != sorted(seq):
            k = len(early)
            tail = []
        shared_end = early[k] if k < len(early) else late
        ends = starts[1:] + [size]
        span = dict(zip(starts, ends))
        per_func = {}
        for o in tail:
            per_func.setdefault(next(iter(owners[o])), {'rodata': [], 'late': []})['rodata'].append((o, span[o]))
        for o in starts:
            if o >= late:
                per_func.setdefault(next(iter(owners[o])), {'rodata': [], 'late': []})['late'].append((o, span[o]))
        return shared_end, late, per_func

    def render_split(self, outdir):
        self.analyze()
        m = self.m
        os.makedirs(outdir, exist_ok=True)
        shared_end, late, per_func = self.rodata_plan()
        files = []
        head = []
        if shared_end > 0:
            out = list(head)
            self.emit_data(out, 1, 0, shared_end, directive='.section .rodata')
            open(os.path.join(outdir, 'rodata.s'), 'w').write('\n'.join(out) + '\n')
            files.append('rodata.s')
        ends = self.funcs[1:] + [m.text_size]
        for f, e in zip(self.funcs, ends):
            out = list(head)
            out.append('.section .text')
            self.emit_text(out, f, e, header=False)
            plan = per_func.get(f, {'rodata': [], 'late': []})
            for a, b in plan['rodata']:
                self.emit_data(out, 1, a, b, directive='.section .rodata')
            if plan['late']:
                out.append('')
                out.append('.section .late_rodata')
                if any(self.secs[1][a:b] and a % 8 == 0 and b - a >= 8 for a, b in plan['late']):
                    out.append('.late_rodata_alignment %d' % (8 if plan['late'][0][0] % 8 == 0 else 4))
                for a, b in plan['late']:
                    self.emit_data(out, 1, a, b, directive='')
            name = self.syms[0][f]
            open(os.path.join(outdir, name + '.s'), 'w').write('\n'.join(out) + '\n')
            files.append(name + '.s')
        out = list(head)
        if m.data_size:
            self.emit_data(out, 2, directive='.section .data')
        if m.bss_size:
            out.append('')
            out.append('.section .bss')
            size = m.bss_size
            bounds = sorted(o for o in self.syms[3] if o < size) + [size]
            for a, b in zip(bounds, bounds[1:]):
                out.append('glabel %s' % self.syms[3][a])
                out.append('    .space 0x%X' % (b - a))
            if size in self.syms[3]:
                out.append('glabel %s' % self.syms[3][size])
        open(os.path.join(outdir, 'data.s'), 'w').write('\n'.join(out) + '\n')
        files.append('data.s')
        return files


MACRO_INC = """.macro glabel label
    .global \\label
    .type \\label, @function
    \\label:
.endm
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rom')
    ap.add_argument('outdir')
    ap.add_argument('--only', nargs='*')
    ap.add_argument('--boot-refs', help='write every boot symbol the modules reference to this file')
    ap.add_argument('--split', action='store_true', help='one file per function under OUTDIR/<obj>/, plus a C skeleton')
    ap.add_argument('--c-out', help='with --split: write the C skeleton here')
    ap.add_argument('--symbol-addrs', default=os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'symbol_addrs.txt'))
    a = ap.parse_args()
    if os.path.exists(a.symbol_addrs):
        ModuleAsm.boot_names = {v: k for k, v in modu.read_syms_file(a.symbol_addrs).items()}
    rom = open(a.rom, 'rb').read()
    os.makedirs(a.outdir, exist_ok=True)
    refs = {}
    for m in modu.rom_modules(rom):
        if a.only and m.name not in a.only:
            continue
        if a.split:
            ma = SplitModule(m)
            d = os.path.join(a.outdir, m.name)
            files = ma.render_split(d)
            if a.c_out:
                lines = ['#include "common.h"', '']
                for f in files:
                    lines.append('#pragma GLOBAL_ASM("%s")' % os.path.join(d, f))
                open(a.c_out, 'w').write('\n'.join(lines) + '\n')
        else:
            ma = ModuleAsm(m)
            open(os.path.join(a.outdir, m.name + '.s'), 'w').write(ma.render())
        refs.update(ma.boot_refs)
    if a.boot_refs:
        with open(a.boot_refs, 'w') as f:
            for n, v in sorted(refs.items(), key=lambda x: x[1]):
                f.write('%s = 0x%08X;\n' % (n, v))


if __name__ == '__main__':
    main()
