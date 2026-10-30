# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
from pathlib import Path

from check_dmfx_complete import (make_common_symbol, make_input_section,
                                 make_input_table, make_map_file,
                                 make_output_section, make_rule, make_symbol)


def create(filename, all_discarded=False):
    import DMFXPy

    data = make_map_file(DMFXPy)
    strings = list(data.strings)

    def string_id(value):
        strings.append(value)
        return len(strings) - 1

    data.inputTableRecords = [make_input_table(DMFXPy), make_input_table(
        DMFXPy, member_or_object_file_id=string_id('retained.o'))]
    data.outputSections = [make_output_section(DMFXPy), make_output_section(
        DMFXPy, output_section_name_id=string_id('.text'),
        output_section_size=16, virtual_address=0x1000,
        physical_address=0x1000, output_section_type=1,
        output_section_permissions=6), make_output_section(
        DMFXPy, output_section_name_id=string_id('.debug_info'),
        output_section_size=8, output_section_type=1)]
    data.rules = [make_rule(DMFXPy), make_rule(
        DMFXPy, rule_id=1, output_section_id=1,
        rule_string_id=string_id('*(.text) #Rule 1, linker.ld, [DEFAULT]'))]
    sections = [make_input_section(DMFXPy)]
    for name, size, discarded, output in (
        ('.retained', 16, 0, 1), ('.excluded_gc', 1000, 1, 1),
        ('.excluded_discarded', 2000, 2, 1), ('.retained_zero', 0, 0, 1),
        ('.debug_info', 8, 0, 2),
    ):
        sections.append(make_input_section(
            DMFXPy, input_section_id=string_id(name), section_size=size,
            input_file_id=1, output_section_id=output,
            linker_script_rule_id=1, elf_section_type=1,
            elf_section_flag=6 if output == 1 else 0,
            discarded_kind=1 if all_discarded else discarded))
    data.inputSections = sections
    symbols = [make_symbol(DMFXPy)]
    for name, section, common in (
        ('retained_symbol', 1, False), ('excluded_gc_symbol', 2, False),
        ('excluded_discarded_symbol', 3, False), ('retained_zero_symbol', 4, False),
        ('retained_absolute', 0, False), ('excluded_gc_common', 0, True),
        ('excluded_gc_common_live_section', 1, True),
        ('retained_debug_symbol', 5, False), ('retained_common', 0, True),
    ):
        symbols.append(make_symbol(
            DMFXPy, symbol_name_id=string_id(name), input_file_id=1,
            input_section_id=2 if all_discarded else section,
            symbol_size=0 if 'zero' in name else 4,
            is_common=common, is_object_type=True))
    data.resolvedSymbols = symbols
    data.commonSymbols = [make_common_symbol(DMFXPy)] + [make_common_symbol(
        DMFXPy, common_symbol_id=index, resolved_symbol_id=symbol_id,
        input_file_id=1, output_section_id=1,
        is_garbage_collected=symbol_id != 9)
        for index, symbol_id in enumerate((6, 7, 9), 1)]
    data.fragments = []
    data.trampolines = []
    data.outputSectionPaddings = []
    data.segments = []
    data.strings = strings
    Path(filename).write_bytes(data.to_bytes())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('mixed')
    parser.add_argument('all_discarded')
    args = parser.parse_args()
    create(args.mixed)
    create(args.all_discarded, True)


if __name__ == '__main__':
    main()
