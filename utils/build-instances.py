#!/usr/bin/env python3
"""Generate openFPGA instance JSONs for the Amiga core.

usage: build-instances.py <common_dir> <out_dir> [--per-game-settings <card>]
  common_dir  = .../Assets/amiga/common   (holds Classics/<Genre>/*.adf, Improved/*.adf, Save Disks/*.adf, Workbench/*.adf)
  out_dir     = .../Assets/amiga/Mazamars312.Amiga   (instance JSONs are written here, one folder per genre)
  card        = the SD card's root: also gives every game its own copy of the core's menu, which makes the Pocket
                remember the settings per game. A game starts from the settings saved for the core. The copies
                replace the core's own menu, so run this again after a core update. Saved settings are kept.
Slots 320 to 323 = DF0 to DF3: the game's disks in order, or its save disk in DF1. L + Select in a game moves the next one to DF0 (neither is core-specific, so filenames are relative to common_dir).
"""
import argparse, json, os, re, unicodedata

parser = argparse.ArgumentParser(description="Make a game file for every floppy game on the card.")
parser.add_argument("common_dir")
parser.add_argument("out_dir")
parser.add_argument("--per-game-settings", metavar="CARD", help="the SD card's root: remember the menu's settings per game")
args = parser.parse_args()
common, out, card = args.common_dir, args.out_dir, args.per_game_settings
CORE = "Mazamars312.Amiga"

def load_menu():
    """the core's menu, with the settings saved for the core as its defaults"""
    with open(os.path.join(card, "Cores", CORE, "interact.json"), encoding="utf-8-sig") as f: menu = json.load(f)
    path = os.path.join(card, "Settings", CORE, "Interact", "_core", "interact_persist.json")
    if os.path.exists(path):
        with open(path, encoding="utf-8-sig") as f: saved = {v["id"]: v["val"] for v in json.load(f)["interact_persist"]["variables"]}
        for v in menu["interact"]["variables"]:
            val = saved.get(v["id"])
            if val is None or not v.get("persist") or "defaultval" not in v: continue
            if v["type"] == "list" and not 0 <= val < len(v["options"]): continue      # (from an older menu)
            v["defaultval"] = val
    return menu
menu = load_menu() if card else None
DISK = re.compile(r"^(?P<name>.*?)(?: \(Disk (?P<n>\d+) of (?P<m>\d+)\))?(?P<rest>(?: \([^)]*\))*)\.adf$")

def norm(s):
    s = unicodedata.normalize("NFKD", s).lower()
    s = re.sub(r"\(.*?\)|\[.*?\]", " ", s)
    return re.sub(r"[^a-z0-9]+", "", s)

def listdir(p):
    return sorted(f for f in os.listdir(p) if not f.startswith(".")) if os.path.isdir(p) else []

# save disks keyed by normalised game name ("Civilization Save.adf" -> civilization)
saves = {}
for f in listdir(os.path.join(common, "Save Disks")):
    base = re.sub(r" Save\.adf$", "", f)
    if f.endswith(" Save.adf") and not base.startswith("Blank"):
        saves[norm(base)] = f"Save Disks/{f}"

def find_save(game):
    g = norm(game)
    if g in saves: return saves[g]
    for k, v in saves.items():
        if k and (g.startswith(k) or k.startswith(g)) and min(len(k), len(g)) >= 6: return v
    return None

def instance(slots):
    return {"instance": {"magic": "APF_VER_1", "data_path": "",
                         "data_slots": [{"id": i, "filename": fn} for i, fn in slots]}}

def write(rel, slots):
    p = os.path.join(out, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    json.dump(instance(slots), open(p, "w"), indent=1)
    open(p, "a").write("\n")

def write_menu(rel):
    # the Pocket looks for Presets/<core>/Interact/<the game file's path under Assets>
    p = os.path.join(card, "Presets", CORE, "Interact", "amiga", CORE, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "w") as f: json.dump(menu, f, indent=1); f.write("\n")

def games(folder, prefix):
    """yield (title, [relative disk paths in order]) for one folder of ADFs"""
    groups = {}
    for f in listdir(folder):
        if not f.lower().endswith(".adf"): continue
        m = DISK.match(f)
        if not m: continue
        key = m.group("name") + (m.group("rest") or "")
        groups.setdefault(key, []).append((int(m.group("n") or 1), f))
    for key, disks in sorted(groups.items()):
        yield key, [f"{prefix}/{f}" for _, f in sorted(disks)]

stats = {"games": 0, "with_save": 0, "more_disks": 0}
for kind, sub in (("Classics", None), ("Improved", "")):
    base = os.path.join(common, kind)
    folders = [(g, os.path.join(base, g), f"{kind}/{g}") for g in listdir(base) if os.path.isdir(os.path.join(base, g))] if kind == "Classics" else [("Improved", base, "Improved")]
    for genre, folder, prefix in folders:
        for title, disks in games(folder, prefix):
            slots = [(320, disks[0])]
            save = find_save(title)
            if save: slots.append((321, save)); stats["with_save"] += 1
            elif len(disks) > 1: stats["more_disks"] += 1
            for disk in disks[1:5 - len(slots)]: slots.append((320 + len(slots), disk))
            safe = re.sub(r'[\\/:*?"<>|]', "-", title)[:90]
            write(f"{genre}/{safe}.json", slots)
            if menu: write_menu(f"{genre}/{safe}.json")
            stats["games"] += 1

# fixed entries
write("00 Boot without disk.json", [])
wb = "Workbench/Workbench 3.1 (Disk 2 of 6) Workbench.adf"
if os.path.exists(os.path.join(common, wb)): write("01 Workbench 3.1.json", [(320, wb)])
if os.path.exists(os.path.join(common, "Improved-Editions.hdf")):
    write("02 Improved Editions (hard disk).json", [(310, "Improved-Editions.hdf")])
print(stats)
