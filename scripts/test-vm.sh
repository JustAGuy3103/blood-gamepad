#!/usr/bin/env bash
# Tests the `gamepad` program with simulated controllers in a small virtual machine, which needs no
# root rights and cannot disturb this computer.
#
# Usage: scripts/test-vm.sh [path to the program]
# Needs qemu-system-x86_64, gcc, busybox, cpio, xz, and a readable kernel in /boot.
set -euo pipefail
cd "$(dirname "$0")/.."

program=${1:-build/gamepad}
version=$(uname -r)
kernel=${KERNEL:-/boot/vmlinuz-$version}
for tool in qemu-system-x86_64 gcc busybox cpio xz modinfo ldd; do
    command -v "$tool" > /dev/null || { echo "missing program: $tool" >&2; exit 2; }
done
[ -r "$kernel" ] || { echo "cannot read $kernel" >&2; exit 2; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
root=$work/root
mkdir -p "$root"/{bin,dev,etc,proc,sys,tmp,lib/m}

# A program and the libraries it needs.
add() {
    cp "$1" "$root/bin/$(basename "$1")"
    { ldd "$1" 2> /dev/null || true; } | { grep -oE '/[^ ]+' || true; } | while read -r library; do
        mkdir -p "$root$(dirname "$library")"
        cp -L "$library" "$root$library"
    done
}
gcc -static -O1 -Wall -Werror -o "$work/fake-pads" scripts/vm/fake-pads.c
add "$(command -v busybox)"
add "$work/fake-pads"
cp "$program" "$work/gamepad"
add "$work/gamepad"
for module in uinput evdev; do
    file=$(modinfo -k "$version" -F filename "$module")
    case $file in
        *.xz) xz -dc "$file" > "$root/lib/m/$module.ko" ;;
        *.zst) zstd -qdc "$file" > "$root/lib/m/$module.ko" ;;
        *.ko) cp "$file" "$root/lib/m/$module.ko" ;;
        *) ;; # built into the kernel
    esac
done
install -m 755 scripts/vm/init "$root/init"
(cd "$root" && find . | cpio -o -H newc --quiet) | gzip -1 > "$work/initrd"

timeout 60 qemu-system-x86_64 -accel kvm -accel tcg -cpu max -smp 2 -m 512 -nic none -nographic -no-reboot \
    -kernel "$kernel" -initrd "$work/initrd" -append "console=ttyS0 quiet loglevel=1 panic=-1" < /dev/null > "$work/console" 2>&1 || true

# The kernel numbers the devices. The first controller that shows up is A, the next one B.
tr -d '\r' < "$work/console" | sed -n '/^=== start/,/^=== end/p' | { grep -v "^===" || true; } | awk '
    match($0, /^[0-9]+(:|  )/) {
        number = $0; sub(/[^0-9].*/, "", number)
        if (!(number in names)) names[number] = sprintf("%c", 65 + count++)
        $0 = names[number] substr($0, length(number) + 1)
    }
    { print }' | sed 's/^[0-9]* input devices/N input devices/' > "$work/got"
if diff -u scripts/vm/expected.txt "$work/got"; then
    echo "passed: $(wc -l < scripts/vm/expected.txt) lines as expected"
else
    echo "FAILED (- expected, + got)"
    [ -s "$work/got" ] || tail -20 "$work/console"
    exit 1
fi
