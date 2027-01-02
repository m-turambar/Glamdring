import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import dongle_size_report as size_report


OBJDUMP = """\
Sections:
Idx Name          Size      VMA       LMA       File off  Algn
  0 .text         00000008  08000000  08000000  00000000  2**0
                  CONTENTS, ALLOC, LOAD, READONLY, CODE
  1 .data         00000004  20000000  0800000c  00000008  2**0
                  CONTENTS, ALLOC, LOAD, DATA
  2 ._user_heap_stack 00000008  20000004  08000010  0000000c  2**0
                  ALLOC
  3 .debug_info   00000010  00000000  00000000  0000000c  2**0
                  CONTENTS, READONLY, DEBUGGING
"""

MAP = """\
Discarded input sections
 .text.discarded 0x08000000 0xff CMakeFiles/Dongle.elf.dir/Dongle.cpp.o
Memory Configuration
RAM 0x20000000 0x00000020 xrw
FLASH 0x08000000 0x00000040 xr
Linker script and memory map
.text 0x08000000 0x8
 .text.main
                0x08000000 0x4 CMakeFiles/Dongle.elf.dir/Dongle.cpp.o
 .text.other    0x08000004 0x4 HAL/CMakeFiles/HAL.dir/GPIO_Port.cpp.o
.data 0x20000000 0x4 load address 0x0800000c
 .data.value    0x20000000 0x4 CMakeFiles/App.dir/home/user/app/app_rtc.cpp.o
._user_heap_stack
                0x20000004 0x8 load address 0x08000010
"""


class SizeReportTests(unittest.TestCase):
    def test_map_contributions_and_memory_layout(self):
        sections = size_report.parse_objdump(OBJDUMP)
        regions, contributions = size_report.parse_map(MAP, sections)
        rendered = size_report.report(regions, sections, contributions)
        self.assertIn("| Flash | 16 B | 48 B | 64 B | 25.0% |", rendered)
        self.assertIn("| RAM | 12 B | 20 B | 32 B | 37.5% |", rendered)
        self.assertIn("0x08000000 |11111111----2222" + "." * 48 + "| 0x0800003F", rendered)
        self.assertIn("| `-` | `0x08000008` | `0x0800000B` | 4 | `Alignment / gap` |", rendered)
        self.assertIn("| `2` | `0x0800000C` | `0x0800000F` | 4 | `.data` |", rendered)
        self.assertIn("| `.` | `0x08000010` | `0x0800003F` | 48 | Available |", rendered)
        self.assertIn("| `app/app_rtc.cpp` | 4 B | 4 B |", rendered)
        self.assertIn("| `G031/Dongle.cpp` | 4 B | 0 B |", rendered)
        self.assertIn("| `Linker padding, reservations and unattributed` | 4 B | 8 B |", rendered)
        chart = rendered.split("```mermaid\n", 1)[1].split("```", 1)[0]
        self.assertIn('"Available flash" : 48', chart)
        self.assertEqual(sum(int(line.rsplit(" : ", 1)[1]) for line in chart.splitlines() if " : " in line), 64)

    def test_available_flash_stays_separate_from_other_contributions(self):
        sections = size_report.parse_objdump(OBJDUMP)
        regions, contributions = size_report.parse_map(MAP, sections)
        contributions.clear()
        contributions.update({f"file{i}": [1, 0] for i in range(10)})
        rendered = size_report.report(regions, sections, contributions)
        chart = rendered.split("```mermaid\n", 1)[1].split("```", 1)[0]
        self.assertIn('"Other" : 3', chart)
        self.assertIn('"Available flash" : 48', chart)
        self.assertEqual(sum(int(line.rsplit(" : ", 1)[1]) for line in chart.splitlines() if " : " in line), 64)

    def test_full_flash_has_no_available_slice(self):
        sections = size_report.parse_objdump(OBJDUMP)
        regions, contributions = size_report.parse_map(MAP, sections)
        regions["FLASH"] = (regions["FLASH"][0], 16)
        rendered = size_report.report(regions, sections, contributions)
        self.assertNotIn('"Available flash"', rendered)

    def test_expanded_merged_strings_are_counted_once(self):
        sections = size_report.parse_objdump(OBJDUMP)
        map_text = MAP.replace(
            " .text.main\n"
            "                0x08000000 0x4 CMakeFiles/Dongle.elf.dir/Dongle.cpp.o\n"
            " .text.other    0x08000004 0x4 HAL/CMakeFiles/HAL.dir/GPIO_Port.cpp.o",
            " *(.rodata*)\n"
            " .rodata.str1.4\n"
            "                0x08000000 0x8 CMakeFiles/Dongle.elf.dir/Dongle.cpp.o\n"
            "                0x3 (size before relaxing)\n"
            " .rodata.str1.4\n"
            "                0x08000008 0x5 HAL/CMakeFiles/HAL.dir/GPIO_Port.cpp.o",
        )
        regions, contributions = size_report.parse_map(map_text, sections)
        self.assertEqual(contributions["Merged string sections"], [8, 0])
        rendered = size_report.report(regions, sections, contributions)
        self.assertIn("| `Merged string sections` | 8 B | 0 B |", rendered)
        self.assertIn("| **Total** | **16 B** | **12 B** |", rendered)

    def test_out_of_bounds_input_is_rejected(self):
        sections = size_report.parse_objdump(OBJDUMP)
        with self.assertRaisesRegex(ValueError, "Input section outside"):
            size_report.parse_map(MAP.replace("0x08000004 0x4", "0x08000008 0x4"), sections)

    def test_map_must_match_elf_even_for_wrapped_headers(self):
        sections = size_report.parse_objdump(OBJDUMP)
        with self.assertRaisesRegex(ValueError, "Map and ELF disagree"):
            size_report.parse_map(MAP.replace("0x20000004 0x8", "0x20000004 0x7"), sections)

    def test_missing_map_section_fails(self):
        sections = size_report.parse_objdump(OBJDUMP)
        with self.assertRaisesRegex(ValueError, "missing from map"):
            size_report.parse_map(MAP.replace(".data 0x20000000", ".other 0x20000000"), sections)

    def test_windows_and_library_names(self):
        self.assertEqual(size_report.source_name(r"HAL\CMakeFiles\HAL.dir\G031\RTC_G031.cpp.obj"), "HAL/G031/RTC_G031.cpp")
        self.assertEqual(size_report.source_name(r"C:\toolchain\libgcc.a(unwind.o)"), "Libraries and runtime")

    def test_graph_can_omit_small_sections_without_misrepresenting_scale(self):
        bar, keys = size_report.flash_graph([(0, 1, ".tiny")], (0, 128))
        self.assertEqual(bar, "." * 64)
        self.assertEqual(keys[".tiny"], "1")


if __name__ == "__main__":
    unittest.main()
