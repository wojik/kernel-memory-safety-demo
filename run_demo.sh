#!/bin/bash
qemu-system-x86_64 \
  -kernel ~/kernel-kasan-demo/build-kernel/arch/x86/boot/bzImage \
  -initrd ~/kernel-kasan-demo/rootfs/initramfs-demo.cpio.gz \
  -append "console=ttyS0 nokaslr kasan_multi_shot=1" \
  -cpu qemu64,+smep,+smap \
  -m 1024M \
  -nographic \
  -no-reboot
