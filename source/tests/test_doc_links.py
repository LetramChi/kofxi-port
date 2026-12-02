#!/usr/bin/env python3
"""Relative Markdown links must resolve.

Entry and governance pages are strict: every relative link must point at an existing path.
Everywhere else, already-broken links in historical evidence are listed in
`tests/data/doc_links_baseline.txt`; the test fails on any new broken link and on any
baseline entry that has been fixed (so the baseline can only shrink).

Regenerate the baseline only after reviewing the diff:
    python3 tests/test_doc_links.py --write-baseline
"""
from pathlib import Path
import re
import sys
import unittest
import urllib.parse

ROOT = Path(__file__).resolve().parents[1]
BASELINE = ROOT / 'tests' / 'data' / 'doc_links_baseline.txt'
SKIP_PARTS = {'.git', 'node_modules', 'third_party', 'build', 'dcdis-0.4a',
              'King of Fighters XI GDI', 'fs_extracted', 'decrypted', 'artifacts'}
STRICT = [
    'README.md', 'AGENTS.md', 'docs/README.md', 'docs/tools/*.md',
    'docs/plans/plan-maestro-decomp-port.md', 'docs/plans/CHANGELOG.md',
    'docs/plans/backlog.md', 'docs/plans/semana-*.md', 'docs/plans/packages/*.md',
    'docs/reports/auditoria-plan-maestro-*.md',
]
LINK = re.compile(r'(?<!!)\[[^\]]*\]\(([^)\s]+)(?:\s+"[^"]*")?\)')
FENCE = re.compile(r'```.*?```', re.S)


def markdown_files():
    for path in ROOT.rglob('*.md'):
        if not SKIP_PARTS.intersection(path.relative_to(ROOT).parts):
            yield path


def broken_links(path):
    text = FENCE.sub('', path.read_text(encoding='utf-8', errors='replace'))
    for match in LINK.finditer(text):
        target = match.group(1)
        if re.match(r'^[a-zA-Z][a-zA-Z0-9+.-]*:', target) or target.startswith('#'):
            continue
        relative = urllib.parse.unquote(target.split('#', 1)[0])
        if relative and not (path.parent / relative).exists():
            yield f'{path.relative_to(ROOT).as_posix()} -> {target}'


def strict_files():
    seen = set()
    for pattern in STRICT:
        for path in sorted(ROOT.glob(pattern)):
            if path not in seen:
                seen.add(path)
                yield path


def all_broken():
    return sorted({link for path in markdown_files() for link in broken_links(path)})


def read_baseline():
    if not BASELINE.is_file():
        return set()
    return {line for line in BASELINE.read_text(encoding='utf-8').splitlines()
            if line and not line.startswith('#')}


class DocLinkTests(unittest.TestCase):
    def test_strict_pages_have_no_broken_links(self):
        broken = [link for path in strict_files() for link in broken_links(path)]
        self.assertEqual(broken, [], 'broken links on entry/governance pages')

    def test_strict_set_is_not_empty(self):
        names = {path.relative_to(ROOT).as_posix() for path in strict_files()}
        self.assertIn('README.md', names)
        self.assertIn('docs/plans/plan-maestro-decomp-port.md', names)

    def test_no_new_broken_links_and_baseline_only_shrinks(self):
        current, baseline = set(all_broken()), read_baseline()
        self.assertEqual(sorted(current - baseline), [], 'new broken links')
        self.assertEqual(sorted(baseline - current), [],
                         'fixed links still in baseline; remove them from '
                         f'{BASELINE.relative_to(ROOT)}')


if __name__ == '__main__':
    if '--write-baseline' in sys.argv:
        BASELINE.parent.mkdir(parents=True, exist_ok=True)
        BASELINE.write_text(
            '# Known broken relative links in historical docs. May only shrink.\n'
            '# Regenerate with: python3 tests/test_doc_links.py --write-baseline\n'
            + ''.join(link + '\n' for link in all_broken()), encoding='utf-8')
        print(f'wrote {BASELINE.relative_to(ROOT)}')
    else:
        unittest.main()
