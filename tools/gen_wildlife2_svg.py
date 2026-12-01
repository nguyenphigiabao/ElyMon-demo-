"""Phase 4B-2 wildlife rigs: the other 19 species (assets/svg/pets/wild_*/a/).

Same conventions as tools/gen_wildlife_svg.py (pet rig format, facing +X, data-units 4, art radius 30 =
120 units, pivots in pet space, shading clipped to the silhouette, one ink outline last). Natural coats:
no element markings and no glowing accents, except the warm spots of the Inferno animals (their biome
look, not an element aura).

  - Wild forms of the five other starter pets are the approved Spirit rigs in natural colours
    (recoloured part by part, the spirit crest removed where it is an element effect).
  - Reindeer, Snow Wolf, Polar Bear, Hyena and Wildcat start from the 4B-1 rigs of their relatives
    with their own colours and extra features (neck ruff, round ears, spots, ear tufts...).
  - Bat, Spider, Scorpion, Crab, Sea Turtle, Crocodile, Salamander, Magma Beetle and Cinder Toad
    are new silhouettes (legs of spiders, scorpions, crabs and beetles are part of the body).

Run (after gen_wildlife_svg.py):  python tools/gen_wildlife2_svg.py </dev/null
"""
import math
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_wildlife_svg as g  # noqa: E402

ROOT, INK, write, part, eyes, paw, hoof, claw_paw = g.ROOT, g.INK, g.write, g.part, g.eyes, g.paw, g.hoof, g.claw_paw


def clone(src, dst, cmap, skip=(), inject=None, rename=None, replace=None):
    """Copy every part of src/a to dst/a with colours swapped in one pass (no chained swaps)."""
    cmap = {k.upper(): v for k, v in cmap.items()}
    sdir = os.path.join(ROOT, src, "a")
    for f in sorted(os.listdir(sdir)):
        if not f.endswith(".svg"):
            continue
        name = f[:-4]
        if name in skip:
            continue
        with open(os.path.join(sdir, f), encoding="utf-8") as fh:
            s = fh.read()
        s = re.sub(r"#[0-9A-Fa-f]{6}", lambda m: cmap.get(m.group(0).upper(), m.group(0)), s)
        if rename:
            s = s.replace(rename[0], rename[1])
        if replace and name in replace:
            for a, b in replace[name]:
                s = s.replace(a, b)
        if inject and name in inject:
            s = s.replace("  </g>\n", inject[name] + "  </g>\n", 1)
        write(dst, name, s)


def part_under(view, pivot, comment, under, sil, base, shading, outline=13, after=""):
    """Like part(), with `under` (legs) drawn before the body."""
    s = part(view, pivot, comment, sil, base, shading, outline, after)
    return s.replace("  </defs>\n", "  </defs>\n" + under, 1)


def legs(spec, color, width=7, ink=12):
    """Mirrored jointed legs: spec = [((x0, y0), (kx, ky), (fx, fy)), ...] for the left side (-y)."""
    d = ""
    for (a, k, f) in spec:
        for sgn in (-1, 1):
            d += f"M {a[0]},{a[1] * sgn} L {k[0]},{k[1] * sgn} L {f[0]},{f[1] * sgn} "
    return (f'  <path d="{d}" fill="none" stroke="{INK}" stroke-width="{ink}" stroke-linecap="round" stroke-linejoin="round"/>\n'
            f'  <path d="{d}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linecap="round" stroke-linejoin="round"/>\n')


# =============================================================================================
# Wild forms of the starter pets (tameable in 4E)
# =============================================================================================
def wild_starters():
    # Snow Owl: frost-blue tufts and markings become natural grey-brown barring; warm white plumage.
    clone("snowy_owl", "wild_snow_owl", {
        "#7CC6EE": "#8A7E70", "#9AD6F4": "#B0A698", "#8EDCFF": "#C8C0B4", "#B9EEFF": "#E8E4DC", "#DDF8FF": "#F4F2EE",
        "#56B2E6": "#6E6458", "#6CBDEA": "#7E7466", "#A9DDF6": "#CFC8BC", "#D3DDEE": "#DEDAD2", "#B1C0D8": "#BDB6AA",
        "#C9D6EA": "#CFC9BE", "#E6EEF8": "#EFEDE8", "#E4ECF8": "#EDEBE6", "#E2F2FA": "#EEECE7"},
        rename=("Frost Spirit", "wild Snow Owl, natural barred plumage"))
    # Pangolin: amber glow and moss sprouts become plain tan scale rims and bark-brown tufts.
    clone("pangolin", "wild_pangolin", {
        "#F7C25A": "#CFAE78", "#FFF3C4": "#E8D8B8", "#8ED45A": "#9A7A50", "#2F5A22": "#5E4428", "#F2B04E": "#C9A26C",
        "#F2A63A": "#C49A62"},
        rename=("Grove Spirit", "wild Pangolin, natural scales"))
    # Cobra: violet scales and lime glow become desert olive with sand-coloured hood marks.
    clone("cobra", "wild_cobra", {
        "#5E3A8E": "#6A5A30", "#7E52B0": "#86743E", "#9C72CE": "#A89058", "#45286E": "#4A3E22",
        "#B6E35C": "#D8C48A", "#D8FF7A": "#EADBA8", "#B6F05A": "#D8C48A", "#8FB848": "#B8A46C", "#7EA83E": "#A8945C",
        "#142008": "#1E1A10"},
        rename=("Venom Spirit", "wild Cobra, desert scales"))
    # Cheetah: blue lightning markings become dark spots; no storm crest.
    clone("cheetah", "wild_cheetah", {
        "#7FE3FF": "#3A2A20", "#2C7FB8": "#3A2A20", "#9AEBFF": "#F2BE4E", "#4FC8FF": "#3A2A20", "#0E1E2E": "#2B1D1A",
        "#1E86C8": "#3A2A20"}, skip=("crest",),
        rename=("Storm Spirit", "wild Cheetah, natural spotted coat"))
    # Otter: tide-blue fur and wave markings become river-otter browns with a cream throat; no water crest.
    clone("otter", "wild_otter", {
        "#2C6CB0": "#6A4A32", "#3F8FD0": "#86603F", "#1F5290": "#4E3424", "#6DB2EA": "#9C7650", "#2E5A96": "#5E412C",
        "#1F3E70": "#46301F", "#1C2A4E": "#3A2618", "#14294D": "#30200F", "#8EF0F0": "#C9A880", "#5FE0F0": "#B89068",
        "#C8FBFF": "#E6D2B6", "#9DBBD0": "#C4AE94", "#CDE6F2": "#EADFCC", "#EAF7FD": "#F6F0E6", "#A9D8F8": "#D8C4A8"},
        skip=("crest",), rename=("Tide Spirit", "wild Otter, river browns"))


# =============================================================================================
# Relatives of the 4B-1 animals
# =============================================================================================
def reindeer():
    ruff = ''.join(f'    <ellipse cx="{x}" cy="{y}" rx="16" ry="12" fill="#F2EEE6"/>\n' for x, y in
                   [(18, -26), (24, -10), (24, 10), (18, 26), (4, -34), (4, 34), (8, 0)])
    clone("wild_deer", "wild_reindeer", {
        "#C48A52": "#8C7A66", "#A06A3C": "#6E5E4E", "#7A4E2A": "#54463A", "#DEAE78": "#A8957E", "#F2E2C8": "#F2EEE6",
        "#8E5C32": "#5A4A3C", "#5A3A26": "#3A2E26", "#4A3326": "#2E2620", "#F0DCC0": "#E8E0D4"},
        skip=("crest",), inject={"body": ruff},
        rename=("Deer", "Reindeer"))
    # Broad, branching antlers with flattened (palmate) tips.
    def antler(sign):
        pts = [(36, -12), (22, -44), (4, -78), (-20, -104)]
        d = "M " + " L ".join(f"{x},{y * sign}" for x, y in pts)
        tines = [((22, -44), (46, -70)), ((4, -78), (30, -104)), ((4, -78), (-22, -80)), ((32, -26), (54, -34))]
        return d + "".join(f" M {a[0]},{a[1] * sign} L {b[0]},{b[1] * sign}" for a, b in tines)
    path = antler(1) + " " + antler(-1)
    palms = "".join(f'  <ellipse cx="{x}" cy="{y * s}" rx="11" ry="7" fill="#E4D6BC" stroke="{INK}" stroke-width="5"/>\n'
                    for x, y in [(-20, -104), (30, -104), (46, -70)] for s in (1, -1))
    write("wild_reindeer", "crest",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="-36 -124 110 248" data-units="4" data-pivot="30 0">\n'
          f'  <!-- Reindeer - wide branching antlers with palmate tips, static. -->\n'
          f'  <g transform="translate(16,0)">\n'
          f'  <path d="{path}" fill="none" stroke="{INK}" stroke-width="14" stroke-linecap="round" stroke-linejoin="round"/>\n'
          f'  <path d="{path}" fill="none" stroke="#E4D6BC" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>\n'
          f'{palms}  </g>\n</svg>\n')


def snow_wolf():
    ruff = ''.join(f'    <path d="M {x},{-48} Q {x - 10},{-30} {x - 2},{-14} M {x},{48} Q {x - 10},{30} {x - 2},{14}" '
                   f'fill="none" stroke="#FFFFFF" stroke-width="7" stroke-linecap="round"/>\n' for x in (18, 6, -6))
    clone("wild_wolf", "wild_snow_wolf", {
        "#8C949C": "#E2E7EC", "#6C747E": "#C2CBD4", "#4E555E": "#96A1AD", "#B6BCC2": "#F4F6F8", "#5E656E": "#B6C0CA",
        "#E6E2DA": "#FFFFFF", "#3E444C": "#8894A0", "#E6B23A": "#6FB8E0", "#F7DA84": "#B8E4F8", "#D8D2C8": "#F2F4F6",
        "#1E1A1A": "#2B2428"}, inject={"body": ruff}, rename=("Wolf", "Snow Wolf"))


def polar_bear():
    clone("wild_bear", "wild_polar_bear", {
        "#6E4A30": "#EEE9DC", "#573925": "#D3CBB8", "#3C2719": "#A69C88", "#8C6242": "#FAF8F2", "#C9A47C": "#E2DACA",
        "#A27650": "#E6DFCF", "#E0C49C": "#F4EFE4", "#EDE2CC": "#B8B0A0"}, rename=("Bear", "Polar Bear"))


def hyena():
    spots = ''.join(f'    <ellipse cx="{x}" cy="{y}" rx="7" ry="5.5" fill="#5A4430"/>\n' for x, y in
                    [(-20, -34), (-46, -40), (-72, -36), (-98, -30), (-34, -14), (-60, -18), (-86, -12), (-20, 34), (-46, 40),
                     (-72, 36), (-98, 30), (-34, 14), (-60, 18), (-86, 12), (-112, -18), (-112, 18)])
    clone("wild_wolf", "wild_hyena", {
        "#8C949C": "#B89E6E", "#6C747E": "#987C52", "#4E555E": "#6A5234", "#B6BCC2": "#CDB488", "#5E656E": "#8A6E46",
        "#E6E2DA": "#D8C8A4", "#3E444C": "#3E3022", "#E6B23A": "#C08A2A", "#F7DA84": "#E2B860", "#D8D2C8": "#C8B48C",
        "#1E1A1A": "#1E1612"}, skip=("ear",),
        inject={"body": spots,
                "head": '    <path d="M 132,-20 C 112,-18 98,-16 86,-20 C 80,-14 78,-6 78,0 C 78,6 80,14 86,20 C 98,16 112,18 132,20 Z" fill="#4A3828"/>\n'},
        rename=("Wolf", "Hyena"))
    write("wild_hyena", "ear", part("-14 -66 60 52", "20 -34", "Hyena - big round ear, dark rim.",
        "M 30,-30 C 30,-46 20,-60 6,-60 C -6,-60 -10,-48 -6,-38 C -2,-30 8,-24 18,-24 C 26,-24 30,-26 30,-30 Z",
        "#B89E6E", '    <ellipse cx="10" cy="-42" rx="9" ry="10" fill="#E2D2B0"/>\n'
                   '    <path d="M -12,-50 C -6,-66 14,-70 28,-58 L 34,-70 L -16,-70 Z" fill="#4A3828"/>\n', outline=9))


def wildcat():
    clone("wild_tiger", "wild_wildcat", {
        "#E2782A": "#A8906E", "#C4601E": "#8A7456", "#984818": "#5E4E3A", "#F4A45A": "#C4AE8C", "#F7EEE0": "#EDE4D4",
        "#2E1C14": "#4A3A2A", "#D9707A": "#C08A86", "#C9B53A": "#B8C24A", "#EEE07A": "#E2EA92"}, skip=("ear",),
        rename=("Tiger", "Wildcat"))
    write("wild_wildcat", "ear", part("-8 -82 52 66", "22 -40", "Wildcat - pointed ear with a black lynx tuft.",
        "M 34,-36 C 32,-52 24,-66 14,-74 C 8,-78 2,-72 2,-62 C 2,-50 8,-38 18,-30 C 26,-26 34,-28 34,-36 Z",
        "#A8906E", '    <path d="M 26,-36 C 22,-48 16,-58 10,-64 C 8,-54 10,-44 16,-36 Z" fill="#E6DCC8"/>\n'
                   '    <path d="M 0,-60 L 40,-60 L 40,-90 L 0,-90 Z" fill="#2E241C"/>\n', outline=9,
        after=f'  <path d="M 13,-74 L 9,-82" stroke="{INK}" stroke-width="5" stroke-linecap="round"/>\n'))


# =============================================================================================
# New silhouettes
# =============================================================================================
def bat():
    base, shade, light, mem, bone = "#4E3E58", "#3A2E44", "#6A587A", "#5E4A6A", "#2E2236"
    write("wild_bat", "body", part("-64 -44 100 88", "0 0", "ELYMON Bat - small furry body (wings are separate parts).",
        "M 30,0 C 30,-22 14,-36 -10,-36 C -36,-36 -56,-20 -56,0 C -56,20 -36,36 -10,36 C 14,36 30,22 30,0 Z", base,
        f'    <ellipse cx="-14" cy="-30" rx="40" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-14" cy="30" rx="40" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-12" cy="0" rx="28" ry="14" fill="{light}"/>\n', outline=11))
    write("wild_bat", "head", part("0 -44 100 88", "8 0", "Bat - round head, pug nose, pale muzzle.",
        "M 90,0 C 90,-24 72,-40 50,-40 C 26,-40 8,-24 8,0 C 8,24 26,40 50,40 C 72,40 90,24 90,0 Z", base,
        f'    <ellipse cx="44" cy="-34" rx="36" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="44" cy="34" rx="36" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="76" cy="0" rx="16" ry="18" fill="#8A6E86"/>\n', outline=11,
        after=f'  <path d="M 84,-7 C 92,-6 95,-2 95,0 C 95,2 92,6 84,7 C 82,4 82,-4 84,-7 Z" fill="#C88A9A"/>\n'
              f'  <path d="M 80,-10 L 86,-4 M 80,10 L 86,4" stroke="#F4EEE8" stroke-width="3"/>\n'))
    write("wild_bat", "ear", part("-14 -100 64 76", "30 -30", "Bat - tall pointed ear, pink inside.",
        "M 44,-30 C 40,-56 28,-82 10,-92 C 2,-94 -4,-86 0,-76 C 6,-58 16,-42 28,-28 C 34,-24 46,-24 44,-30 Z", base,
        '    <path d="M 34,-32 C 30,-50 22,-68 10,-80 C 10,-66 16,-50 26,-34 Z" fill="#A87A8E"/>\n', outline=9))
    # Left wing spread to the side (-y); the shoulder is the pivot, the right wing is mirrored.
    mem_path = ("M 8,-26 C 18,-60 20,-110 4,-160 C -6,-140 -20,-132 -34,-136 C -32,-112 -44,-100 -62,-100 "
                "C -54,-80 -60,-64 -76,-56 C -56,-48 -40,-40 -30,-28 Z")
    bones = "M 8,-26 L 4,-160 M 2,-60 L -34,-136 M -2,-52 L -62,-100 M -6,-44 L -76,-56"
    write("wild_bat", "wing", part("-90 -172 112 156", "0 -28", "Bat - leathery wing membrane with finger bones.",
        mem_path, mem,
        f'    <path d="{bones}" fill="none" stroke="{bone}" stroke-width="5" stroke-linecap="round"/>\n'
        f'    <path d="M 4,-150 C -10,-120 -30,-100 -60,-80" fill="none" stroke="{light}" stroke-width="3" opacity="0.6"/>\n',
        outline=8))
    eyes("wild_bat", 56, -16, "#1E1418", "#4A3A44", "#0A0608", r=7.5, note="Bat -")


def spider():
    base, shade, light, mark = "#3E3442", "#2C2430", "#5A4C60", "#B8404A"
    spec = [((24, 16), (70, 66), (104, 96)), ((12, 22), (40, 92), (52, 138)), ((0, 22), (-22, 94), (-30, 140)),
            ((-10, 18), (-56, 76), (-84, 116))]
    write("wild_spider", "body", part_under("-150 -150 270 300", "0 0",
        "ELYMON Spider - round abdomen with a red hourglass, eight jointed legs.",
        legs(spec, "#544658"),
        "M 40,0 C 40,-20 28,-30 12,-30 C 0,-30 -8,-24 -14,-18 C -30,-44 -70,-52 -100,-44 C -126,-36 -140,-18 -140,0 "
        "C -140,18 -126,36 -100,44 C -70,52 -30,44 -14,18 C -8,24 0,30 12,30 C 28,30 40,20 40,0 Z", base,
        f'    <ellipse cx="-80" cy="-34" rx="60" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-80" cy="34" rx="60" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-80" cy="-6" rx="40" ry="12" fill="{light}"/>\n'
        f'    <path d="M -56,-14 L -84,0 L -56,14 L -74,0 Z M -92,-12 L -110,0 L -92,12 L -100,0 Z" fill="{mark}"/>\n'
        f'    <ellipse cx="14" cy="-4" rx="18" ry="8" fill="{light}"/>\n', outline=11))
    write("wild_spider", "head", part("14 -30 80 60", "26 0", "Spider - fangs and a cluster of small eyes.",
        "M 70,0 C 70,-12 62,-20 50,-20 C 36,-20 26,-12 26,0 C 26,12 36,20 50,20 C 62,20 70,12 70,0 Z", base,
        f'    <ellipse cx="44" cy="0" rx="16" ry="10" fill="{light}"/>\n', outline=9,
        after=(f'  <path d="M 66,-10 C 76,-12 82,-6 80,0 M 66,10 C 76,12 82,6 80,0" fill="none" stroke="{INK}" stroke-width="7" stroke-linecap="round"/>\n'
               f'  <path d="M 66,-10 C 76,-12 82,-6 80,0 M 66,10 C 76,12 82,6 80,0" fill="none" stroke="#7A6A70" stroke-width="3" stroke-linecap="round"/>\n'
               + "".join(f'  <circle cx="{x}" cy="{y}" r="2.6" fill="#C0303A"/>\n' for x, y in [(42, -6), (42, 6), (36, -10), (36, 10)]))))
    eyes("wild_spider", 52, -8, "#C0303A", "#F07070", "#2B0A0E", r=6.0, note="Spider -")


def scorpion():
    base, shade, deep, light = "#C8963E", "#A0742C", "#6E4E1C", "#E2B864"
    spec = [((20, 18), (44, 58), (66, 78)), ((4, 22), (16, 66), (24, 98)), ((-14, 22), (-20, 66), (-28, 98)),
            ((-34, 20), (-56, 60), (-76, 86))]
    segs = "".join(f'    <path d="M {x},-30 Q {x - 8},0 {x},30" fill="none" stroke="{deep}" stroke-width="3"/>\n' for x in (-18, -42, -66, -88))
    write("wild_scorpion", "body", part_under("-120 -110 170 220", "0 0", "ELYMON Scorpion - flat segmented body, eight legs.",
        legs(spec, light, 6, 11),
        "M 30,0 C 30,-22 18,-34 0,-34 C -30,-34 -70,-28 -96,-18 C -106,-12 -110,-6 -110,0 C -110,6 -106,12 -96,18 "
        "C -70,28 -30,34 0,34 C 18,34 30,22 30,0 Z", base,
        f'    <ellipse cx="-40" cy="-28" rx="72" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-40" cy="28" rx="72" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-40" cy="0" rx="62" ry="10" fill="{light}"/>\n{segs}', outline=11))
    claw = ("M 74,-40 C 90,-54 112,-58 124,-50 C 130,-46 128,-40 120,-40 C 112,-40 104,-42 98,-38 C 108,-36 118,-32 120,-26 "
            "C 118,-20 106,-20 94,-24 C 86,-26 78,-32 74,-40 Z")
    claw2 = claw.replace("-", "@").replace("@", "-")  # placeholder (mirrored below)
    mirrored = re.sub(r"(-?\d+),(-?\d+)", lambda m: f"{m.group(1)},{-int(m.group(2))}", claw)
    arms = "M 50,-16 L 64,-32 L 76,-38 M 50,16 L 64,32 L 76,38"
    write("wild_scorpion", "head", part("0 -66 140 132", "6 0", "Scorpion - carapace with two big pincers.",
        "M 64,0 C 64,-14 52,-24 36,-24 C 18,-24 6,-14 6,0 C 6,14 18,24 36,24 C 52,24 64,14 64,0 Z", base,
        f'    <ellipse cx="34" cy="0" rx="24" ry="10" fill="{light}"/>\n', outline=10,
        after=(f'  <path d="{arms}" fill="none" stroke="{INK}" stroke-width="13" stroke-linecap="round" stroke-linejoin="round"/>\n'
               f'  <path d="{arms}" fill="none" stroke="{shade}" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/>\n'
               f'  <path d="{claw}" fill="{base}" stroke="{INK}" stroke-width="7" stroke-linejoin="round"/>\n'
               f'  <path d="{mirrored}" fill="{base}" stroke="{INK}" stroke-width="7" stroke-linejoin="round"/>\n')))
    del claw2
    # Segmented tail stretching back, ending in a hooked stinger.
    bulbs = "".join(f'    <ellipse cx="{x}" cy="0" rx="13" ry="11" fill="{light}"/>\n' for x in (-122, -146, -170, -194))
    write("wild_scorpion", "tail", part("-262 -30 166 60", "-104 0", "Scorpion - segmented tail and stinger.",
        "M -104,-12 C -140,-14 -180,-14 -212,-12 C -224,-18 -240,-22 -252,-14 C -258,-8 -256,0 -248,4 C -240,8 -228,6 -220,10 "
        "C -200,14 -150,14 -104,12 Z", base,
        f'{bulbs}    <path d="M -132,-14 L -132,14 M -156,-14 L -156,14 M -180,-14 L -180,14 M -204,-14 L -204,14" stroke="{deep}" stroke-width="3"/>\n',
        outline=9, after=f'  <path d="M -252,-14 L -260,-24" stroke="{INK}" stroke-width="6" stroke-linecap="round"/>\n'))
    eyes("wild_scorpion", 46, -10, "#1E140C", "#4A3A28", "#0A0604", r=6.0, note="Scorpion -")


def crab():
    base, shade, deep, light = "#D8583A", "#B0402A", "#7E2A1C", "#F07A54"
    spec = [((10, 50), (26, 92), (44, 118)), ((-6, 56), (-4, 100), (4, 132)), ((-24, 56), (-34, 98), (-36, 132)),
            ((-40, 50), (-62, 86), (-74, 114))]
    write("wild_crab", "body", part_under("-90 -140 150 280", "0 0", "ELYMON Crab - wide shell, eight walking legs.",
        legs(spec, light, 7, 12),
        "M 40,0 C 40,-40 20,-66 -10,-66 C -50,-66 -70,-40 -70,0 C -70,40 -50,66 -10,66 C 20,66 40,40 40,0 Z", base,
        f'    <ellipse cx="-14" cy="-56" rx="56" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-14" cy="56" rx="56" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-12" cy="0" rx="40" ry="34" fill="{light}"/>\n'
        + "".join(f'    <circle cx="{x}" cy="{y}" r="5" fill="#F8B08E"/>\n' for x, y in [(-20, -16), (-4, 18), (-34, 10), (6, -10)])
        + f'    <path d="M 20,-40 Q 32,0 20,40" fill="none" stroke="{deep}" stroke-width="3"/>\n', outline=12))
    claw = ("M 64,-56 C 82,-76 112,-80 124,-66 C 128,-60 124,-54 116,-56 C 108,-58 100,-58 96,-54 C 106,-50 116,-44 116,-38 "
            "C 112,-30 98,-32 86,-38 C 76,-42 66,-48 64,-56 Z")
    mirrored = re.sub(r"(-?\d+),(-?\d+)", lambda m: f"{m.group(1)},{-int(m.group(2))}", claw)
    arms = "M 40,-24 L 54,-46 L 66,-56 M 40,24 L 54,46 L 66,56"
    write("wild_crab", "head", part("16 -90 120 180", "20 0", "Crab - mouth plate, eye stalks, two big claws.",
        "M 56,0 C 56,-14 48,-22 38,-22 C 28,-22 24,-14 24,0 C 24,14 28,22 38,22 C 48,22 56,14 56,0 Z", shade,
        f'    <ellipse cx="40" cy="0" rx="12" ry="12" fill="{base}"/>\n', outline=9,
        after=(f'  <path d="{arms}" fill="none" stroke="{INK}" stroke-width="14" stroke-linecap="round" stroke-linejoin="round"/>\n'
               f'  <path d="{arms}" fill="none" stroke="{base}" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>\n'
               f'  <path d="{claw}" fill="{base}" stroke="{INK}" stroke-width="7" stroke-linejoin="round"/>\n'
               f'  <path d="{mirrored}" fill="{base}" stroke="{INK}" stroke-width="7" stroke-linejoin="round"/>\n'
               f'  <path d="M 46,-14 L 54,-24 M 46,14 L 54,24" stroke="{INK}" stroke-width="6" stroke-linecap="round"/>\n')))
    eyes("wild_crab", 56, -26, "#1E1410", "#4A3A30", "#0A0604", r=6.0, note="Crab -")


def sea_turtle():
    base, shade, deep, light, skin = "#6E8A4E", "#4E6A38", "#36502A", "#8EAA66", "#9AAE7A"
    scutes = ("    <path d=\"M -10,-22 L 14,-12 L 14,12 L -10,22 L -34,12 L -34,-12 Z M -34,-12 L -58,-22 L -78,-8 L -78,8 "
              "L -58,22 L -34,12 M 14,-12 L 34,-26 M 14,12 L 34,26 M -10,-22 L -14,-50 M -10,22 L -14,50 "
              "M -58,-22 L -64,-48 M -58,22 L -64,48\" fill=\"none\" stroke=\"#3A5428\" stroke-width=\"4\" stroke-linejoin=\"round\"/>\n")
    write("wild_sea_turtle", "body", part("-112 -74 172 148", "0 0", "ELYMON Sea Turtle - domed shell with scutes.",
        "M 50,0 C 50,-40 20,-62 -20,-62 C -70,-62 -100,-36 -100,0 C -100,36 -70,62 -20,62 C 20,62 50,40 50,0 Z", base,
        f'    <ellipse cx="-24" cy="-54" rx="74" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-24" cy="54" rx="74" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-24" cy="0" rx="58" ry="34" fill="{light}"/>\n{scutes}'
        f'    <ellipse cx="-30" cy="-8" rx="24" ry="8" fill="#B4CA8A" opacity="0.6"/>\n', outline=13))
    write("wild_sea_turtle", "head", part("36 -30 80 60", "50 0", "Sea Turtle - blunt scaly head.",
        "M 104,0 C 104,-14 94,-22 80,-22 C 64,-22 50,-14 50,0 C 50,14 64,22 80,22 C 94,22 104,14 104,0 Z", skin,
        f'    <ellipse cx="78" cy="-16" rx="22" ry="7" fill="#7E9460"/>\n'
        f'    <ellipse cx="78" cy="16" rx="22" ry="7" fill="#7E9460"/>\n'
        + "".join(f'    <ellipse cx="{x}" cy="{y}" rx="5" ry="4" fill="#7E9460"/>\n' for x, y in [(70, 0), (84, -6), (84, 6)]),
        outline=10))
    write("wild_sea_turtle", "paw", part("-16 -24 80 48", "0 0", "Sea Turtle - long paddle flipper.",
        "M -10,0 C -10,-10 0,-16 14,-18 C 34,-20 52,-12 58,-4 C 60,0 58,4 52,6 C 40,14 20,16 6,12 C -4,10 -10,6 -10,0 Z", skin,
        '    <ellipse cx="20" cy="-6" rx="18" ry="5" fill="#B4C696"/>\n', outline=8))
    write("wild_sea_turtle", "tail", part("-126 -14 32 28", "-98 0", "Sea Turtle - short pointed tail.",
        "M -98,-8 L -122,0 L -98,8 Z", skin, "", outline=7))
    eyes("wild_sea_turtle", 86, -12, "#2A1E12", "#5A4630", "#0E0804", r=6.0, note="Sea Turtle -")


def crocodile():
    base, shade, deep, light, belly = "#5E7A3E", "#46602E", "#304420", "#7A9650", "#C8C496"
    ridges = "".join(f'    <ellipse cx="{x}" cy="{s * 11}" rx="8" ry="6" fill="{deep}"/>\n' for x in range(-136, 20, 16) for s in (-1, 1))
    write("wild_crocodile", "body", part("-164 -52 216 104", "0 0", "ELYMON Crocodile - long armoured body, double row of scutes.",
        "M 40,0 C 40,-24 26,-38 0,-40 C -50,-44 -110,-38 -140,-24 C -150,-16 -154,-8 -154,0 C -154,8 -150,16 -140,24 "
        "C -110,38 -50,44 0,40 C 26,38 40,24 40,0 Z", base,
        f'    <ellipse cx="-56" cy="-36" rx="100" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-56" cy="36" rx="100" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-56" cy="0" rx="90" ry="22" fill="{light}"/>\n{ridges}', outline=12))
    teeth = "".join(f'  <path d="M {x},{s * 17} L {x + 4},{s * 24} L {x + 8},{s * 17}" fill="#FFFDF2" stroke="{INK}" stroke-width="2"/>\n'
                    for x in range(84, 148, 14) for s in (-1, 1))
    write("wild_crocodile", "head", part("0 -44 172 88", "8 0", "Crocodile - long flat snout, teeth along the jaw, raised eyes.",
        "M 160,0 C 160,-10 152,-16 140,-17 C 110,-20 80,-24 56,-30 C 30,-36 8,-26 8,0 C 8,26 30,36 56,30 C 80,24 110,20 140,17 "
        "C 152,16 160,10 160,0 Z", base,
        f'    <ellipse cx="50" cy="-28" rx="44" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="50" cy="28" rx="44" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="80" cy="0" rx="70" ry="10" fill="{light}"/>\n'
        f'    <ellipse cx="40" cy="-20" rx="14" ry="10" fill="{deep}"/>\n'
        f'    <ellipse cx="40" cy="20" rx="14" ry="10" fill="{deep}"/>\n', outline=11,
        after=teeth + f'  <ellipse cx="152" cy="-5" rx="2.5" ry="2" fill="{INK}"/>\n  <ellipse cx="152" cy="5" rx="2.5" ry="2" fill="{INK}"/>\n'))
    tail_ridge = "".join(f'    <ellipse cx="{x}" cy="0" rx="7" ry="5" fill="{deep}"/>\n' for x in range(-168, -300, -18))
    write("wild_crocodile", "tail", part("-330 -30 186 60", "-148 0", "Crocodile - long heavy tail with a scute ridge.",
        "M -146,-22 C -190,-20 -250,-14 -300,-6 C -310,-4 -314,-2 -314,0 C -314,2 -310,4 -300,6 C -250,14 -190,20 -146,22 Z", base,
        f'    <ellipse cx="-220" cy="-12" rx="80" ry="6" fill="{shade}"/>\n'
        f'    <ellipse cx="-220" cy="12" rx="80" ry="6" fill="{shade}"/>\n{tail_ridge}', outline=11))
    claw_paw("wild_crocodile", shade, belly, "Crocodile - splayed clawed foot.", 0.95)
    eyes("wild_crocodile", 40, -22, "#B8C23A", "#E4EC8A", "#2B1D1A", r=8.0, note="Crocodile -", lash="#46602E")


def salamander():
    base, shade, light, spot, core = "#3A2C2C", "#2A2020", "#4E3A36", "#F08A34", "#FFC070"
    spots = "".join(f'    <ellipse cx="{x}" cy="{y}" rx="{r}" ry="{r * 0.8:.1f}" fill="{spot}"/>\n'
                    f'    <ellipse cx="{x}" cy="{y}" rx="{r * 0.45:.1f}" ry="{r * 0.35:.1f}" fill="{core}"/>\n'
                    for x, y, r in [(-10, -12, 7), (-36, 10, 8), (-60, -10, 7), (-84, 8, 6), (6, 12, 5), (-98, -6, 5)])
    write("wild_salamander", "body", part("-124 -34 164 68", "0 0", "ELYMON Salamander - slender charcoal lizard, warm ember spots.",
        "M 30,0 C 30,-16 18,-24 0,-24 C -40,-26 -80,-22 -104,-14 C -112,-10 -114,-4 -114,0 C -114,4 -112,10 -104,14 "
        "C -80,22 -40,26 0,24 C 18,24 30,16 30,0 Z", base,
        f'    <ellipse cx="-40" cy="-20" rx="70" ry="7" fill="{shade}"/>\n'
        f'    <ellipse cx="-40" cy="20" rx="70" ry="7" fill="{shade}"/>\n'
        f'    <ellipse cx="-40" cy="0" rx="62" ry="7" fill="{light}"/>\n{spots}', outline=10))
    write("wild_salamander", "head", part("0 -30 96 60", "8 0", "Salamander - rounded wedge head.",
        "M 84,0 C 84,-12 74,-20 58,-22 C 36,-24 8,-18 8,0 C 8,18 36,24 58,22 C 74,20 84,12 84,0 Z", base,
        f'    <ellipse cx="44" cy="0" rx="26" ry="8" fill="{light}"/>\n'
        f'    <ellipse cx="30" cy="-10" rx="7" ry="5" fill="{spot}"/>\n    <ellipse cx="30" cy="10" rx="7" ry="5" fill="{spot}"/>\n',
        outline=10))
    tspots = "".join(f'    <ellipse cx="{x}" cy="0" rx="7" ry="5" fill="{spot}"/>\n' for x in (-128, -160, -192))
    write("wild_salamander", "tail", part("-232 -20 128 40", "-106 0", "Salamander - long tapering tail with spots.",
        "M -104,-12 C -140,-12 -180,-8 -210,-3 C -222,-1 -226,0 -226,0 C -226,0 -222,1 -210,3 C -180,8 -140,12 -104,12 Z",
        base, f'    <ellipse cx="-160" cy="-6" rx="56" ry="3" fill="{light}"/>\n{tspots}', outline=9))
    paw("wild_salamander", shade, "#5A4440", "Salamander - small splayed foot.")
    eyes("wild_salamander", 56, -14, "#E8A02C", "#F8D27A", "#2B1D1A", r=7.5, note="Salamander -")


def magma_beetle():
    base, shade, light, seam, crack, hot = "#3A3236", "#2A2428", "#54484E", "#1A1418", "#E8662A", "#FFB060"
    spec = [((18, 40), (40, 78), (64, 96)), ((-16, 50), (-14, 92), (-8, 122)), ((-50, 46), (-72, 82), (-90, 106))]
    cracks = ("M -10,-50 L -20,-34 L -10,-22 L -24,-8 M -60,-44 L -52,-30 L -64,-18 M 0,40 L -14,30 L -6,16 "
              "M -56,46 L -66,32 L -54,22 L -62,10 M -88,-24 L -76,-14")
    write("wild_magma_beetle", "body", part_under("-130 -132 210 264", "0 0",
        "ELYMON Magma Beetle - basalt carapace split by glowing lava cracks, six legs.",
        legs(spec, "#4A3E44", 8, 13),
        "M 44,0 C 44,-36 22,-58 -16,-58 C -70,-58 -104,-34 -104,0 C -104,34 -70,58 -16,58 C 22,58 44,36 44,0 Z", base,
        f'    <ellipse cx="-30" cy="-50" rx="74" ry="12" fill="{shade}"/>\n'
        f'    <ellipse cx="-30" cy="50" rx="74" ry="12" fill="{shade}"/>\n'
        f'    <ellipse cx="-30" cy="-22" rx="50" ry="14" fill="{light}"/>\n'
        f'    <ellipse cx="-30" cy="22" rx="50" ry="14" fill="{light}"/>\n'
        f'    <path d="M -104,0 L 24,0" stroke="{seam}" stroke-width="5"/>\n'
        f'    <path d="{cracks}" fill="none" stroke="{crack}" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/>\n'
        f'    <path d="{cracks}" fill="none" stroke="{hot}" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/>\n',
        outline=13))
    horn = "M 78,-6 C 96,-8 112,-16 122,-30 C 126,-22 122,-10 112,-2 C 104,4 92,6 80,6 Z"
    write("wild_magma_beetle", "head", part("24 -40 112 80", "34 0", "Magma Beetle - armoured head with a hooked horn and mandibles.",
        "M 86,0 C 86,-16 76,-28 58,-28 C 42,-28 34,-18 34,0 C 34,18 42,28 58,28 C 76,28 86,16 86,0 Z", base,
        f'    <ellipse cx="56" cy="-8" rx="20" ry="8" fill="{light}"/>\n'
        f'    <path d="M 46,-20 L 52,-10 L 46,0" fill="none" stroke="{crack}" stroke-width="3"/>\n', outline=10,
        after=(f'  <path d="M 80,-18 C 92,-22 98,-16 96,-10 M 80,18 C 92,22 98,16 96,10" fill="none" stroke="{INK}" stroke-width="7" stroke-linecap="round"/>\n'
               f'  <path d="{horn}" fill="#4A3E44" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/>\n'
               f'  <path d="M 96,-6 C 106,-10 114,-16 118,-24" fill="none" stroke="{crack}" stroke-width="2.5"/>\n')))
    eyes("wild_magma_beetle", 70, -16, "#E8862A", "#FFC070", "#2B1D1A", r=6.0, note="Magma Beetle -")


def cinder_toad():
    base, shade, deep, light, ember = "#6A5A50", "#54463E", "#3C302A", "#86746A", "#E8743A"
    warts = "".join(f'    <ellipse cx="{x}" cy="{y}" rx="{r}" ry="{r * 0.85:.1f}" fill="{light}"/>\n' for x, y, r in
                    [(-10, -34, 11), (-40, -20, 9), (-58, 30, 12), (-24, 40, 9), (0, 14, 8), (-70, -6, 10), (-36, 6, 11)])
    embers = "".join(f'    <ellipse cx="{x}" cy="{y}" rx="5" ry="4" fill="{ember}"/>\n' for x, y in
                     [(-10, -34), (-58, 30), (-36, 6), (-70, -6)])
    write("wild_cinder_toad", "body", part("-98 -74 146 148", "0 0", "ELYMON Cinder Toad - squat rocky body with ember warts.",
        "M 36,0 C 36,-40 14,-62 -22,-62 C -62,-62 -86,-38 -86,0 C -86,38 -62,62 -22,62 C 14,62 36,40 36,0 Z", base,
        f'    <ellipse cx="-24" cy="-54" rx="62" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-24" cy="54" rx="62" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="-24" cy="-62" rx="54" ry="6" fill="{deep}"/>\n'
        f'    <ellipse cx="-24" cy="62" rx="54" ry="6" fill="{deep}"/>\n{warts}{embers}', outline=13))
    write("wild_cinder_toad", "head", part("0 -58 108 116", "12 0", "Cinder Toad - wide flat head, long mouth line.",
        "M 96,0 C 96,-26 80,-44 54,-46 C 28,-48 12,-30 12,0 C 12,30 28,48 54,46 C 80,44 96,26 96,0 Z", base,
        f'    <ellipse cx="50" cy="-40" rx="40" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="50" cy="40" rx="40" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="64" cy="0" rx="26" ry="20" fill="{light}"/>\n', outline=12,
        after=(f'  <path d="M 92,-18 C 84,-8 84,8 92,18" fill="none" stroke="{deep}" stroke-width="4" stroke-linecap="round"/>\n'
               f'  <ellipse cx="90" cy="-6" rx="2.5" ry="2" fill="{INK}"/>\n  <ellipse cx="90" cy="6" rx="2.5" ry="2" fill="{INK}"/>\n')))
    write("wild_cinder_toad", "paw", part("-30 -30 76 60", "0 0", "Cinder Toad - broad webbed foot.",
        "M -18,0 C -18,-14 -6,-20 6,-18 L 30,-24 C 36,-24 38,-18 32,-14 L 22,-8 L 36,-4 C 42,0 42,4 36,6 L 22,8 L 32,14 "
        "C 38,18 36,24 30,24 L 6,18 C -6,20 -18,14 -18,0 Z", shade,
        f'    <ellipse cx="0" cy="-4" rx="10" ry="5" fill="{light}"/>\n', outline=8))
    eyes("wild_cinder_toad", 52, -30, "#E89A2A", "#FFD27A", "#2B1D1A", r=12.0, note="Cinder Toad -")


if __name__ == "__main__":
    wild_starters()
    reindeer()
    snow_wolf()
    polar_bear()
    hyena()
    wildcat()
    bat()
    spider()
    scorpion()
    crab()
    sea_turtle()
    crocodile()
    salamander()
    magma_beetle()
    cinder_toad()
    print("4B-2 wildlife rigs written")
