#!/usr/bin/env bash
set -euo pipefail

die() {
    printf 'Error: %s\n' "$*" >&2
    exit 1
}

choose() {
    local prompt=$1 choice i
    shift
    local -a options=("$@")
    while true; do
        printf '\n%s\n' "$prompt"
        for i in "${!options[@]}"; do
            printf '  %d) %s\n' "$((i + 1))" "${options[i]}"
        done
        printf 'Select 1-%d, or q to cancel: ' "${#options[@]}"
        if ! IFS= read -r choice; then
            printf '\nCancelled.\n'
            exit 0
        fi
        case "$choice" in
            q|Q) printf 'Cancelled.\n'; exit 0 ;;
        esac
        for i in "${!options[@]}"; do
            if [[ "$choice" == "$((i + 1))" ]]; then
                selected=$i
                return
            fi
        done
        printf 'Invalid selection. Enter a listed number or q.\n' >&2
    done
}

build_dir="$HOME/proyectos/Glamdring/build"
declare -a serials=() probes=() elfs=() labels=()

for device in /sys/bus/usb/devices/*; do
    [[ -r "$device/idVendor" && -r "$device/idProduct" ]] || continue
    [[ "$(<"$device/idVendor")" == 0483 ]] || continue
    case "$(<"$device/idProduct")" in
        3744|3748|374b|374d|374e|374f|3752|3753|3754|3755|3757) ;;
        *) continue ;;
    esac
    [[ -r "$device/serial" ]] ||
        die "STLINK at ${device##*/} has no readable serial number."
    serial=$(<"$device/serial")
    [[ "$serial" =~ ^[[:alnum:]]+$ ]] ||
        die "STLINK at ${device##*/} has an unsupported serial number."
    for existing in "${serials[@]}"; do
        [[ "$existing" != "$serial" ]] ||
            die "Duplicate STLINK serial $serial; cannot safely select a probe."
    done
    product=STLINK
    if [[ -r "$device/product" ]]; then
        product=$(<"$device/product")
    fi
    serials+=("$serial")
    probes+=("$product | serial $serial | USB ${device##*/}")
done

((${#serials[@]} > 0)) ||
    die 'No STLINK detected. Connect the debugger before running this script.'
command -v openocd >/dev/null || die 'OpenOCD is not installed.'
command -v python3 >/dev/null || die 'Python 3 is not installed.'
[[ -d "$build_dir" ]] || die "Build directory not found: $build_dir"

listing=$(mktemp /tmp/glamdring-elf-list.XXXXXXXX)
workspace=
cleanup() {
    rm -f -- "$listing"
    if [[ -n "$workspace" ]]; then
        rm -f -- "$workspace/firmware.elf"
        rmdir -- "$workspace"
    fi
}
trap cleanup EXIT

find "$build_dir" -type f -iname '*.elf' -print0 | sort -z > "$listing" ||
    die 'Could not enumerate firmware files.'
mapfile -d '' -t elfs < "$listing"
((${#elfs[@]} > 0)) || die "No ELF files found under $build_dir"

probe_index=0
selected=0
if ((${#serials[@]} > 1)); then
    choose 'Available STLINK probes:' "${probes[@]}"
    probe_index=$selected
fi
serial=${serials[probe_index]}
printf '\nUsing %s\n' "${probes[probe_index]}"

for elf in "${elfs[@]}"; do
    labels+=("${elf#"$build_dir"/}")
done
choose 'Available firmware (selection will program, verify, and reset the MCU):' "${labels[@]}"
elf=${elfs[selected]}
relative=${labels[selected]}

case "${relative%%/*}" in
    G031|G070) target=stm32g0x ;;
    F767) target=stm32f7x ;;
    L475) target=stm32l4x ;;
    *) die "No known OpenOCD target for $relative; refusing to guess." ;;
esac
[[ -r "$elf" ]] || die "Firmware is not readable: $elf"
workspace=$(mktemp -d /tmp/glamdring-flash.XXXXXXXX)
cp -- "$elf" "$workspace/firmware.elf"

# Only executable ARM ELF files are firmware; copying first fixes the selected image.
python3 - "$workspace/firmware.elf" <<'PY'
import struct
import sys

with open(sys.argv[1], "rb") as firmware:
    header = firmware.read(20)
if (len(header) != 20 or header[:7] != b"\x7fELF\x01\x01\x01"
        or struct.unpack_from("<HH", header, 16) != (2, 40)):
    sys.exit("Error: selected file is not a little-endian ARM ELF32 executable.")
PY

printf '\nFlashing %s\nSTLINK serial: %s\nTarget: %s\n' "$elf" "$serial" "$target"
printf 'This replaces firmware flash pages; protection settings are not changed.\n'
if ! openocd \
    -f interface/stlink.cfg \
    -c 'transport select swd' \
    -f "target/$target.cfg" \
    -c "adapter serial $serial; adapter speed 1000; gdb port disabled; telnet port disabled; tcl port disabled; program {$workspace/firmware.elf} verify reset exit"; then
    die 'OpenOCD failed. Flash may be incomplete; review the output before retrying.'
fi
printf '\nFirmware programmed and verified; MCU reset requested.\n'
