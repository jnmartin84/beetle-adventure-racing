#!/usr/bin/env python3
"""Reference ROM handling for the Beetle Adventure Racing (US) build.

  rom.py extract    verify beetle.z64 and write the regions the build does not generate:
                    assets/uvft.bin (file table), assets/data.bin (everything after the code
                    modules), assets/ipl3.bin and assets/rspucode.textbin.bin (microcode text)
  rom.py verify     compare build/beetle.us.z64 with the reference, byte for byte
  rom.py mkrom      assemble the full ROM from the boot image, the file table, the packed
                    modules and the data region
"""
import argparse, hashlib, json, os, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import modu

BASEROM = os.path.join(ROOT, 'beetle.z64')
TARGET = os.path.join(ROOT, 'build', 'beetle.us.z64')
SHA1 = 'e5ab4d226c08d22f68a2edcc48870203e67454b8'
ROM_SIZE = 0x1000000
BOOT_END = modu.FILE_TABLE                 # 0x237D0: header + IPL3 + boot segment
MODULES_END = 0x186E58


def load_baserom():
    rom = open(BASEROM, 'rb').read()
    if hashlib.sha1(rom).hexdigest() != SHA1:
        sys.exit('beetle.z64 does not match the expected SHA-1 %s (need the big-endian USA ROM)' % SHA1)
    return rom


def extract():
    rom = load_baserom()
    os.makedirs(os.path.join(ROOT, 'assets'), exist_ok=True)
    open(os.path.join(ROOT, 'assets', 'uvft.bin'), 'wb').write(rom[BOOT_END:modu.MODULE_BASE])
    open(os.path.join(ROOT, 'assets', 'data.bin'), 'wb').write(rom[MODULES_END:])
    # the same bytes splat writes, so a fresh checkout builds without running splat
    open(os.path.join(ROOT, 'assets', 'ipl3.bin'), 'wb').write(rom[0x40:0x1000])
    open(os.path.join(ROOT, 'assets', 'rspucode.textbin.bin'), 'wb').write(rom[0x1A8E0:0x20230])


def mkrom(boot, moddir, meta, out):
    img = bytearray(open(boot, 'rb').read())
    if len(img) != BOOT_END:
        sys.exit('boot image is 0x%X bytes, expected 0x%X' % (len(img), BOOT_END))
    img += open(os.path.join(ROOT, 'assets', 'uvft.bin'), 'rb').read()
    assert len(img) == modu.MODULE_BASE
    for m in json.load(open(meta)):
        img += open(os.path.join(moddir, m['name'] + '.mod'), 'rb').read()
    if len(img) != MODULES_END:
        sys.exit('modules end at 0x%X, expected 0x%X (a module changed size)' % (len(img), MODULES_END))
    img += open(os.path.join(ROOT, 'assets', 'data.bin'), 'rb').read()
    assert len(img) == ROM_SIZE
    open(out, 'wb').write(img)


def verify():
    ref = load_baserom()
    got = open(TARGET, 'rb').read()
    if got == ref:
        print('FULL ROM MATCH  sha1 %s' % SHA1)
        return
    diffs = [i for i in range(min(len(ref), len(got))) if ref[i] != got[i]]
    print('ROM MISMATCH: %d differing bytes, first at 0x%X, size 0x%X vs 0x%X' % (
        len(diffs), diffs[0] if diffs else min(len(ref), len(got)), len(got), len(ref)))
    if diffs:
        a = diffs[0]
        where = 'boot' if a < BOOT_END else 'file table' if a < modu.MODULE_BASE else 'modules' if a < MODULES_END else 'data'
        if where == 'modules':
            for m in modu.rom_modules(ref):
                if m.rom <= a < m.rom + len(m.form):
                    where = 'module %s +0x%X' % (m.name, a - m.rom)
        print('first difference is in %s' % where)
    sys.exit(1)


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    sp.add_parser('extract')
    sp.add_parser('verify')
    p = sp.add_parser('mkrom')
    p.add_argument('--boot', required=True); p.add_argument('--moddir', required=True)
    p.add_argument('--meta', required=True); p.add_argument('-o', required=True)
    a = ap.parse_args()
    if a.cmd == 'extract':
        extract()
    elif a.cmd == 'verify':
        verify()
    else:
        mkrom(a.boot, a.moddir, a.meta, a.o)


if __name__ == '__main__':
    main()
