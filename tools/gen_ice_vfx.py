"""Original Ice VFX for Snowy Owl. SvgLite-safe paths; run from any directory.

Reference direction: faceted teal crystals, white fracture highlights and frost.
No external artwork is embedded. Geometry is authored for the existing VFX atlas.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "assets/svg/vfx/ice"
ROOT.mkdir(parents=True, exist_ok=True)


def save(name, body, width=128, height=128):
    (ROOT / f"{name}.svg").write_text(
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">\n{body}\n</svg>\n',
        encoding="utf-8")


# Shard axis points +X, with an off-centre ridge, three readable faces, ink rim.
save("shard", '''<path d="M 7,39 L 21,18 L 75,10 L 153,35 L 93,65 L 26,59 Z" fill="#318daf" stroke="#174c65" stroke-width="3"/>
<path d="M 21,18 L 75,10 L 153,35 L 65,31 Z" fill="#b1f5f5"/>
<path d="M 7,39 L 65,31 L 153,35 L 93,65 L 26,59 Z" fill="#55c8dc"/>
<path d="M 65,31 L 93,65 L 153,35 Z" fill="#287b9b"/>
<path d="M 24,20 L 75,13 L 137,33 L 65,28 Z" fill="#e8ffff"/>
<path d="M 65,31 L 36,48 L 27,44 M 65,31 L 93,65 M 21,18 L 65,31" fill="none" stroke="#26778f" stroke-width="2"/>
<path d="M 16,40 L 28,53 L 52,50 M 79,37 L 94,52" fill="none" stroke="#d6ffff" stroke-width="2"/>''', 160, 76)

save("feather", '''<path d="M 9,42 L 30,20 L 67,10 L 111,12 L 151,33 L 118,56 L 74,64 L 40,55 L 48,44 L 26,49 Z" fill="#69cadb" stroke="#22576f" stroke-width="2.5"/>
<path d="M 20,39 L 67,13 L 110,15 L 145,32 L 73,34 Z" fill="#e4ffff"/>
<path d="M 29,42 L 139,33 L 75,56 L 52,51 L 64,41 Z" fill="#9de8ef"/>
<path d="M 17,43 L 140,33 M 48,35 L 66,17 M 72,33 L 93,17 M 86,39 L 102,48 M 60,42 L 69,51" fill="none" stroke="#3a94b2" stroke-width="2"/>''', 160, 76)

# Upright clusters have broad jagged bases, not equally sized diamond confetti.
for n, tip in enumerate((13, 23, 7), 1):
    save(f"cluster_{n}", f'''<path d="M 12,102 L 4,48 L 30,61 L 48,{tip} L 70,35 L 86,20 L 92,73 L 119,51 L 111,110 L 63,124 Z" fill="#2d819c" stroke="#17485f" stroke-width="3"/>
<path d="M 30,61 L 48,{tip} L 62,77 L 63,124 Z M 70,35 L 86,20 L 78,96 L 63,124 Z M 92,73 L 119,51 L 98,107 L 63,124 Z" fill="#7cdae6"/>
<path d="M 48,{tip} L 70,35 L 62,77 Z M 4,48 L 30,61 L 38,96 Z M 86,20 L 92,73 L 78,96 Z" fill="#d4ffff"/>
<path d="M 12,102 L 38,96 L 63,124 L 24,112 Z M 62,77 L 78,96 L 63,124 Z" fill="#46afc9"/>
<path d="M 48,{tip+9} L 58,74 L 51,102 M 13,62 L 25,92 M 108,68 L 97,96" fill="none" stroke="#f1ffff" stroke-width="3"/>
<path d="M 30,61 L 38,96 L 63,124 M 62,77 L 70,35 M 78,96 L 92,73" fill="none" stroke="#286c86" stroke-width="2"/>''')

save("snow", '''<g fill="none" stroke="#d6fcff" stroke-width="5" stroke-linecap="round">
<path d="M 64,10 L 64,118 M 17,37 L 111,91 M 17,91 L 111,37"/>
<path d="M 47,23 L 64,39 L 81,23 M 47,105 L 64,89 L 81,105 M 20,57 L 43,52 L 39,29 M 89,99 L 85,76 L 108,71 M 39,99 L 43,76 L 20,71 M 108,57 L 85,52 L 89,29"/>
</g><path d="M 64,53 L 75,64 L 64,75 L 53,64 Z" fill="#ffffff"/>''')

save("mist", '''<path d="M 3,48 C 14,26 33,16 56,22 C 73,2 99,8 114,20 C 139,5 161,22 171,33 C 193,31 205,49 197,57 C 171,68 147,51 131,60 C 105,72 75,58 56,62 C 32,68 10,58 3,48 Z" fill="#b8eaf0" opacity="0.44"/>
<path d="M 14,45 C 43,26 54,41 79,27 C 103,16 116,36 139,29 C 158,23 171,39 187,44 C 159,39 151,48 129,45 C 105,44 95,35 75,44 C 51,55 31,39 14,45 Z" fill="#efffff" opacity="0.58"/>''', 208, 76)

# Breath streak: long crescent with tapered wisps; never a solid filled cone.
save("wind", '''<path d="M 3,53 C 56,17 136,4 205,16 C 163,15 98,25 63,40 C 111,25 177,27 218,43 C 172,34 119,42 84,51 C 142,39 184,52 220,63 C 159,52 96,66 3,53 Z" fill="#b6ecf5" opacity="0.62"/>
<path d="M 21,49 C 66,28 130,19 184,23 C 120,23 63,40 21,49 Z M 60,54 C 120,39 174,44 205,53 C 142,45 105,58 60,54 Z" fill="#f5ffff"/>''', 224, 80)

# Ground pattern: broken plates and branching frost veins, open enough to see units.
plates = []
for i in range(10):
    a = i * 36
    plates.append(f'<g transform="rotate({a} 64 64)"><path d="M 69,60 L 84,44 L 102,37 L 115,53 L 105,64 L 83,67 Z" fill="#67c3d7" opacity="0.28"/><path d="M 73,63 L 90,56 L 104,42 M 90,56 L 107,58 M 84,59 L 87,46" fill="none" stroke="#dafaff" stroke-width="1.5" opacity="0.7"/></g>')
save("frost", '\n'.join(plates))

save("shell", '''<path d="M 22,19 L 69,5 L 102,29 L 117,80 L 92,115 L 37,120 L 10,84 Z" fill="#61bdd9" opacity="0.28" stroke="#bbf8ff" stroke-width="2.5"/>
<path d="M 22,19 L 58,37 L 69,5 Z M 102,29 L 85,70 L 117,80 Z M 10,84 L 47,94 L 37,120 Z" fill="#e0ffff" opacity="0.7"/>
<path d="M 22,19 L 58,37 L 102,29 M 58,37 L 47,94 L 10,84 M 47,94 L 92,115 L 85,70 L 102,29 M 47,94 L 85,70" fill="none" stroke="#95e5f1" stroke-width="2"/>
<path d="M 29,28 L 22,57 M 34,34 L 29,50 M 105,78 L 91,98" fill="none" stroke="#f4ffff" stroke-width="4"/>''')
print(f"Generated 10 original ice sprites in {ROOT}")
