#!/usr/bin/env python3
"""Decompilation progress: functions and instruction words in C, per region.

Module function boundaries come from tools/modasm.py's analysis of the ROM (relocation
targets, pointers into text, uncrossed `jr ra` boundaries). A module function counts as C
when its module has src/modules/<obj>.c and the function is not a GLOBAL_ASM pragma.
Boot functions count as C when they are not in asm/boot (splat's glabels).
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modu
from modasm import ModuleAsm

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BOOT_TEXT = (0x80000400, 0x80019CE0)          # MIPS code; the microcode after it is data


def module_counts(rom):
    rows = []
    for m in modu.rom_modules(rom):
        ma = ModuleAsm(m)
        ma.analyze()
        ends = ma.funcs[1:] + [m.text_size]
        sizes = {ma.syms[0][f]: (e - f) // 4 for f, e in zip(ma.funcs, ends)}
        by_off = {f: (e - f) // 4 for f, e in zip(ma.funcs, ends)}
        c = os.path.join(ROOT, 'src', 'modules', m.name + '.c')
        asm_fns = set()
        if os.path.exists(c):
            for p in re.findall(r'GLOBAL_ASM\("([^"]+)"\)', open(c).read()):
                asm_fns.add(os.path.basename(p)[:-2])
            # functions renamed since the split keep their offset in the ROM analysis
            done_words = 0
            done = 0
            asm_offsets = set()
            for n in asm_fns:
                mt = re.match(r'func_%s_([0-9A-F]{5})$' % re.escape(m.tag), n)
                if mt:
                    asm_offsets.add(int(mt.group(1), 16))
                else:
                    p = os.path.join(ROOT, 'asm', 'modules', m.name, n + '.s')
                    if os.path.exists(p):
                        mo = re.search(r'/\* ([0-9A-F]{5}) ', open(p).read())
                        if mo:
                            asm_offsets.add(int(mo.group(1), 16))
            for f, w in by_off.items():
                if f not in asm_offsets:
                    done += 1
                    done_words += w
        else:
            done = done_words = 0
        engine = m.objname.endswith('_rom.o')
        rows.append((m.name, engine, len(by_off), sum(by_off.values()), done, done_words))
    return rows


def boot_counts():
    total = done = 0
    words_total = words_done = 0
    asm_funcs = []
    for base, _, names in os.walk(os.path.join(ROOT, 'asm', 'boot')):
        for n in names:
            if n.endswith('.s'):
                for mo in re.finditer(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ', open(os.path.join(base, n)).read()):
                    a = int(mo.group(1), 16)
                    if 0x80000450 <= a < BOOT_TEXT[1]:
                        asm_funcs.append(a)
    asm_words = len(asm_funcs)
    total_words = (BOOT_TEXT[1] - 0x80000450) // 4        # the entry stub is hand-written
    return total_words, total_words - asm_words


def main():
    rom = open(os.path.join(ROOT, 'beetle.z64'), 'rb').read()
    rows = module_counts(rom)
    bw, bd = boot_counts()
    for label, sel in (('engine modules', lambda r: r[1]), ('game modules', lambda r: not r[1])):
        rr = [r for r in rows if sel(r)]
        f, w, df, dw = (sum(r[i] for r in rr) for i in (2, 3, 4, 5))
        full = sum(1 for r in rr if r[4] == r[2])
        print('%-15s %4d / %4d functions  %6d / %6d words (%5.2f%%)  %d / %d modules complete' % (
            label, df, f, dw, w, 100.0 * dw / w, full, len(rr)))
    print('%-15s %6d / %6d words (%5.2f%%)' % ('boot segment', bd, bw, 100.0 * bd / bw))
    tw = sum(r[3] for r in rows) + bw
    td = sum(r[5] for r in rows) + bd
    print('%-15s %6d / %6d words (%5.2f%%)' % ('total', td, tw, 100.0 * td / tw))


if __name__ == '__main__':
    main()
