#!/usr/bin/env python3
"""Generate a Dongle memory report from its GNU linker map and ELF."""

import argparse
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
import re
import subprocess
import sys


HEX = r"0x[0-9a-fA-F]+"
REGION = re.compile(rf"^(RAM|FLASH)\s+({HEX})\s+({HEX})\b")
OUTPUT_SECTION = re.compile(rf"^(\.\S+)(?:\s+({HEX})\s+({HEX}))?")
INPUT_SECTION = re.compile(rf"^\s+(\.\S+|COMMON)\s+({HEX})\s+({HEX})\s+(.+)$")
INPUT_WRAPPED = re.compile(rf"^\s+({HEX})\s+({HEX})\s+(.+)$")
INPUT_NAME = re.compile(r"^\s+(\.\S+|COMMON)\s*$")
OUTPUT_WRAPPED = re.compile(rf"^\s+({HEX})\s+({HEX})(?:\s|$)")
RELAXED_SIZE = re.compile(rf"^\s+({HEX})\s+\(size before relaxing\)\s*$")
OBJDUMP_SECTION = re.compile(
    r"^\s*\d+\s+(\S+)\s+([0-9a-fA-F]+)\s+"
    r"([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+"
)


@dataclass(frozen=True)
class Section:
    name: str
    size: int
    vma: int
    lma: int
    flags: frozenset


def parse_objdump(text):
    lines = text.splitlines()
    sections = {}
    for index, line in enumerate(lines):
        match = OBJDUMP_SECTION.match(line)
        if not match:
            continue
        if index + 1 == len(lines):
            raise ValueError("Missing objdump section flags")
        name, size, vma, lma = match.groups()
        if name in sections:
            raise ValueError(f"Duplicate ELF section: {name}")
        sections[name] = Section(
            name, int(size, 16), int(vma, 16), int(lma, 16),
            frozenset(flag.strip() for flag in lines[index + 1].split(",")),
        )
    if not sections:
        raise ValueError("No sections found in objdump output")
    return sections


def source_name(path):
    path = path.strip().replace("\\", "/")
    if not re.search(r"\.(?:o|obj)$", path) or ".a(" in path:
        return "Libraries and runtime"
    if "/CMakeFiles/HAL.dir/" in path:
        return "HAL/" + path.split("/CMakeFiles/HAL.dir/", 1)[1].rsplit(".", 1)[0]
    if path.startswith("CMakeFiles/Dongle.elf.dir/"):
        return "G031/" + path.split(".dir/", 1)[1].rsplit(".", 1)[0]
    if path.startswith("CMakeFiles/App.dir/") and "/app/" in path:
        return "app/" + path.rsplit("/app/", 1)[1].rsplit(".", 1)[0]
    return "Libraries and runtime"


def parse_map(text, sections):
    try:
        config, body = text.split("Linker script and memory map", 1)
    except ValueError as exc:
        raise ValueError("Missing linker memory map") from exc
    regions = {}
    for line in config.splitlines():
        match = REGION.match(line)
        if match:
            name, origin, length = match.groups()
            regions[name] = (int(origin, 16), int(length, 16))
    if set(regions) != {"RAM", "FLASH"}:
        raise ValueError("Missing FLASH or RAM memory region")

    contributions = defaultdict(lambda: [0, 0])
    inputs = []
    seen = set()
    current = None
    pending = None
    output_pending = False
    input_group = 0
    for line in body.splitlines():
        if not line.startswith((" ", "\t")):
            if output_pending:
                raise ValueError(f"Missing map section address: {current.name}")
            match = OUTPUT_SECTION.match(line)
            current = None
            pending = None
            output_pending = False
            input_group += 1
            if match:
                name, address, size = match.groups()
                section = sections.get(name)
                if section and section.size and "ALLOC" in section.flags:
                    if name in seen:
                        raise ValueError(f"Duplicate map section: {name}")
                    seen.add(name)
                    current = section
                    if address and (int(address, 16), int(size, 16)) != (section.vma, section.size):
                        raise ValueError(f"Map and ELF disagree on {name}")
                    output_pending = address is None
            continue
        if current is None:
            continue
        if output_pending:
            match = OUTPUT_WRAPPED.match(line)
            if not match or tuple(int(value, 16) for value in match.groups()) != (current.vma, current.size):
                raise ValueError(f"Map and ELF disagree on {current.name}")
            output_pending = False
            continue
        if line.lstrip().startswith("*("):
            input_group += 1
        relaxed = RELAXED_SIZE.match(line)
        if relaxed and inputs and inputs[-1][0] == current:
            inputs[-1][4] = int(relaxed.group(1), 16)
            continue
        match = INPUT_SECTION.match(line)
        if match:
            input_name, address, size, path = match.groups()
        elif pending and (match := INPUT_WRAPPED.match(line)):
            address, size, path = match.groups()
            input_name = pending
        else:
            name_match = INPUT_NAME.match(line)
            pending = name_match.group(1) if name_match else None
            continue
        pending = None
        address, size = int(address, 16), int(size, 16)
        if not re.search(r"\.(?:o|obj)(?:\)|$)", path.strip()):
            continue
        inputs.append([current, input_name, address, size, None, path, input_group])

    index = 0
    while index < len(inputs):
        current, input_name, address, size, before_relaxing, path, group = inputs[index]
        index += 1
        if not size:
            continue
        name = source_name(path)
        if (input_name.startswith(".rodata.str") and before_relaxing is not None
                and size > before_relaxing and index < len(inputs)
                and inputs[index][0] == current and inputs[index][1] == input_name
                and inputs[index][2] == address + size and inputs[index][6] == group):
            name = "Merged string sections"
            synthetic_address = address + size
            while (index < len(inputs) and inputs[index][0] == current
                   and inputs[index][1] == input_name and inputs[index][6] == group
                   and inputs[index][2] == synthetic_address):
                synthetic_address += inputs[index][3]
                index += 1
        if address < current.vma or address + size > current.vma + current.size:
            raise ValueError(f"Input section outside {current.name}: {input_name} {address:#x} {size:#x} {path}")
        if in_region(current.lma, current.size, regions["FLASH"]) and "LOAD" in current.flags:
            contributions[name][0] += size
        if in_region(current.vma, current.size, regions["RAM"]):
            contributions[name][1] += size

    if output_pending:
        raise ValueError(f"Missing map section address: {current.name}")
    for section in sections.values():
        if not section.size or "ALLOC" not in section.flags:
            continue
        if not (in_region(section.vma, section.size, regions["FLASH"])
                or in_region(section.vma, section.size, regions["RAM"])):
            raise ValueError(f"Allocated section outside FLASH and RAM: {section.name}")
        if "LOAD" in section.flags and not in_region(section.lma, section.size, regions["FLASH"]):
            raise ValueError(f"Load image outside FLASH: {section.name}")
    relevant = {
        s.name for s in sections.values() if s.size and "ALLOC" in s.flags
        and (in_region(s.vma, s.size, regions["RAM"])
             or ("LOAD" in s.flags and in_region(s.lma, s.size, regions["FLASH"])))
    }
    if relevant - seen:
        raise ValueError("ELF sections missing from map: " + ", ".join(sorted(relevant - seen)))
    return regions, contributions


def in_region(address, size, region):
    origin, length = region
    return origin <= address and address + size <= origin + length


def layout(sections, region, flash):
    origin, length = region
    entries = []
    for section in sections.values():
        if not section.size or "ALLOC" not in section.flags:
            continue
        address = section.lma if flash else section.vma
        if flash and "LOAD" not in section.flags:
            continue
        if in_region(address, section.size, region):
            entries.append((address, address + section.size, section.name))
    entries.sort()
    if not entries:
        raise ValueError("No allocated sections found in memory region")
    cursor = origin
    rows = []
    for start, end, name in entries:
        if start < cursor:
            raise ValueError(f"Overlapping sections in memory region: {name}")
        if start > cursor:
            rows.append((cursor, start, "Alignment / gap"))
        rows.append((start, end, name))
        cursor = end
    return rows, cursor - origin, length - (cursor - origin)


def flash_graph(rows, region, width=64):
    origin, length = region
    symbols = "123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
    keys = {}
    for _, _, name in rows:
        if name != "Alignment / gap" and name not in keys:
            keys[name] = symbols[len(keys)] if len(keys) < len(symbols) else "*"
    bar = []
    for i in range(width):
        address = origin + (2 * i + 1) * length // (2 * width)
        symbol = "."
        for start, end, name in rows:
            if start <= address < end:
                symbol = "-" if name == "Alignment / gap" else keys[name]
                break
        bar.append(symbol)
    return "".join(bar), keys


def report(regions, sections, contributions):
    flash_rows, flash_used, flash_free = layout(sections, regions["FLASH"], True)
    flash_bar, flash_keys = flash_graph(flash_rows, regions["FLASH"])
    _, ram_used, ram_free = layout(sections, regions["RAM"], False)
    assigned = [sum(values[i] for values in contributions.values()) for i in range(2)]
    if assigned[0] > flash_used or assigned[1] > ram_used:
        raise ValueError("Input contributions exceed region usage")
    contributions["Linker padding, reservations and unattributed"][0] += flash_used - assigned[0]
    contributions["Linker padding, reservations and unattributed"][1] += ram_used - assigned[1]
    ordered = sorted(contributions.items(), key=lambda item: (-item[1][0], item[0]))
    lines = [
        "# Dongle firmware memory report",
        "",
        "| Memory | Used | Available | Capacity | Used % |",
        "|---|---:|---:|---:|---:|",
    ]
    for name, used, free in (("Flash", flash_used, flash_free), ("RAM", ram_used, ram_free)):
        lines.append(f"| {name} | {used:,} B | {free:,} B | {used + free:,} B | {used / (used + free):.1%} |")
    lines += [
        "",
        "Usage is the region's high-water mark, including alignment gaps. Flash includes the initial image of `.data`.",
        "RAM includes the linker-reserved heap and stack; available RAM is beyond those reservations, not a runtime measurement.",
        "",
        "## Flash memory map",
        "",
        "Addresses are inclusive; `.data` is shown at its flash load address, not its RAM address.",
        "",
        "Each character samples an equal-width range, from low to high addresses. Small sections may not appear; use the table for exact boundaries.",
        "",
        "```text",
        f"0x{regions['FLASH'][0]:08X} |{flash_bar}| 0x{regions['FLASH'][0] + regions['FLASH'][1] - 1:08X}",
        "```",
        "",
        "`.` available; `-` alignment / gap; `*` additional sections if needed.",
        "",
        "| Key | Start | End | Bytes | Section |",
        "|---|---:|---:|---:|---|",
    ]
    for start, end, name in flash_rows:
        key = "-" if name == "Alignment / gap" else flash_keys[name]
        lines.append(f"| `{key}` | `0x{start:08X}` | `0x{end - 1:08X}` | {end - start:,} | `{name}` |")
    if flash_free:
        start = regions["FLASH"][0] + flash_used
        lines.append(f"| `.` | `0x{start:08X}` | `0x{start + flash_free - 1:08X}` | {flash_free:,} | Available |")
    lines += [
        "",
        "## Contribution by translation unit",
        "",
        "Retained input sections are attributed to the object containing them; inline code may originate in another file.",
        "Initialized data counts in both flash and RAM. Libraries and runtime are grouped; merged strings, padding, gaps, reserved heap/stack and unattributed bytes are separate.",
        "",
        "| Source / category | Flash | RAM |",
        "|---|---:|---:|",
    ]
    for name, (flash, ram) in ordered:
        if flash or ram:
            lines.append(f"| `{name}` | {flash:,} B | {ram:,} B |")
    lines += [f"| **Total** | **{flash_used:,} B** | **{ram_used:,} B** |", ""]
    chart = [(name, amounts[0]) for name, amounts in ordered if amounts[0]]
    if len(chart) > 8:
        chart = chart[:8] + [("Other", sum(value for _, value in chart[8:]))]
    if flash_free:
        chart.append(("Available flash", flash_free))
    lines += ["## Flash contribution chart", "", "```mermaid", "pie title Flash capacity by linked object and available space"]
    lines.extend(f'    "{name}" : {value}' for name, value in chart)
    lines += ["```", "", "Chart rendering depends on the Markdown viewer; the tables contain the complete contribution and available-space data.", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--map", required=True, type=Path)
    parser.add_argument("--elf", required=True, type=Path)
    parser.add_argument("--objdump", default="arm-none-eabi-objdump")
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    try:
        objdump = subprocess.run(
            [args.objdump, "-h", str(args.elf)], check=True, capture_output=True, text=True
        )
        sections = parse_objdump(objdump.stdout)
        regions, contributions = parse_map(args.map.read_text(encoding="utf-8"), sections)
        result = report(regions, sections, contributions)
        args.output.write_text(result, encoding="utf-8")
    except subprocess.CalledProcessError as exc:
        print(f"Error running objdump: {exc.stderr.strip() or exc}", file=sys.stderr)
        return 1
    except (OSError, ValueError) as exc:
        print(f"Error generating Dongle size report: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
