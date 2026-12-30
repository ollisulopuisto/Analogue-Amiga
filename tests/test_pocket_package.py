#!/usr/bin/env python3
"""The Pocket's limits on the core's menu files, and the machine a fresh install starts as.

Limits: https://www.analogue.co/developer/docs/core-definition-files/interact-json and data-json.
"""
import json
import unittest
from pathlib import Path

DIST = Path(__file__).resolve().parent.parent / 'dist'
CORE = DIST / 'Cores/Mazamars312.Amiga'


def number(value):
    return int(value, 0) if isinstance(value, str) else value


class PocketPackageTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.menu = json.loads((CORE / 'interact.json').read_text())['interact']['variables']
        cls.slots = json.loads((CORE / 'data.json').read_text())['data']['data_slots']
        saved = DIST / 'Settings/Mazamars312.Amiga/Interact/_core/interact_persist.json'
        cls.saved = json.loads(saved.read_text())['interact_persist']['variables']

    def test_menu_is_within_the_limits(self):
        self.assertLessEqual(len(self.menu), 16)
        reloadable = sum(1 for slot in self.slots if number(slot['parameters']) & 1)
        self.assertLessEqual(len(self.menu) + reloadable, 20, 'entries past 20 are dropped')
        self.assertEqual(len({v['id'] for v in self.menu}), len(self.menu))
        for variable in self.menu:
            self.assertLessEqual(len(variable['name']), 23, variable['name'])
            self.assertIn('address', variable, variable['name'])
            self.assertLessEqual(len(variable.get('options', [])), 16)
            for option in variable.get('options', []):
                self.assertLessEqual(len(option['name']), 23, option['name'])

    def test_file_slots_are_within_the_limits(self):
        self.assertLessEqual(len(self.slots), 32)
        for slot in self.slots:
            self.assertLessEqual(len(slot.get('filename', '')), 31)
            self.assertLessEqual(len(slot['extensions']), 4)

    def test_a_game_is_the_first_thing_the_pocket_asks_for(self):
        # The Pocket's Library, Recents and per-game settings all go by the first slot.
        first = self.slots[0]
        self.assertEqual(first['extensions'], ['json'])
        self.assertTrue(number(first['parameters']) & 0x10, 'instance JSON')
        self.assertTrue(first['required'])
        ids = {number(slot['id']) for slot in self.slots}
        games = sorted((DIST / 'Assets/amiga/Mazamars312.Amiga').glob('*.json'))
        self.assertTrue(games, 'nothing to pick: the core could not start')
        for game in games:
            instance = json.loads(game.read_text())['instance']
            self.assertEqual(instance['magic'], 'APF_VER_1')
            self.assertLessEqual({slot['id'] for slot in instance['data_slots']}, ids)

    def registers(self, choice):
        """The bridge registers after the menu wrote every list with the given choice of option."""
        values = {}
        for variable in self.menu:
            if variable['type'] == 'list' and 'mask' in variable:
                address = number(variable['address'])
                option = number(variable['options'][choice(variable)]['value'])
                values[address] = values.get(address, 0) & number(variable['mask']) | option
        return values

    def check_amigavision_can_boot(self, registers):
        # Custom Settings (profile 0) passes these registers on as they are.
        self.assertEqual(registers.get(0xF0000018, 0) & 7, 0)
        self.assertTrue(registers.get(0xF0000008, 0) & 0x10, 'AGA')
        self.assertEqual(registers.get(0xF000000C, 0) & 3, 3, '68020')
        self.assertEqual(registers.get(0xF0000010, 0) & 3, 3, '2 MB chip memory')
        self.assertTrue(registers.get(0xF0000010, 0) & 0x70, 'fast memory')

    def test_a_fresh_install_can_boot_amigavision(self):
        self.check_amigavision_can_boot(self.registers(lambda v: v['defaultval']))

    def test_the_shipped_settings_can_boot_amigavision(self):
        saved = {v['id']: v['val'] for v in self.saved}
        self.assertEqual(len(saved), len(self.saved), 'an id is saved twice')
        self.check_amigavision_can_boot(self.registers(lambda v: saved.get(v['id'], v['defaultval'])))


if __name__ == '__main__':
    unittest.main()
