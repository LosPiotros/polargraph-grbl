"""make_area_svg.py - draws docs/img/drawing-area.svg from the firmware's own values.

The picture shows the machine (pulleys, belts, pen at home), the drawing rectangle and the
belt-tension corners the firmware refuses, all computed with the same formula as
system_polar_outside_area() in grbl/system.c and the defaults in grbl/defaults/defaults_polar.h
and grbl/config.h. Run it again after changing any of those:

    python tools/make_area_svg.py
"""
import math
import os

from check_engine_values import firmware_defines

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'docs', 'img', 'drawing-area.svg')

fw = firmware_defines('defaults/defaults_polar.h', 'config.h')
M28, M29 = fw['DEFAULT_DISTANCE'], fw['DEFAULT_HOMING_VERTICAL_DISTANCE']
MARGIN, Y_MIN, Y_MAX = fw['POLAR_AREA_X_MARGIN'], fw['POLAR_AREA_Y_MIN'], fw['POLAR_AREA_Y_MAX']
SPACING, PEN_OFFSET = fw['POLAR_ATTACH_SPACING_MM'], fw['POLAR_PEN_OFFSET_MM']
T_MIN, T_MAX = fw['POLAR_MIN_TENSION'], fw['POLAR_MAX_TENSION']


def refused(x, y):
    """The firmware's check (machine mm, (0, 0) = left pulley centre, Y down)."""
    if x < MARGIN or x > M28 - MARGIN or y < Y_MIN or y > Y_MAX:
        return True
    xl, xr, yy = x - SPACING / 2, M28 - x - SPACING / 2, y - PEN_OFFSET
    k = yy * (xl + xr)
    tl, tr = xr * math.hypot(xl, yy), xl * math.hypot(xr, yy)
    return tl < T_MIN * k or tr < T_MIN * k or tl > T_MAX * k or tr > T_MAX * k


# picture scale: mm -> px
S, OX, OY = 1.12, 78, 70
W, H = int(M28 * S + 2 * OX), int(Y_MAX * S + OY + 70)


def px(x, y):
    return f'{OX + x * S:.1f},{OY + y * S:.1f}'


def allowed_outline(step=1.0):
    """Top and bottom edge of the allowed area per X column (it is one band per column)."""
    top, bottom = [], []
    x = MARGIN
    while x <= M28 - MARGIN + 1e-9:
        ys = [Y_MIN + i * step for i in range(int((Y_MAX - Y_MIN) / step) + 1)]
        ok = [y for y in ys if not refused(x, y)]
        if ok:
            top.append((x, ok[0]))
            bottom.append((x, ok[-1]))
        x += step
    return top + bottom[::-1]


def main():
    hx, hy = M28 / 2, M29
    outline = allowed_outline()
    rect = (MARGIN, Y_MIN, M28 - 2 * MARGIN, Y_MAX - Y_MIN)
    belt = 'stroke="#8c959f" stroke-width="1.6"'
    t = lambda x, y, s, extra='': f'<text x="{x}" y="{y}" {extra}>{s}</text>'
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
        'font-family="-apple-system,BlinkMacSystemFont,\'Segoe UI\',Helvetica,Arial,sans-serif" font-size="12" fill="#57606a">',
        '<defs><pattern id="no" width="8" height="8" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">'
        '<rect width="8" height="8" fill="#ffebe9"/><line x1="0" y1="0" x2="0" y2="8" stroke="#ff8182" stroke-width="2"/></pattern>'
        '<marker id="a" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
        '<path d="M0 0L10 5L0 10z" fill="#57606a"/></marker></defs>',
        f'<rect x="0.5" y="0.5" width="{W - 1}" height="{H - 1}" rx="12" fill="#ffffff" stroke="#d0d7de"/>',
        # frame bar and pulleys
        f'<line x1="{OX - 30}" y1="{OY}" x2="{OX + M28 * S + 30}" y2="{OY}" stroke="#d0d7de" stroke-width="6" stroke-linecap="round"/>',
        # refused: the whole rectangle hatched, the allowed band drawn over it
        f'<rect x="{OX + rect[0] * S:.1f}" y="{OY + rect[1] * S:.1f}" width="{rect[2] * S:.1f}" height="{rect[3] * S:.1f}" fill="url(#no)"/>',
        f'<polygon points="{" ".join(px(x, y) for x, y in outline)}" fill="#dafbe1" stroke="#1a7f37" stroke-width="2"/>',
        f'<rect x="{OX + rect[0] * S:.1f}" y="{OY + rect[1] * S:.1f}" width="{rect[2] * S:.1f}" height="{rect[3] * S:.1f}" '
        'fill="none" stroke="#57606a" stroke-dasharray="5 4"/>',
        # belts to the pen at home
        f'<line x1="{OX}" y1="{OY}" x2="{OX + (hx - SPACING / 2) * S:.1f}" y2="{OY + (hy - PEN_OFFSET) * S:.1f}" {belt}/>',
        f'<line x1="{OX + M28 * S:.1f}" y1="{OY}" x2="{OX + (hx + SPACING / 2) * S:.1f}" y2="{OY + (hy - PEN_OFFSET) * S:.1f}" {belt}/>',
        f'<rect x="{OX + (hx - SPACING / 2) * S:.1f}" y="{OY + (hy - PEN_OFFSET) * S - 4:.1f}" width="{SPACING * S:.1f}" '
        f'height="{PEN_OFFSET * S + 8:.1f}" rx="6" fill="#f6f8fa" stroke="#57606a"/>',
        f'<circle cx="{OX + hx * S:.1f}" cy="{OY + hy * S:.1f}" r="5" fill="#bc4c00"/>',
        f'<circle cx="{OX}" cy="{OY}" r="10" fill="#57606a"/><circle cx="{OX + M28 * S:.1f}" cy="{OY}" r="10" fill="#57606a"/>',
        # labels
        t(OX, OY - 20, 'left motor', 'text-anchor="middle" fill="#1f2328" font-weight="600"'),
        t(f'{OX + M28 * S:.1f}', OY - 20, 'right motor', 'text-anchor="middle" fill="#1f2328" font-weight="600"'),
        t(f'{OX + hx * S:.1f}', OY - 20, f'$28 = {M28:g} mm between the pulleys', 'text-anchor="middle"'),
        t(f'{OX + (hx + SPACING / 2) * S + 10:.1f}', f'{OY + hy * S + 4:.1f}', f'home: X0 Y0 · $29 = {M29:g} mm below', 'fill="#bc4c00" font-weight="600"'),
        t(f'{OX + hx * S:.1f}', f'{OY + (Y_MAX - 150) * S:.1f}', 'drawing area', 'text-anchor="middle" fill="#1a7f37" font-size="16" font-weight="700"'),
        t(f'{OX + hx * S:.1f}', f'{OY + (Y_MAX - 150) * S + 18:.1f}', 'every point of a drawing must be in here',
          'text-anchor="middle" fill="#1a7f37"'),
        # the refused parts, labelled with the firmware's reason (checked: tension ratios at sample points)
        t(f'{OX + (M28 - MARGIN - 8) * S:.1f}', f'{OY + (Y_MIN + 26) * S:.1f}', f'↑ error:33 · belts too flat: over {T_MAX:g}× the weight',
          'text-anchor="end" fill="#cf222e" font-weight="600"'),
        t(18, f'{OY + (Y_MAX - 60) * S:.1f}', 'error:33', 'fill="#cf222e" font-weight="700"'),
        t(18, f'{OY + (Y_MAX - 60) * S + 15:.1f}', 'far belt too slack:', 'fill="#cf222e"'),
        t(18, f'{OY + (Y_MAX - 60) * S + 30:.1f}', f'under {T_MIN:g}× the weight', 'fill="#cf222e"'),
        # dimension notes
        t(f'{OX + MARGIN * S:.1f}', f'{OY + Y_MAX * S + 20:.1f}', f'{MARGIN:g} mm from each pulley', 'text-anchor="start"'),
        t(f'{OX + (M28 - MARGIN) * S:.1f}', f'{OY + Y_MAX * S + 20:.1f}', f'machine Y {Y_MIN:g} to {Y_MAX:g} mm', 'text-anchor="end"'),
        # axes
        f'<line x1="{W - 120}" y1="{H - 28}" x2="{W - 70}" y2="{H - 28}" stroke="#57606a" stroke-width="1.6" marker-end="url(#a)"/>',
        t(W - 64, H - 24, 'X+', 'fill="#1f2328" font-weight="600"'),
        f'<line x1="{W - 120}" y1="{H - 28}" x2="{W - 120}" y2="{H - 4}" stroke="#57606a" stroke-width="1.6" marker-end="url(#a)"/>',
        t(W - 112, H - 6, 'Y+ (down)', 'fill="#1f2328" font-weight="600"'),
        t(24, H - 12, f'Belt tension limits: each belt must carry {T_MIN:g} to {T_MAX:g} times the gondola\'s weight.', ''),
        '</svg>',
    ]
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(parts) + '\n')
    print('wrote', os.path.normpath(OUT))


if __name__ == '__main__':
    main()
