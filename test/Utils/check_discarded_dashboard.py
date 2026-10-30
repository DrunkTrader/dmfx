# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import json
import sys
from pathlib import Path

from check_html_dashboard_data import parse_dashboard


def main():
    pages = parse_dashboard(sys.argv[1])
    reference = json.loads(Path(sys.argv[2]).read_text(encoding='utf-8'))
    for filename in ('input-sections.html', 'symbols.html', 'input-analysis.html',
                     'rules.html', 'search.html'):
        for table in pages[filename].tables:
            assert 'excluded_' not in json.dumps(table['rows']), filename
        for table in reference['pages'].get(filename, {}).get('tables', []):
            assert 'excluded_' not in json.dumps(table['rows']), filename
    inputs = pages['input-sections.html'].tables[0]
    assert {row[0] for row in inputs['rows']} == {
        '.retained', '.retained_zero', '.debug_info'}
    symbols = pages['symbols.html'].tables[0]
    assert {row[0] for row in symbols['rows']} == {
        'retained_symbol', 'retained_zero_symbol', 'retained_absolute',
        'retained_debug_symbol', 'retained_common'}
    analysis = pages['input-analysis.html']
    section_table = next(table for table in analysis.tables
                         if table['title'] == 'Input Sections')
    assert {row[0] for row in section_table['rows'] if row[0]} == {
        '.retained', '.retained_zero'}
    rule_table = next(table for table in pages['rules.html'].tables
                      if table['title'] == 'Rules')
    assert len(rule_table['rows']) == 1
    assert rule_table['rows'][0][-1] == '3'
    print('Discarded records excluded in DMFX and dashboard; retained records preserved')


if __name__ == '__main__':
    main()
