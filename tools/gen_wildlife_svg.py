"""Phase 4B wildlife rigs (SVG parts in the pet rig format, assets/svg/pets/<species>/a/).

Same conventions as the approved Spirit pets (docs/ART_DIRECTION.md 10b/10c): pet-centred
coordinates facing +X, data-units="4" (4 SVG units = 1 art unit, art radius 30 = 120 units),
data-pivot in pet space, only the left ear / eye authored (the right one is mirrored), shading
clipped to the silhouette, one ink outline drawn last. Wild animals have natural coats: no element
markings, no glowing accents. The wild fox is the approved Red Fox C silhouette in a natural coat.

Run:  python tools/gen_wildlife_svg.py </dev/null
"""
import math
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "pets")
INK = "#2B1D1A"


def write(species, part, text):
    d = os.path.join(ROOT, species, "a")
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, part + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def part(view, pivot, comment, sil, base, shading, outline=13, after=""):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{pivot}">\n'
            f'  <!-- {comment} -->\n'
            f'  <defs>\n    <path id="sil" d="{sil}"/>\n    <clipPath id="clip"><use href="#sil"/></clipPath>\n  </defs>\n'
            f'  <use href="#sil" fill="{base}"/>\n'
            f'  <g clip-path="url(#clip)">\n{shading}  </g>\n'
            f'  <use href="#sil" fill="none" stroke="{INK}" stroke-width="{outline}"/>\n{after}</svg>\n')


def eyes(species, cx, cy, iris, light, pupil, r=15.0, note="", lash=None):
    view = f"{cx - 26} {cy - 26} 52 52"
    piv = f"{cx} {cy}"
    lash_svg = f'  <path d="M {cx - 6},{cy - r + 2} Q {cx - 12},{cy - r - 6} {cx - 20},{cy - r - 6}" fill="none" stroke="{INK}" stroke-width="4"/>\n' if lash else ""
    write(species, "eye_open",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{piv}">\n'
          f'  <!-- {note} left eye, open. -->\n{lash_svg}'
          f'  <ellipse cx="{cx}" cy="{cy}" rx="{r + 2}" ry="{r + 0.5}" fill="{INK}"/>\n'
          f'  <ellipse cx="{cx + 1.5}" cy="{cy}" rx="{r - 2}" ry="{r - 3}" fill="{iris}"/>\n'
          f'  <ellipse cx="{cx - 3}" cy="{cy}" rx="{r * 0.45}" ry="{r * 0.65}" fill="{light}"/>\n'
          f'  <ellipse cx="{cx + 3}" cy="{cy}" rx="{r * 0.42}" ry="{r * 0.4}" fill="{pupil}"/>\n'
          f'  <ellipse cx="{cx - 6}" cy="{cy - 5}" rx="{r * 0.34}" ry="{r * 0.29}" fill="#FFFFFF"/>\n'
          f'  <circle cx="{cx + 8}" cy="{cy + 5}" r="2.2" fill="#FFFFFF"/>\n</svg>\n')
    write(species, "eye_closed",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{piv}">\n'
          f'  <!-- {note} left eye, blinking. -->\n'
          f'  <path d="M {cx - 6},{cy - r} Q {cx + 10},{cy} {cx - 6},{cy + r}" fill="none" stroke="{INK}" stroke-width="6"/>\n</svg>\n')
    write(species, "eye_happy",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{piv}">\n'
          f'  <!-- {note} left eye, content (^). -->\n'
          f'  <path d="M {cx + 8},{cy - r} Q {cx - 10},{cy} {cx + 8},{cy + r}" fill="none" stroke="{INK}" stroke-width="6"/>\n</svg>\n')
    write(species, "eye_focus",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{piv}">\n'
          f'  <!-- {note} left eye, alarmed / angry: lowered lid, narrow pupil. -->\n'
          f'  <ellipse cx="{cx}" cy="{cy}" rx="{r + 2}" ry="{r + 0.5}" fill="{INK}"/>\n'
          f'  <ellipse cx="{cx + 1.5}" cy="{cy}" rx="{r - 2}" ry="{r - 3}" fill="{iris}"/>\n'
          f'  <ellipse cx="{cx + 4}" cy="{cy}" rx="{r * 0.42}" ry="{r * 0.18}" fill="{pupil}"/>\n'
          f'  <path d="M {cx - 22},{cy - r - 6} L {cx - 1},{cy - r + 2} Q {cx - 5},{cy} {cx - 1},{cy + r - 2} L {cx - 22},{cy + r + 6} Z" fill="{lash or iris}"/>\n'
          f'  <path d="M {cx - 1},{cy - r + 1} Q {cx - 5},{cy} {cx},{cy + r - 1}" fill="none" stroke="{INK}" stroke-width="5"/>\n'
          f'  <circle cx="{cx + 8}" cy="{cy + 5}" r="2" fill="#FFFFFF"/>\n</svg>\n')


def paw(species, base, toe, note):
    write(species, "paw", part("-28 -24 56 48", "0 0", note,
                               "M -16,0 C -16,-12 -6,-15 4,-14 C 10,-16 16,-13 18,-8 C 22,-6 22,6 18,8 C 16,13 10,16 4,14 C -6,15 -16,12 -16,0 Z",
                               base,
                               f'    <path d="M 6,-20 C 14,-18 26,-10 26,0 C 26,10 14,18 6,20 Z" fill="{toe}"/>\n'
                               f'    <ellipse cx="-4" cy="-4" rx="8" ry="4" fill="#FFFFFF" opacity="0.18"/>\n',
                               outline=9))


def hoof(species, base, note):
    write(species, "paw", part("-24 -20 48 40", "0 0", note,
                               "M -12,0 C -12,-10 -4,-13 4,-12 C 12,-12 17,-6 17,0 C 17,6 12,12 4,12 C -4,13 -12,10 -12,0 Z",
                               base,
                               '    <path d="M 8,-14 L 10,0 L 8,14" fill="none" stroke="#1E1410" stroke-width="3"/>\n'
                               '    <ellipse cx="-2" cy="-5" rx="6" ry="3" fill="#FFFFFF" opacity="0.2"/>\n',
                               outline=8))


# ---------------------------------------------------------------------------------------------
# Wild Fox: Red Fox C silhouette in a natural red coat (no ember marks, no forehead flame).
# ---------------------------------------------------------------------------------------------
def wild_fox():
    src = os.path.join(ROOT, "red_fox", "c")
    fur = {"#F5A43C": "#D86A2C", "#D97A22": "#B5511F", "#B5591A": "#8C3B17", "#FFC766": "#EE9152",
           "#FFE3A6": "#F6BE8A", "#C56A1E": "#A4461A",
           # eyes: jade -> amber
           "#3FC7BE": "#D9982C", "#8BE8DD": "#F3CB6A", "#123B3A": "#2B1D1A"}
    for name in ["body", "head", "ear", "tail", "paw", "eye_open", "eye_closed", "eye_happy", "eye_focus"]:
        with open(os.path.join(src, name + ".svg"), encoding="utf-8") as f:
            s = f.read()
        s = s.replace("Red Fox C", "Wild Fox (Red Fox C silhouette, natural coat)")
        s = s.replace('"Spirit Ember"', "")
        if name == "head":
            # no ember cheek stripes: they become soft fur lines
            s = s.replace('stroke="#D9362B" stroke-width="5"', 'stroke="#A4461A" stroke-width="3"')
            s = s.replace('stroke="#D9362B" stroke-width="4"', 'stroke="#A4461A" stroke-width="2.5"')
        if name == "ear":
            # dark ear backs and tip instead of the glowing flame
            s = s.replace('fill="#FFE27A"', 'fill="#F2E2CC"').replace('fill="#FFF6C2"', 'fill="#FFFFFF"')
            s = s.replace('fill="#D9362B"', f'fill="{INK}"')
        if name == "tail":
            # the classic white tail tip instead of ember wisps
            s = s.replace('fill="#D9362B"', 'fill="#F7F1E8"').replace('fill="#FFE27A"', 'fill="#FFFFFF"')
            s = s.replace("spirit tail that forks into two ember-tipped flame wisps", "brush tail with a white tip")
        if name.startswith("eye"):
            s = s.replace('stroke="#D9362B" stroke-width="4.5"', 'stroke="#8C3B17" stroke-width="3"')
        for a, b in fur.items():
            s = s.replace(a, b).replace(a.lower(), b)
        write("wild_fox", name, s)


# ---------------------------------------------------------------------------------------------
# Rabbit: round egg body, big dark eyes, long ears laid back, cotton tail.
# ---------------------------------------------------------------------------------------------
def rabbit():
    base, shade, deep, light, cream = "#B89577", "#95735A", "#72563F", "#D6B898", "#F3E6D6"
    write("wild_rabbit", "body", part("-120 -66 160 132", "0 0", "ELYMON Rabbit - soft egg-shaped body, fluffy flanks.",
        "M 30,0 C 30,-30 12,-52 -26,-54 Q -40,-60 -54,-54 C -80,-52 -104,-34 -108,0 C -104,34 -80,52 -54,54 Q -40,60 -26,54 C 12,52 30,30 30,0 Z",
        base,
        f'    <ellipse cx="-40" cy="-50" rx="84" ry="20" fill="{shade}"/>\n'
        f'    <ellipse cx="-40" cy="50" rx="84" ry="20" fill="{shade}"/>\n'
        f'    <ellipse cx="-44" cy="-60" rx="74" ry="8" fill="{deep}"/>\n'
        f'    <ellipse cx="-44" cy="60" rx="74" ry="8" fill="{deep}"/>\n'
        f'    <ellipse cx="-40" cy="0" rx="54" ry="17" fill="{light}"/>\n'
        f'    <ellipse cx="-34" cy="-4" rx="24" ry="5" fill="#ECDCC4"/>\n'
        f'    <ellipse cx="22" cy="0" rx="16" ry="38" fill="{deep}" opacity="0.45"/>\n'
        f'    <path d="M -12,-34 Q -22,-30 -30,-33" fill="none" stroke="{deep}" stroke-width="3"/>\n'
        f'    <path d="M -62,32 Q -72,28 -80,31" fill="none" stroke="{deep}" stroke-width="3"/>\n'))
    write("wild_rabbit", "head", part("-6 -54 110 108", "8 0", "Rabbit - round head, cream muzzle, pink nose.",
        "M 94,0 C 94,-22 78,-42 50,-44 C 22,-46 2,-30 2,0 C 2,30 22,46 50,44 C 78,42 94,22 94,0 Z",
        base,
        f'    <ellipse cx="34" cy="-40" rx="48" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="34" cy="40" rx="48" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="34" cy="0" rx="30" ry="20" fill="{light}"/>\n'
        f'    <ellipse cx="82" cy="0" rx="20" ry="26" fill="{cream}"/>\n'
        f'    <ellipse cx="76" cy="-16" rx="10" ry="6" fill="#E6D4BE"/>\n'
        f'    <ellipse cx="76" cy="16" rx="10" ry="6" fill="#E6D4BE"/>\n',
        after=f'  <path d="M 90,-6 C 96,-6 99,-3 99,0 C 99,3 96,6 90,6 C 87,4 87,-4 90,-6 Z" fill="#E07A8A"/>\n'
              f'  <path d="M 99,0 L 104,0" stroke="{INK}" stroke-width="2"/>\n'))
    write("wild_rabbit", "ear", part("-80 -64 130 60", "30 -22", "Rabbit - long ear laid back along the body, pink inside.",
        "M 40,-20 C 30,-34 6,-44 -36,-48 C -60,-50 -74,-42 -66,-32 C -50,-22 -20,-16 22,-12 C 34,-10 44,-12 40,-20 Z",
        base,
        f'    <path d="M 34,-20 C 22,-28 0,-34 -36,-38 C -50,-39 -56,-34 -50,-30 C -34,-24 -8,-21 22,-18 Z" fill="#E8A9A0"/>\n'
        f'    <ellipse cx="-58" cy="-40" rx="16" ry="12" fill="{deep}"/>\n',
        outline=10))
    write("wild_rabbit", "tail", part("-140 -26 50 52", "-100 0", "Rabbit - cotton puff tail.",
        "M -98,0 C -98,-12 -106,-19 -116,-19 C -127,-19 -135,-10 -135,0 C -135,10 -127,19 -116,19 C -106,19 -98,12 -98,0 Z",
        "#F6F0E8", '    <ellipse cx="-110" cy="6" rx="16" ry="10" fill="#DCD2C4"/>\n    <circle cx="-122" cy="-6" r="6" fill="#FFFFFF"/>\n', outline=9))
    paw("wild_rabbit", shade, cream, "Rabbit - small paw with cream toes.")
    eyes("wild_rabbit", 60, -22, "#4A2E22", "#7A5440", "#1A100C", r=15.5, note="Rabbit -")


# ---------------------------------------------------------------------------------------------
# Deer: long body, white rump, long muzzle, big leaf ears, branching antlers (static crest).
# ---------------------------------------------------------------------------------------------
def deer():
    base, shade, deep, light, pale = "#C48A52", "#A06A3C", "#7A4E2A", "#DEAE78", "#F2E2C8"
    write("wild_deer", "body", part("-176 -56 220 112", "0 0", "ELYMON Deer - long tan body, darker spine, white rump patch.",
        "M 34,0 C 34,-26 22,-42 -10,-44 C -60,-46 -120,-42 -148,-30 C -162,-22 -168,-10 -168,0 C -168,10 -162,22 -148,30 C -120,42 -60,46 -10,44 C 22,42 34,26 34,0 Z",
        base,
        f'    <ellipse cx="-66" cy="-42" rx="110" ry="15" fill="{shade}"/>\n'
        f'    <ellipse cx="-66" cy="42" rx="110" ry="15" fill="{shade}"/>\n'
        f'    <ellipse cx="-70" cy="-50" rx="100" ry="6" fill="{deep}"/>\n'
        f'    <ellipse cx="-70" cy="50" rx="100" ry="6" fill="{deep}"/>\n'
        f'    <ellipse cx="-62" cy="0" rx="92" ry="12" fill="{light}"/>\n'
        f'    <ellipse cx="-62" cy="0" rx="88" ry="4" fill="#8E5C32" opacity="0.6"/>\n'
        f'    <ellipse cx="-160" cy="0" rx="18" ry="26" fill="{pale}"/>\n'
        f'    <ellipse cx="24" cy="0" rx="18" ry="34" fill="{deep}" opacity="0.4"/>\n'))
    write("wild_deer", "head", part("-6 -40 136 80", "8 0", "Deer - long muzzle, dark nose, pale eye patches.",
        "M 124,0 C 124,-10 116,-16 104,-18 C 86,-22 70,-30 50,-32 C 26,-34 4,-22 4,0 C 4,22 26,34 50,32 C 70,30 86,22 104,18 C 116,16 124,10 124,0 Z",
        base,
        f'    <ellipse cx="40" cy="-30" rx="44" ry="12" fill="{shade}"/>\n'
        f'    <ellipse cx="40" cy="30" rx="44" ry="12" fill="{shade}"/>\n'
        f'    <ellipse cx="48" cy="0" rx="40" ry="12" fill="{light}"/>\n'
        f'    <ellipse cx="66" cy="-14" rx="14" ry="9" fill="{pale}"/>\n'
        f'    <ellipse cx="66" cy="14" rx="14" ry="9" fill="{pale}"/>\n'
        f'    <ellipse cx="112" cy="0" rx="14" ry="16" fill="#5A3A26"/>\n',
        outline=12,
        after=f'  <ellipse cx="118" cy="-4" rx="3.5" ry="2" fill="#FFFFFF" opacity="0.6"/>\n'))
    write("wild_deer", "ear", part("-36 -76 76 60", "26 -26", "Deer - large leaf ear, cream inside.",
        "M 34,-24 C 24,-40 6,-60 -14,-66 C -26,-70 -32,-60 -24,-50 C -12,-38 4,-28 20,-20 C 28,-18 36,-18 34,-24 Z",
        base,
        f'    <path d="M 26,-24 C 18,-36 4,-50 -12,-56 C -18,-58 -20,-52 -16,-48 C -6,-40 6,-32 18,-24 Z" fill="#F0DCC0"/>\n'
        f'    <path d="M 40,-40 C 20,-60 0,-70 -30,-74 L -30,-60 C -10,-56 10,-46 30,-30 Z" fill="{shade}" opacity="0.6"/>\n',
        outline=10))
    # antlers: bone tines with an ink outline, drawn as strokes (static crest)
    def antler(sign):
        pts = [(36, -14), (24, -40), (8, -66), (-10, -86)]
        d = "M " + " L ".join(f"{x},{y * sign}" for x, y in pts)
        tines = [((24, -40), (40, -62)), ((8, -66), (26, -86)), ((8, -66), (-14, -70))]
        t = "".join(f" M {a[0]},{a[1] * sign} L {b[0]},{b[1] * sign}" for a, b in tines)
        return d + t
    path = antler(1) + " " + antler(-1)
    write("wild_deer", "crest",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="-12 -100 90 200" data-units="4" data-pivot="30 0">\n'
          f'  <!-- Deer - branching antlers (bone, inked), static; set forward on the crown. -->\n'
          f'  <g transform="translate(18,0)">\n'
          f'  <path d="{path}" fill="none" stroke="{INK}" stroke-width="13" stroke-linecap="round" stroke-linejoin="round"/>\n'
          f'  <path d="{path}" fill="none" stroke="#E8DCC4" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/>\n'
          f'  <path d="M 30,-24 L 16,-52 M 30,24 L 16,52" fill="none" stroke="#FFF8EA" stroke-width="2.5" stroke-linecap="round"/>\n'
          f'  </g>\n'
          f'</svg>\n')
    write("wild_deer", "tail", part("-206 -22 52 44", "-158 0", "Deer - short tail, white underside.",
        "M -158,0 C -158,-10 -170,-15 -184,-13 C -194,-11 -199,-5 -199,0 C -199,5 -194,11 -184,13 C -170,15 -158,10 -158,0 Z",
        base, f'    <ellipse cx="-182" cy="4" rx="16" ry="7" fill="#F8F0E2"/>\n', outline=9))
    hoof("wild_deer", "#4A3326", "Deer - small dark hoof.")
    eyes("wild_deer", 64, -20, "#3A2418", "#6A4630", "#140C08", r=13.5, note="Deer -", lash="#A06A3C")


# ---------------------------------------------------------------------------------------------
# Wild Boar: barrel body with a bristle ridge, wedge head, snout disc and tusks.
# ---------------------------------------------------------------------------------------------
def boar():
    base, shade, deep, light = "#6E4C38", "#563B2B", "#3E2A1F", "#8C6649"
    ridge = "M 24,0 " + " ".join(f"L {x},{-7 if i % 2 == 0 else 7}" for i, x in enumerate(range(16, -124, -10))) + " L -126,0"
    write("wild_boar", "body", part("-148 -72 196 144", "0 0", "ELYMON Wild Boar - heavy barrel body with a dark bristle ridge.",
        "M 36,0 C 36,-34 20,-58 -20,-60 C -70,-62 -112,-50 -128,-28 C -136,-14 -138,-6 -138,0 C -138,6 -136,14 -128,28 C -112,50 -70,62 -20,60 C 20,58 36,34 36,0 Z",
        base,
        f'    <ellipse cx="-50" cy="-56" rx="100" ry="22" fill="{shade}"/>\n'
        f'    <ellipse cx="-50" cy="56" rx="100" ry="22" fill="{shade}"/>\n'
        f'    <ellipse cx="-54" cy="-66" rx="88" ry="9" fill="{deep}"/>\n'
        f'    <ellipse cx="-54" cy="66" rx="88" ry="9" fill="{deep}"/>\n'
        f'    <ellipse cx="-50" cy="0" rx="72" ry="24" fill="{light}"/>\n'
        f'    <path d="{ridge}" fill="none" stroke="#2E1E14" stroke-width="9" stroke-linejoin="round"/>\n'
        f'    <path d="{ridge}" fill="none" stroke="#4A3324" stroke-width="4" stroke-linejoin="round"/>\n'
        f'    <ellipse cx="26" cy="0" rx="20" ry="44" fill="{deep}" opacity="0.45"/>\n'))
    write("wild_boar", "head", part("-6 -54 146 108", "10 0", "Wild Boar - wedge head, pink-brown snout disc, curved tusks.",
        "M 128,0 C 128,-14 120,-22 108,-24 C 92,-28 74,-40 50,-42 C 24,-44 2,-30 2,0 C 2,30 24,44 50,42 C 74,40 92,28 108,24 C 120,22 128,14 128,0 Z",
        base,
        f'    <ellipse cx="44" cy="-40" rx="52" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="44" cy="40" rx="52" ry="14" fill="{shade}"/>\n'
        f'    <ellipse cx="50" cy="0" rx="42" ry="16" fill="{light}"/>\n'
        f'    <path d="M 20,0 L 76,0" stroke="#2E1E14" stroke-width="6"/>\n',
        after=(f'  <ellipse cx="124" cy="0" rx="10" ry="17" fill="{INK}"/>\n'
               f'  <ellipse cx="124" cy="0" rx="7" ry="14" fill="#C48E78"/>\n'
               f'  <ellipse cx="126" cy="-5" rx="2.2" ry="3" fill="#5A3428"/>\n'
               f'  <ellipse cx="126" cy="5" rx="2.2" ry="3" fill="#5A3428"/>\n'
               f'  <path d="M 104,-22 C 116,-30 126,-36 130,-46" fill="none" stroke="{INK}" stroke-width="9" stroke-linecap="round"/>\n'
               f'  <path d="M 104,-22 C 116,-30 126,-36 130,-46" fill="none" stroke="#F2E8D0" stroke-width="4.5" stroke-linecap="round"/>\n'
               f'  <path d="M 104,22 C 116,30 126,36 130,46" fill="none" stroke="{INK}" stroke-width="9" stroke-linecap="round"/>\n'
               f'  <path d="M 104,22 C 116,30 126,36 130,46" fill="none" stroke="#F2E8D0" stroke-width="4.5" stroke-linecap="round"/>\n')))
    write("wild_boar", "ear", part("-10 -70 62 44", "30 -34", "Wild Boar - small pointed ear.",
        "M 38,-30 C 30,-44 18,-58 2,-62 C -6,-64 -8,-56 -4,-50 C 4,-40 14,-32 24,-26 C 30,-23 40,-24 38,-30 Z",
        base, f'    <path d="M 30,-30 C 24,-40 14,-50 4,-54 C 8,-46 14,-38 22,-30 Z" fill="#A27A62"/>\n', outline=9))
    write("wild_boar", "tail", part("-190 -20 64 40", "-132 0", "Wild Boar - thin tail with a dark tuft.",
        "M -130,-3 L -166,-4 C -176,-10 -186,-6 -186,0 C -186,6 -176,10 -166,4 L -130,3 Z",
        shade, f'    <ellipse cx="-176" cy="0" rx="12" ry="9" fill="{deep}"/>\n', outline=7))
    hoof("wild_boar", "#2E1E14", "Wild Boar - dark hoof.")
    eyes("wild_boar", 72, -24, "#2A1A12", "#5A3A26", "#0E0806", r=10.5, note="Wild Boar -", lash="#563B2B")


# ---------------------------------------------------------------------------------------------
# Wolf: lean grey body with a scalloped neck ruff, long muzzle, upright ears, bushy dark-tipped tail.
# ---------------------------------------------------------------------------------------------
def wolf():
    base, shade, deep, light, cream, saddle = "#8C949C", "#6C747E", "#4E555E", "#B6BCC2", "#E6E2DA", "#5E656E"
    write("wild_wolf", "body", part("-150 -64 184 128", "0 0", "ELYMON Wolf - lean grey body, dark saddle, scalloped ruff.",
        "M 28,0 C 28,-20 20,-34 8,-42 Q 4,-56 -10,-50 Q -20,-60 -32,-50 C -60,-50 -96,-46 -122,-34 C -134,-26 -140,-12 -140,0 "
        "C -140,12 -134,26 -122,34 C -96,46 -60,50 -32,50 Q -20,60 -10,50 Q 4,56 8,42 C 20,34 28,20 28,0 Z",
        base,
        f'    <ellipse cx="-56" cy="-46" rx="96" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="-56" cy="46" rx="96" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="-60" cy="-54" rx="84" ry="7" fill="{deep}"/>\n'
        f'    <ellipse cx="-60" cy="54" rx="84" ry="7" fill="{deep}"/>\n'
        f'    <ellipse cx="-62" cy="0" rx="60" ry="20" fill="{saddle}"/>\n'
        f'    <ellipse cx="-70" cy="-4" rx="34" ry="6" fill="{light}" opacity="0.7"/>\n'
        f'    <path d="M 14,-40 Q 0,-30 -8,-36 M 14,40 Q 0,30 -8,36" fill="none" stroke="{light}" stroke-width="4"/>\n'
        f'    <ellipse cx="20" cy="0" rx="18" ry="38" fill="{deep}" opacity="0.4"/>\n'))
    write("wild_wolf", "head", part("-18 -52 146 104", "6 0", "Wolf - long muzzle, cream cheeks, dark brow stripe.",
        "M 122,0 C 122,-10 114,-16 102,-17 C 88,-20 76,-30 60,-38 C 40,-48 14,-46 0,-34 C -8,-24 -12,-12 -12,0 "
        "C -12,12 -8,24 0,34 C 14,46 40,48 60,38 C 76,30 88,20 102,17 C 114,16 122,10 122,0 Z",
        base,
        f'    <ellipse cx="30" cy="-42" rx="52" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="30" cy="42" rx="52" ry="16" fill="{shade}"/>\n'
        f'    <path d="M 130,-24 C 104,-22 84,-20 66,-24 C 56,-20 50,-10 50,0 C 50,10 56,20 66,24 C 84,20 104,22 130,24 Z" fill="{cream}"/>\n'
        f'    <ellipse cx="30" cy="0" rx="34" ry="10" fill="{saddle}"/>\n'
        f'    <ellipse cx="24" cy="-2" rx="16" ry="4" fill="{light}" opacity="0.6"/>\n',
        after=f'  <path d="M 110,-8 C 118,-9 124,-4 124,0 C 124,4 118,9 110,8 C 106,5 106,-5 110,-8 Z" fill="#1E1A1A"/>\n'
              f'  <ellipse cx="116" cy="-3" rx="3.5" ry="2" fill="#FFFFFF" opacity="0.7"/>\n'))
    write("wild_wolf", "ear", part("-30 -80 64 64", "20 -34", "Wolf - tall pointed ear, pale inside, dark rim.",
        "M 26,-30 C 18,-48 4,-64 -14,-72 C -22,-74 -26,-66 -22,-58 C -14,-44 -4,-34 8,-24 C 16,-20 28,-22 26,-30 Z",
        base,
        f'    <path d="M 18,-30 C 12,-42 2,-54 -12,-62 C -10,-52 -4,-42 6,-30 Z" fill="#D8D2C8"/>\n'
        f'    <path d="M 30,-60 C 10,-72 -10,-80 -30,-80 L -30,-66 C -14,-66 4,-58 22,-44 Z" fill="{deep}"/>\n',
        outline=10))
    write("wild_wolf", "tail", part("-262 -40 140 80", "-128 0", "Wolf - bushy straight tail with a dark tip.",
        "M -126,0 C -126,-14 -140,-24 -164,-26 C -192,-28 -222,-22 -244,-12 C -254,-6 -256,-2 -256,0 C -256,2 -254,6 -244,12 "
        "C -222,22 -192,28 -164,26 C -140,24 -126,14 -126,0 Z",
        base,
        f'    <ellipse cx="-190" cy="-22" rx="74" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-190" cy="22" rx="74" ry="10" fill="{shade}"/>\n'
        f'    <ellipse cx="-176" cy="0" rx="50" ry="10" fill="{light}"/>\n'
        f'    <path d="M -224,-40 C -230,-20 -226,-10 -232,0 C -226,10 -230,20 -224,40 L -270,40 L -270,-40 Z" fill="#3E444C"/>\n',
        outline=11))
    paw("wild_wolf", shade, cream, "Wolf - grey paw with pale toes.")
    eyes("wild_wolf", 64, -24, "#E6B23A", "#F7DA84", "#2B1D1A", r=13.0, note="Wolf -", lash="#6C747E")


def claw_paw(species, base, claw, note, big=1.0):
    """Heavy predator paw with three pale claws (bear, big cats)."""
    k = big
    write(species, "paw", part(f"{-30 * k:.0f} {-26 * k:.0f} {64 * k:.0f} {52 * k:.0f}", "0 0", note,
                               f"M {-18 * k},0 C {-18 * k},{-14 * k} {-6 * k},{-17 * k} {5 * k},{-16 * k} C {13 * k},{-17 * k} {20 * k},{-13 * k} {22 * k},{-7 * k} "
                               f"C {25 * k},{-3 * k} {25 * k},{3 * k} {22 * k},{7 * k} C {20 * k},{13 * k} {13 * k},{17 * k} {5 * k},{16 * k} C {-6 * k},{17 * k} {-18 * k},{14 * k} {-18 * k},0 Z",
                               base,
                               f'    <ellipse cx="{-4 * k}" cy="{-5 * k}" rx="{9 * k}" ry="{4 * k}" fill="#FFFFFF" opacity="0.16"/>\n',
                               outline=9,
                               after="".join(f'  <path d="M {20 * k},{y * k} L {30 * k},{y * 1.25 * k}" stroke="{INK}" stroke-width="6" stroke-linecap="round"/>\n'
                                             f'  <path d="M {20 * k},{y * k} L {29 * k},{y * 1.25 * k}" stroke="{claw}" stroke-width="3" stroke-linecap="round"/>\n'
                                             for y in (-9, 0, 9))))


# ---------------------------------------------------------------------------------------------
# Bear (Verdant, elite): huge round body with a shoulder hump, broad head, tan muzzle, small round
# ears, stub tail, heavy clawed paws.
# ---------------------------------------------------------------------------------------------
def bear():
    base, shade, deep, light, muzzle = "#6E4A30", "#573925", "#3C2719", "#8C6242", "#C9A47C"
    tufts = "".join(f'    <path d="M {x},{-y} q -6,-4 -12,0 M {x},{y} q -6,4 -12,0" fill="none" stroke="{deep}" stroke-width="3"/>\n'
                    for x, y in [(-20, 40), (-58, 50), (-96, 44), (-40, 22), (-80, 26)])
    write("wild_bear", "body", part("-150 -84 200 168", "0 0", "ELYMON Bear - massive round body, shoulder hump, shaggy flanks.",
        "M 40,0 C 40,-44 18,-70 -26,-74 C -80,-78 -124,-56 -136,-22 C -140,-10 -140,10 -136,22 C -124,56 -80,78 -26,74 C 18,70 40,44 40,0 Z",
        base,
        f'    <ellipse cx="-50" cy="-66" rx="104" ry="24" fill="{shade}"/>\n'
        f'    <ellipse cx="-50" cy="66" rx="104" ry="24" fill="{shade}"/>\n'
        f'    <ellipse cx="-54" cy="-78" rx="94" ry="10" fill="{deep}"/>\n'
        f'    <ellipse cx="-54" cy="78" rx="94" ry="10" fill="{deep}"/>\n'
        f'    <ellipse cx="-4" cy="0" rx="40" ry="34" fill="{light}"/>\n'
        f'    <ellipse cx="-70" cy="0" rx="56" ry="22" fill="{light}" opacity="0.6"/>\n'
        f'    <ellipse cx="-8" cy="-6" rx="18" ry="7" fill="#A27650" opacity="0.8"/>\n'
        f'{tufts}'
        f'    <ellipse cx="30" cy="0" rx="18" ry="50" fill="{deep}" opacity="0.45"/>\n'))
    write("wild_bear", "head", part("-8 -60 140 120", "8 0", "Bear - broad round head, tan muzzle, black nose.",
        "M 120,0 C 120,-14 110,-22 96,-24 C 86,-42 64,-52 40,-50 C 14,-48 0,-30 0,0 C 0,30 14,48 40,50 C 64,52 86,42 96,24 C 110,22 120,14 120,0 Z",
        base,
        f'    <ellipse cx="40" cy="-46" rx="54" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="40" cy="46" rx="54" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="44" cy="0" rx="34" ry="22" fill="{light}"/>\n'
        f'    <ellipse cx="100" cy="0" rx="26" ry="24" fill="{muzzle}"/>\n'
        f'    <ellipse cx="94" cy="-10" rx="10" ry="5" fill="#E0C49C"/>\n',
        after=f'  <path d="M 108,-9 C 118,-10 124,-5 124,0 C 124,5 118,10 108,9 C 103,6 103,-6 108,-9 Z" fill="#1E1614"/>\n'
              f'  <ellipse cx="114" cy="-4" rx="4" ry="2.2" fill="#FFFFFF" opacity="0.6"/>\n'))
    write("wild_bear", "ear", part("-4 -62 50 44", "26 -40", "Bear - small round ear, darker inside.",
        "M 40,-36 C 40,-48 30,-56 20,-54 C 8,-52 4,-42 8,-32 C 12,-26 22,-24 32,-26 C 38,-28 40,-32 40,-36 Z",
        base, f'    <ellipse cx="22" cy="-40" rx="9" ry="8" fill="{deep}"/>\n', outline=9))
    write("wild_bear", "tail", part("-170 -22 50 44", "-136 0", "Bear - short stub tail.",
        "M -134,0 C -134,-10 -142,-16 -152,-15 C -160,-14 -165,-8 -165,0 C -165,8 -160,14 -152,15 C -142,16 -134,10 -134,0 Z",
        shade, f'    <ellipse cx="-154" cy="4" rx="7" ry="6" fill="{deep}"/>\n', outline=8))
    claw_paw("wild_bear", shade, "#EDE2CC", "Bear - heavy paw with pale claws.", 1.15)
    eyes("wild_bear", 70, -24, "#3A2416", "#6A4630", "#140C08", r=10.0, note="Bear -", lash="#573925")


# ---------------------------------------------------------------------------------------------
# Tiger (Verdant, elite): long orange cat with dark chevron stripes, white cheek ruffs, ringed tail.
# ---------------------------------------------------------------------------------------------
def tiger():
    base, shade, deep, light, white, stripe = "#E2782A", "#C4601E", "#984818", "#F4A45A", "#F7EEE0", "#2E1C14"
    stripes = ""
    for i, x in enumerate(range(-118, 16, 19)):
        w = 5 + (i % 2) * 2
        for sgn in (-1, 1):
            stripes += (f'    <path d="M {x},{sgn * 52} Q {x - 7},{sgn * 30} {x + 2},{sgn * 12} L {x + w},{sgn * 14} '
                        f'Q {x + w - 9},{sgn * 30} {x + w},{sgn * 52} Z" fill="{stripe}"/>\n')
    write("wild_tiger", "body", part("-152 -60 186 120", "0 0", "ELYMON Tiger - long orange body, dark chevron stripes, pale flanks.",
        "M 30,0 C 30,-26 18,-42 -6,-46 C -50,-50 -100,-46 -128,-30 C -138,-22 -142,-10 -142,0 C -142,10 -138,22 -128,30 C -100,46 -50,50 -6,46 C 18,42 30,26 30,0 Z",
        base,
        f'    <ellipse cx="-56" cy="-44" rx="96" ry="12" fill="{light}"/>\n'
        f'    <ellipse cx="-56" cy="44" rx="96" ry="12" fill="{light}"/>\n'
        f'    <ellipse cx="-58" cy="-52" rx="86" ry="6" fill="{white}"/>\n'
        f'    <ellipse cx="-58" cy="52" rx="86" ry="6" fill="{white}"/>\n'
        f'    <ellipse cx="-60" cy="0" rx="74" ry="10" fill="{shade}"/>\n'
        f'{stripes}'
        f'    <ellipse cx="20" cy="0" rx="16" ry="38" fill="{deep}" opacity="0.4"/>\n'))
    head_stripes = (f'    <path d="M 30,-6 L 62,-2 L 30,2 Z M 26,-16 L 52,-10 L 28,-10 Z M 26,16 L 52,10 L 28,10 Z" fill="{stripe}"/>\n'
                    f'    <path d="M 34,-40 Q 44,-30 40,-22 M 34,40 Q 44,30 40,22 M 18,-36 Q 28,-26 24,-18 M 18,36 Q 28,26 24,18" fill="none" stroke="{stripe}" stroke-width="5"/>\n')
    write("wild_tiger", "head", part("-14 -58 136 116", "6 0", "Tiger - broad cat head, white cheek ruffs and muzzle, forehead stripes, pink nose.",
        "M 108,0 C 108,-12 100,-18 90,-20 C 84,-34 70,-44 50,-46 Q 36,-56 22,-46 C 4,-40 -8,-24 -8,0 C -8,24 4,40 22,46 Q 36,56 50,46 C 70,44 84,34 90,20 C 100,18 108,12 108,0 Z",
        base,
        f'    <ellipse cx="36" cy="-48" rx="40" ry="14" fill="{white}"/>\n'
        f'    <ellipse cx="36" cy="48" rx="40" ry="14" fill="{white}"/>\n'
        f'    <ellipse cx="88" cy="0" rx="24" ry="26" fill="{white}"/>\n'
        f'    <ellipse cx="40" cy="0" rx="26" ry="14" fill="{light}"/>\n'
        f'{head_stripes}',
        after=f'  <path d="M 100,-7 C 108,-7 112,-3 112,0 C 112,3 108,7 100,7 C 97,4 97,-4 100,-7 Z" fill="#D9707A"/>\n'
              f'  <path d="M 92,-12 L 74,-24 M 92,12 L 74,24" stroke="#5A4034" stroke-width="2"/>\n'))
    write("wild_tiger", "ear", part("-4 -70 52 50", "22 -40", "Tiger - rounded ear, black back with a white spot.",
        "M 34,-36 C 34,-52 24,-62 12,-62 C 2,-60 -2,-50 2,-40 C 6,-32 16,-28 26,-30 C 32,-31 34,-33 34,-36 Z",
        "#2E1C14", f'    <ellipse cx="16" cy="-46" rx="7" ry="6" fill="#F7EEE0"/>\n', outline=9))
    rings = "".join(f'    <path d="M {x},-14 L {x - 6},14 L {x - 13},14 L {x - 7},-14 Z" fill="{stripe}"/>\n' for x in range(-150, -250, -24))
    write("wild_tiger", "tail", part("-268 -24 150 48", "-128 0", "Tiger - long tail, dark rings, black tip.",
        "M -126,-6 C -170,-10 -214,-10 -248,-8 C -258,-6 -262,-3 -262,0 C -262,3 -258,6 -248,8 C -214,10 -170,10 -126,6 Z",
        base, f'    <ellipse cx="-190" cy="-5" rx="64" ry="3" fill="{light}"/>\n{rings}'
              f'    <path d="M -236,-14 L -270,-14 L -270,14 L -236,14 Z" fill="{stripe}"/>\n', outline=9))
    claw_paw("wild_tiger", shade, "#F7EEE0", "Tiger - big cat paw with pale claws.", 1.05)
    eyes("wild_tiger", 62, -20, "#C9B53A", "#EEE07A", "#2B1D1A", r=11.0, note="Tiger -", lash="#E2782A")


# ---------------------------------------------------------------------------------------------
# Lion (Golden Dunes, elite): tawny body, great dark mane framing the face (ears sit in the mane,
# so there is no separate ear part), tufted tail.
# ---------------------------------------------------------------------------------------------
def lion():
    base, shade, deep, light, cream = "#CFA15E", "#B08244", "#835E2C", "#E3BD7E", "#F4E2BE"
    mane, maneDark, maneLight = "#8E5826", "#6A3E18", "#B07434"
    write("wild_lion", "body", part("-150 -64 184 128", "0 0", "ELYMON Lion - tawny muscular body, lighter back.",
        "M 30,0 C 30,-28 18,-46 -6,-50 C -50,-54 -100,-48 -128,-32 C -138,-24 -142,-12 -142,0 C -142,12 -138,24 -128,32 C -100,48 -50,54 -6,50 C 18,46 30,28 30,0 Z",
        base,
        f'    <ellipse cx="-56" cy="-48" rx="96" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="-56" cy="48" rx="96" ry="16" fill="{shade}"/>\n'
        f'    <ellipse cx="-58" cy="-56" rx="86" ry="7" fill="{deep}"/>\n'
        f'    <ellipse cx="-58" cy="56" rx="86" ry="7" fill="{deep}"/>\n'
        f'    <ellipse cx="-56" cy="0" rx="70" ry="20" fill="{light}"/>\n'
        f'    <ellipse cx="-62" cy="-4" rx="34" ry="6" fill="#F0D29A" opacity="0.8"/>\n'
        f'    <ellipse cx="20" cy="0" rx="16" ry="40" fill="{deep}" opacity="0.4"/>\n'))
    # Mane: a scalloped ring around the face centre (36, 0).
    cx, cy, n = 34.0, 0.0, 16
    pts = []
    for i in range(n):
        a0 = 2 * math.pi * i / n
        a1 = 2 * math.pi * (i + 0.5) / n
        pts.append(((cx + math.cos(a0) * 60), (cy + math.sin(a0) * 60), (cx + math.cos(a1) * 80), (cy + math.sin(a1) * 80)))
    d = f"M {pts[0][0]:.1f},{pts[0][1]:.1f} "
    for i in range(n):
        nx, ny = pts[(i + 1) % n][0], pts[(i + 1) % n][1]
        d += f"Q {pts[i][2]:.1f},{pts[i][3]:.1f} {nx:.1f},{ny:.1f} "
    d += "Z"
    locks = "".join(f'    <path d="M {cx + math.cos(a) * 44:.1f},{cy + math.sin(a) * 44:.1f} L {cx + math.cos(a) * 72:.1f},{cy + math.sin(a) * 72:.1f}" '
                    f'stroke="{maneDark}" stroke-width="5" stroke-linecap="round"/>\n'
                    for a in [2 * math.pi * (k + 0.25) / 12 for k in range(12)])
    face = "M 112,0 C 112,-10 104,-16 94,-18 C 86,-30 70,-36 54,-34 C 36,-32 26,-20 26,0 C 26,20 36,32 54,34 C 70,36 86,30 94,18 C 104,16 112,10 112,0 Z"
    write("wild_lion", "head", part("-54 -84 172 168", "8 0", "Lion - great dark mane around a tawny face, cream muzzle, small ears in the mane.",
        d, mane,
        f'    <circle cx="{cx}" cy="{cy}" r="66" fill="{maneLight}" opacity="0.5"/>\n'
        f'    <circle cx="{cx - 12}" cy="{cy}" r="58" fill="{mane}"/>\n'
        f'{locks}'
        f'    <ellipse cx="{cx - 26}" cy="0" rx="30" ry="62" fill="{maneDark}" opacity="0.55"/>\n',
        outline=12,
        after=(f'  <path d="M 50,-40 C 46,-54 34,-58 28,-50 C 24,-44 30,-36 40,-34 Z" fill="{base}" stroke="{INK}" stroke-width="6"/>\n'
               f'  <path d="M 50,40 C 46,54 34,58 28,50 C 24,44 30,36 40,34 Z" fill="{base}" stroke="{INK}" stroke-width="6"/>\n'
               f'  <path d="{face}" fill="{base}"/>\n'
               f'  <ellipse cx="56" cy="0" rx="22" ry="12" fill="{light}"/>\n'
               f'  <ellipse cx="92" cy="0" rx="20" ry="22" fill="{cream}"/>\n'
               f'  <path d="{face}" fill="none" stroke="{INK}" stroke-width="7"/>\n'
               f'  <path d="M 104,-7 C 111,-7 115,-3 115,0 C 115,3 111,7 104,7 C 101,4 101,-4 104,-7 Z" fill="#7A4A3A"/>\n'
               f'  <path d="M 96,-12 L 80,-22 M 96,12 L 80,22" stroke="{deep}" stroke-width="2"/>\n')))
    write("wild_lion", "tail", part("-262 -30 142 60", "-128 0", "Lion - thin tail with a dark tuft.",
        "M -126,-5 C -170,-8 -206,-8 -226,-6 C -236,-16 -256,-14 -258,0 C -256,14 -236,16 -226,6 C -206,8 -170,8 -126,5 Z",
        base, f'    <path d="M -224,-20 C -236,-20 -262,-16 -262,0 C -262,16 -236,20 -224,20 Z" fill="{maneDark}"/>\n'
              f'    <ellipse cx="-180" cy="-3" rx="44" ry="2.5" fill="{light}"/>\n', outline=9))
    claw_paw("wild_lion", shade, "#F4E2BE", "Lion - big tawny paw with pale claws.", 1.08)
    eyes("wild_lion", 70, -18, "#D69A2C", "#F3CB6A", "#2B1D1A", r=10.0, note="Lion -", lash="#B08244")


if __name__ == "__main__":
    wild_fox()
    rabbit()
    deer()
    boar()
    wolf()
    bear()
    tiger()
    lion()
    print("wildlife rigs written")
