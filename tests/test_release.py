from pathlib import Path
import tempfile
import unittest

from tools.release import release_info, release_notes
from tools.msi import product_version


class ReleaseNotesTest(unittest.TestCase):
    changelog = '''# Changelog
## [Unreleased]
- Next
## [0.3.0] - 2026-01-02
### Changed
- Stable
## [0.3.0-rc.1] - 2026-01-01
- Preview
'''

    def test_selects_only_the_requested_section(self):
        for tag, expected in [('', '- Next'), ('v0.3.0', '### Changed\n- Stable'),
                              ('v0.3.0-rc.1', '- Preview')]:
            with self.subTest(tag=tag):
                self.assertEqual(release_notes(self.changelog, '0.3.0', tag), expected + '\n')

    def test_rejects_ambiguous_or_invalid_entries(self):
        for text in [self.changelog * 2, '## [0.3.0]\n- No date', '## [0.3.0] - 2026-02-30\n- Invalid',
                     '## [0.3.0] - 2026-01-01\n', '## [Unreleased]\n- Not ready']:
            with self.subTest(text=text), self.assertRaises(ValueError):
                release_notes(text, '0.3.0', 'v0.3.0')

    def test_rejects_invalid_tags_even_with_matching_notes(self):
        for tag in ['v0.3.1', 'v0.3.0-rc.0', 'v0.3.0-beta', 'v0.3.0+build', '0.3.0']:
            with self.subTest(tag=tag), self.assertRaises(ValueError):
                release_notes(f'## [{tag[1:]}] - 2026-01-01\n- Entry', '0.3.0', tag)

    def test_windows_installer_orders_prereleases_before_stable(self):
        tags = ['', 'v0.3.0-alpha.1', 'v0.3.0-beta.1', 'v0.3.0-rc.1', 'v0.3.0-rc.2', 'v0.3.0']
        versions = [product_version('0.3.0', tag) for tag in tags]
        versions.append(product_version('0.3.1', 'v0.3.1-alpha.1'))
        numeric = [tuple(map(int, version.split('.'))) for version in versions]
        self.assertEqual(numeric, sorted(set(numeric)))

    def test_tag_must_match_compiled_candidate(self):
        with tempfile.TemporaryDirectory() as tmp:
            build = Path(tmp)
            (build / 'release-version.txt').write_text('0.3.0-rc.1')
            for tag in ['v0.3.0', 'v0.3.0-rc.2']:
                with self.subTest(tag=tag), self.assertRaisesRegex(ValueError, 'compiled version'):
                    release_info(build, tag)
