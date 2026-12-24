# Beetle Adventure Racing (N64, US)

A matching decompilation of Beetle Adventure Racing for the Nintendo 64 (US release). The sources
rebuild the original ROM byte for byte.

You need your own copy of the ROM:

    beetle.z64    sha1 e5ab4d226c08d22f68a2edcc48870203e67454b8

## Requirements

- GNU make 4 or newer (on macOS, `gmake` from Homebrew; Apple's make 3.81 does not work)
- MIPS binutils with the `mips-linux-gnu-` prefix
- Python 3 and curl
- A C compiler for the host (asm-processor and the IDO recompilation tools)

The IDO 5.3 compiler (the static recompilation from
[decompals/ido-static-recomp](https://github.com/decompals/ido-static-recomp)) is downloaded by
the setup step.

## Building

    python3 -m venv .venv
    .venv/bin/pip install -r tools/requirements.txt
    gmake setup      # IDO 5.3 and the assets extracted from beetle.z64
    gmake            # builds build/beetle.us.z64 and checks it against the original

A successful build ends with `FULL ROM MATCH`.

## Layout

- `src/kernel/` — the boot segment's game kernel
- `src/libultra/` — the boot segment's libultra
- `src/modules/` — the 133 relocatable code modules (`FORM MODU` containers in the ROM)
- `asm/` — the hand-written assembly and the boot segment's data
- `tools/` — the module packer (`modu.py`), the ROM builder and checker (`rom.py`), and third-party tools

Third-party material and its licences are listed in `docs/THIRD_PARTY.md`.
