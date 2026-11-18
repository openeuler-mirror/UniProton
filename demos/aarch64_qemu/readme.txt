AArch64 QEMU baremetal + standalone libmica
===========================================

This demo runs UniProton on a CPU reserved by a MICA-enabled Linux host
on QEMU virt (GICv3), with an RPMsg TTY and UniProton shell.

Build from the UniProton root:
  bash demos/aarch64_qemu/build/build_app.sh

The script builds UniProton, the communication libraries and the demo.
Set TOOLCHAIN_PATH to override the AArch64 bare-metal GCC location and
MCS_SOURCE_DIR to use a local MCS source tree. The default MCS revision
is pinned to an upstream commit. Outputs are under demos/aarch64_qemu/build/.

Configure the Linux MICA baremetal host to leave physical CPU 3 available
for the client. The matching DT reserves 1 MiB at 0x70000000 for DMA and
64 MiB at 0x7a000000 for the client image. The demo uses the CPU 3 slice
at 0x70060000 (128 KiB), physical SGI 7 and the PSCI HVC conduit.

On Linux, place aarch64_qemu.elf at /lib/firmware/aarch64_qemu.elf and
use this MICA configuration:

  [Mica]
  Name=qemu-uniproton-bm
  CPU=3
  ClientPath=/lib/firmware/aarch64_qemu.elf
  AutoBoot=no

Create and start the instance with mica, then open its RPMsg TTY and use
taskInfo to check the shell. Stop and remove the instance when done.
