#!/bin/bash
# blur-nx Switch 2: list every `svc #imm` in the ELF and fail on one kaiHEN does not allow (0x01-0x29, 0x2C-0x2D,
# 0x32-0x36, 0x80: any other kills the process), and on a read of cntvct_el0 (also fatal under kaiHEN). For each
# refused SVC it names the functions that contain it and the functions that call those.
#   switch2/svc-audit.sh app/out/switch2/renut
set -u
ELF=${1:?usage: $0 file.elf}
OBJDUMP="${DEVKITPRO:-/opt/devkitpro}/devkitA64/bin/aarch64-none-elf-objdump"
"$OBJDUMP" -d --no-show-raw-insn "$ELF" | python3 "$(dirname "$0")/tools/svc_audit.py"
