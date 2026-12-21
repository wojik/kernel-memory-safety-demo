# Bezpieczeństwo pamięci i izolacja błędów w jądrze Linux

Repozytorium towarzyszące prezentacji na temat mechanizmów ochrony pamięci w jądrze Linux (`W^X`, `SMEP`, `SMAP`, `Stack Protector`, `KASAN`).

## Zawartość repozytorium

* `kmod/vuln_kmod.c` – moduł jądra (`/dev/vuln_mem`) z celowo wprowadzonymi podatnościami pamięciowymi.
* `kmod/trigger.c` – program w przestrzeni użytkownika wywołujący poszczególne scenariusze błędów przez `ioctl` i `read`.
* `kmod/Makefile` – plik budujący moduł zewnętrzny przeciwko wskazanemu drzewu budowania jądra (`KDIR`).
* `run_demo.sh` – skrypt uruchamiający środowisko demonstracyjne w `qemu-system-x86_64`.

## Scenariusze demonstracyjne

| Polecenie&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp; | Mechanizm | Opis błędu |
|---|---|---|
| `/trigger 1` | KASAN | **Use-After-Free** – odczyt bufora `data` oraz wskaźnika `callback` po wywołaniu `kfree()`. |
| `/trigger 2` | KASAN | **Slab Out-of-Bounds** – zapis 48 bajtów do 40-bajtowego obiektu `struct demo_obj` (kubełek `kmalloc-64`). |
| `/trigger 3` | KASAN | **Stack Out-of-Bounds** – przepełnienie lokalnego bufora `stack_buf[16]` przechwycone przez `__asan_memset` przed wyjściem z funkcji. |
| `/trigger 4` | Stack Protector | **Kernel Panic** – funkcja `trigger_stack_canary` z `__no_kasan_or_inline` nadpisuje kanarka na stosie, wywołując `__stack_chk_fail()`. |


## Konfiguracja jądra (`.config`)

Kluczowe opcje włączone w jądrze demonstracyjnym (Linux 6.10, `x86_64`):

* `CONFIG_KASAN=y`, `CONFIG_KASAN_GENERIC=y`, `CONFIG_KASAN_INLINE=y`
* `CONFIG_STACKPROTECTOR=y`, `CONFIG_STACKPROTECTOR_STRONG=y`
* `CONFIG_STRICT_KERNEL_RWX=y`, `CONFIG_STRICT_MODULE_RWX=y`
* `CONFIG_SLUB_DEBUG=y`, `CONFIG_FRAME_POINTER=y`, `CONFIG_KALLSYMS_ALL=y`
* `CONFIG_DEBUG_INFO=y`, `CONFIG_DEBUG_INFO_DWARF_TOOLCHAIN_DEFAULT=y`

Parametry startowe jądra w QEMU:
`console=ttyS0 nokaslr kasan_multi_shot=1 rdinit=/init`

## Kompilacja i uruchomienie

Wymagania po stronie hosta: `qemu-system-x86`, `libelf-dev`, `busybox-static`, `gcc`.

```bash
# 1. Kompilacja modułu i programu testowego
cd kmod
make KDIR=/sciezka/do/build-kernel
gcc -static -o trigger trigger.c

# 2. Uruchomienie QEMU (po umieszczeniu vuln_kmod.ko i trigger w initramfs)
cd ..
./run_demo.sh
```

Wewnątrz uruchomionego systemu:

```bash
grep -oE "smep|smap" /proc/cpuinfo | sort -u
dmesg | grep -i kasan
insmod /vuln_kmod.ko

/trigger 1   # KASAN: slab-use-after-free
/trigger 2   # KASAN: slab-out-of-bounds
/trigger 3   # KASAN: stack-out-of-bounds
/trigger 4   # Kernel panic: stack-protector
```

*(Wyjście z QEMU w trybie `-nographic`: `Ctrl+A`, następnie `X`.)*
