import math, os
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "pets", "pangolin", "a")

def scale_path(cx, cy, s):
    f = lambda v: f"{v:.1f}"
    return (f"M {f(cx+0.7*s)},{f(cy)} C {f(cx+0.7*s)},{f(cy-0.6*s)} {f(cx+0.2*s)},{f(cy-0.85*s)} {f(cx-0.3*s)},{f(cy-0.7*s)} "
            f"C {f(cx-0.7*s)},{f(cy-0.55*s)} {f(cx-1.0*s)},{f(cy-0.2*s)} {f(cx-1.05*s)},{f(cy)} "
            f"C {f(cx-1.0*s)},{f(cy+0.2*s)} {f(cx-0.7*s)},{f(cy+0.55*s)} {f(cx-0.3*s)},{f(cy+0.7*s)} "
            f"C {f(cx+0.2*s)},{f(cy+0.85*s)} {f(cx+0.7*s)},{f(cy+0.6*s)} {f(cx+0.7*s)},{f(cy)} Z")

def mix(a, b, t):
    a = [int(a[i:i+2], 16) for i in (1, 3, 5)]
    b = [int(b[i:i+2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(a[i] + (b[i]-a[i]) * t):02X}" for i in range(3))

SCALE_MID = "#C4894E"
SCALE_EDGE = "#8A5A32"
SCALE_LIGHT = "#E2B070"

def scales_in_ellipse(cx0, rx, ry, x_from, x_to, step, size, moss=()):
    parts = []
    x = x_from
    row = 0
    while x <= x_to + 0.01:
        t = (x - cx0) / rx
        half = ry * math.sqrt(max(0.0, 1 - t * t))
        n = max(2, round(2 * half / (size * 1.25)) + 1)
        for k in range(n):
            y = -half + (2 * half) * (k + 0.5 * (row % 2)) / max(1, n - 1 + 0.5 * (row % 2)) if n > 1 else 0
            y = max(-half, min(half, y))
            edge = min(1.0, abs(y) / (ry * 0.95))
            fill = mix(SCALE_MID, SCALE_EDGE, edge ** 1.6)
            parts.append(f'    <path d="{scale_path(x, y, size)}" fill="{fill}" stroke="#F7C25A" stroke-width="2.6"/>')
            parts.append(f'    <ellipse cx="{x+0.15*size:.1f}" cy="{y-0.12*size:.1f}" rx="{0.35*size:.1f}" ry="{0.28*size:.1f}" '
                         f'fill="{mix(SCALE_LIGHT, fill, edge)}"/>')
        row += 1
        x += step
    return parts

# ----------------------------------------------------------------------------- body
body_sil = ("M 26,0 C 26,-30 12,-52 -14,-58 C -42,-64 -74,-62 -96,-52 C -114,-42 -122,-22 -122,0 "
            "C -122,22 -114,42 -96,52 C -74,62 -42,64 -14,58 C 12,52 26,30 26,0 Z")
body = [f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="-138 -78 180 156" data-units="4" data-pivot="0 0">
  <!-- ELYMON Pangolin "Grove Spirit" - armoured back of shingled scales separated by a warm
       amber glow (earth spirit), with moss sprouts. Generated rows of hand-shaped scales;
       edit gen_pangolin.py or this file directly. -->
  <defs>
    <path id="sil" d="{body_sil}"/>
    <clipPath id="clip"><use href="#sil"/></clipPath>
  </defs>
  <use href="#sil" fill="#F2B04E"/>
  <g clip-path="url(#clip)">''']
body += scales_in_ellipse(-48, 76, 60, -116, 22, 19, 21)
body += ['''    <ellipse cx="-48" cy="-70" rx="96" ry="16" fill="#6E4628" opacity="0.55"/>
    <ellipse cx="-48" cy="70" rx="96" ry="16" fill="#6E4628" opacity="0.55"/>
    <ellipse cx="22" cy="0" rx="20" ry="52" fill="#6E4628" opacity="0.45"/>
  </g>
  <use href="#sil" fill="none" stroke="#2B1D1A" stroke-width="13"/>''']
# moss sprouts and two tiny flowers (on top of the armour, not clipped)
for (mx, my, a) in [(-40, -30, -0.3), (-76, 18, 0.4), (-20, 26, 0.2), (-94, -14, -0.5)]:
    for da in (-0.7, 0.0, 0.7):
        ang = math.pi + a + da
        tipx, tipy = mx + math.cos(ang) * 19, my + math.sin(ang) * 19
        nx, ny = -math.sin(ang) * 6.5, math.cos(ang) * 6.5
        cx1, cy1 = mx + math.cos(ang) * 9 + nx, my + math.sin(ang) * 9 + ny
        cx2, cy2 = mx + math.cos(ang) * 9 - nx, my + math.sin(ang) * 9 - ny
        body.append(f'  <path d="M {mx},{my} Q {cx1:.1f},{cy1:.1f} {tipx:.1f},{tipy:.1f} Q {cx2:.1f},{cy2:.1f} {mx},{my} Z" '
                    f'fill="#8ED45A" stroke="#2F5A22" stroke-width="2.4"/>')
for (fx, fy) in [(-58, -8), (-8, -36)]:
    for i in range(5):
        a = i * 2 * math.pi / 5
        body.append(f'  <circle cx="{fx + math.cos(a)*3.4:.1f}" cy="{fy + math.sin(a)*3.4:.1f}" r="2.8" fill="#FFF3C4"/>')
    body.append(f'  <circle cx="{fx}" cy="{fy}" r="2" fill="#F2A63A"/>')
body.append('</svg>\n')
open(os.path.join(OUT, 'body.svg'), 'w', encoding='utf-8', newline='\n').write("\n".join(body))

# ----------------------------------------------------------------------------- tail
tail_sil = ("M -96,0 C -96,-24 -110,-40 -132,-44 C -160,-46 -196,-30 -222,-14 C -232,-8 -238,-4 -240,0 "
            "C -238,4 -232,8 -222,14 C -196,30 -160,46 -132,44 C -110,40 -96,24 -96,0 Z")
tail = [f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="-254 -58 172 116" data-units="4" data-pivot="-104 0">
  <!-- Pangolin - long scaled tail, tapering to a point. Pivot under the rump. -->
  <defs>
    <path id="sil" d="{tail_sil}"/>
    <clipPath id="clip"><use href="#sil"/></clipPath>
  </defs>
  <use href="#sil" fill="#F2B04E"/>
  <g clip-path="url(#clip)">''']
x = -236
row = 0
while x <= -96:
    t = (x + 96) / -144.0  # 0 at base, 1 at tip
    half = 44 * (1 - t) ** 0.9 + 2
    size = 16 * (1 - 0.55 * t)
    n = max(1, round(2 * half / (size * 1.3)))
    for k in range(n):
        y = 0 if n == 1 else -half * 0.7 + (1.4 * half) * k / (n - 1)
        edge = min(1.0, abs(y) / max(1, half))
        fill = mix(SCALE_MID, SCALE_EDGE, edge ** 1.6)
        tail.append(f'    <path d="{scale_path(x, y, size)}" fill="{fill}" stroke="#F7C25A" stroke-width="2.6"/>')
        tail.append(f'    <ellipse cx="{x+0.15*size:.1f}" cy="{y-0.12*size:.1f}" rx="{0.35*size:.1f}" ry="{0.28*size:.1f}" '
                    f'fill="{mix(SCALE_LIGHT, fill, edge)}"/>')
    row += 1
    x += 15
tail += ['''    <ellipse cx="-104" cy="0" rx="18" ry="40" fill="#6E4628" opacity="0.5"/>
  </g>
  <use href="#sil" fill="none" stroke="#2B1D1A" stroke-width="12"/>
</svg>
''']
open(os.path.join(OUT, 'tail.svg'), 'w', encoding='utf-8', newline='\n').write("\n".join(tail))
print("ok")
