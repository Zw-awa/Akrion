"""Validate the Qt Linguist catalog before compiling application resources."""
from collections import Counter
from pathlib import Path
import re
import unittest
import xml.etree.ElementTree as ET


class TranslationTest(unittest.TestCase):
    def test_simplified_chinese_catalog(self):
        catalog = Path(__file__).resolve().parents[1] / 'i18n/qml_zh_CN.ts'
        root = ET.parse(catalog).getroot()
        self.assertEqual(root.get('language'), 'zh_CN')
        self.assertEqual(root.get('sourcelanguage'), 'en')
        self.assertTrue(root.findall('context'))
        for context in root.findall('context'):
            for message in context.findall('message'):
                source = message.findtext('source')
                with self.subTest(context=context.findtext('name'), source=source):
                    translation = message.find('translation')
                    self.assertIsNotNone(translation)
                    self.assertIsNone(translation.get('type'))
                    forms = translation.findall('numerusform') or [translation]
                    for form in forms:
                        self.assertTrue((form.text or '').strip())
                        self.assertEqual(Counter(re.findall(r'%L?(?:\d+|n)', source)),
                                         Counter(re.findall(r'%L?(?:\d+|n)', form.text)))
