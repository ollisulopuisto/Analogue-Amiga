#!/usr/bin/env python3
"""utils/build-instances.py on a small made-up card: the game files and the menus per game."""
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CORE = 'Mazamars312.Amiga'


class BuildInstancesTest(unittest.TestCase):
    def setUp(self):
        self.card = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.card)
        self.common = self.card / 'Assets/amiga/common'
        for disk in ('Classics/Racing/Stunt Car Racer.adf', 'Classics/Racing/Lotus II (Disk 1 of 2).adf',
                     'Classics/Racing/Lotus II (Disk 2 of 2).adf', *(f'Classics/Adventure/Monkey Island (Disk {n} of 4).adf' for n in range(1, 5)),
                     'Improved/Civilization.adf', 'Save Disks/Civilization Save.adf'):
            (self.common / disk).parent.mkdir(parents=True, exist_ok=True)
            (self.common / disk).touch()
        (self.card / 'Cores').mkdir()
        shutil.copytree(ROOT / 'dist/Cores' / CORE, self.card / 'Cores' / CORE)
        self.out = self.card / 'Assets/amiga' / CORE
        self.presets = self.card / 'Presets' / CORE / 'Interact/amiga' / CORE
        self.menu = json.loads((ROOT / 'dist/Cores' / CORE / 'interact.json').read_text())

    def build(self, *extra):
        subprocess.run([sys.executable, ROOT / 'utils/build-instances.py', self.common, self.out, *extra],
                       check=True, capture_output=True)

    def save(self, values):
        path = self.card / 'Settings' / CORE / 'Interact/_core/interact_persist.json'
        path.parent.mkdir(parents=True)
        path.write_text(json.dumps({'interact_persist': {'magic': 'APF_VER_1', 'variables': [
            {'id': i, 'type': 'list', 'val': v} for i, v in values.items()]}}))

    def test_disks(self):
        self.build()
        disks = lambda game: {s['id']: s['filename'] for s in json.loads((self.out / game).read_text())['instance']['data_slots']}
        self.assertEqual(disks('Racing/Stunt Car Racer.json'), {320: 'Classics/Racing/Stunt Car Racer.adf'})
        self.assertEqual(disks('Racing/Lotus II.json')[321], 'Classics/Racing/Lotus II (Disk 2 of 2).adf')
        self.assertEqual([disks('Adventure/Monkey Island.json')[320 + d][-11:] for d in range(4)], [f'{n} of 4).adf' for n in range(1, 5)])
        self.assertEqual(disks('Improved/Civilization.json')[321], 'Save Disks/Civilization Save.adf')
        self.assertEqual(disks('00 Boot without disk.json'), {})
        self.assertFalse((self.card / 'Presets').exists())

    def test_every_game_gets_the_whole_menu(self):
        self.build('--per-game-settings', self.card)
        made = {p.relative_to(self.presets) for p in self.presets.rglob('*.json')}
        games = {p.relative_to(self.out) for p in self.out.rglob('*/*.json')}
        self.assertEqual(made, games)
        self.assertEqual(len(made), 4)
        for path in made:
            self.assertEqual(json.loads((self.presets / path).read_text()), self.menu)

    def test_games_start_from_the_saved_settings(self):
        self.save({160: 2, 124: 17, 128: 99})  # 99: no such option
        self.build('--per-game-settings', self.card)
        menu = json.loads((self.presets / 'Racing/Lotus II.json').read_text())
        default = lambda m: {v['id']: v.get('defaultval') for v in m['interact']['variables']}
        self.assertEqual(default(menu), {**default(self.menu), 160: 2, 124: 17})


if __name__ == '__main__':
    unittest.main()
