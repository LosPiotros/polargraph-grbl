"""check_engine_values.py - the firmware and the TSP art tool's engine must describe the same machine.

Compares the firmware's defaults and drawing area (grbl/defaults/defaults_polar.h, grbl/config.h)
with the engine's machine values (engine/machine.py, engine/defaults.py). If one side changes and
the other doesn't, this fails, instead of the plotter refusing moves with error:33 mid-plot.

    python tools/check_engine_values.py            (engine in TSP_ENGINE, else "TSP art tool" two folders up)

Exit code 0 when everything matches, 1 with a list of the differences.
Needs Python with numpy (the engine imports it).
"""
import ast
import operator
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GRBL = os.path.join(HERE, '..', 'grbl')
ENGINE = os.environ.get('TSP_ENGINE', os.path.normpath(os.path.join(HERE, '..', '..', '..', 'TSP art tool')))

_OPS = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul, ast.Div: operator.truediv}


def _calc(node):
    """A #define value made of numbers and + - * / only, e.g. (100.0*60*60)."""
    if isinstance(node, ast.Constant) and isinstance(node.value, (int, float)):
        return float(node.value)
    if isinstance(node, ast.BinOp) and type(node.op) in _OPS:
        return _OPS[type(node.op)](_calc(node.left), _calc(node.right))
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub):
        return -_calc(node.operand)
    raise ValueError('not a plain number')


def firmware_defines(*files):
    """{NAME: number} for every #define NAME <number expression> in the files (first one wins)."""
    out = {}
    for name in files:
        with open(os.path.join(GRBL, name), encoding='utf-8', errors='replace') as f:
            for line in f:
                m = re.match(r'\s*#define\s+(\w+)\s+([-+*/().\d\s]+?)\s*(//.*)?$', line)
                if not m or m.group(1) in out:
                    continue
                try:
                    out[m.group(1)] = _calc(ast.parse(m.group(2).strip(), mode='eval').body)
                except (SyntaxError, ValueError):
                    pass
    return out


def main():
    if not os.path.isfile(os.path.join(ENGINE, 'engine', 'machine.py')):
        sys.exit(f'TSP art tool engine not found at {ENGINE} (set TSP_ENGINE)')
    sys.path.insert(0, ENGINE)
    from engine.defaults import DEFAULTS            # noqa: E402 (needs the engine folder first)
    from engine.machine import MachineConfig       # noqa: E402
    m = MachineConfig()
    fw = firmware_defines('defaults/defaults_polar.h', 'config.h')

    same = [  # (what, firmware value, engine value)
        ('$28 pulley spacing (mm)', fw['DEFAULT_DISTANCE'], m.m28),
        ('$29 home below the pulleys (mm)', fw['DEFAULT_HOMING_VERTICAL_DISTANCE'], m.m29),
        ('drawing area X margin (mm)', fw['POLAR_AREA_X_MARGIN'], m.area_x_margin),
        ('drawing area top, machine Y (mm)', fw['POLAR_AREA_Y_MIN'], m.area_y_min),
        ('drawing area bottom, machine Y (mm)', fw['POLAR_AREA_Y_MAX'], m.area_y_max),
        ('$120 X acceleration (mm/s^2)', fw['DEFAULT_X_ACCELERATION'] / 3600, m.accel),
        ('$121 Y acceleration (mm/s^2)', fw['DEFAULT_Y_ACCELERATION'] / 3600, m.accel),
        ('$11 junction deviation (mm)', fw['DEFAULT_JUNCTION_DEVIATION'], m.jdev),
    ]
    problems = [f'{what}: firmware {a:g}, engine {b:g}' for what, a, b in same if abs(a - b) > 1e-9]
    max_rate = min(fw['DEFAULT_X_MAX_RATE'], fw['DEFAULT_Y_MAX_RATE'])
    for key in ('feed', 'feed_dark'):
        if float(DEFAULTS[key]) > max_rate:
            problems.append(f'engine {key} {DEFAULTS[key]:g} mm/min is above the firmware max rate '
                            f'$110/$111 {max_rate:g} (the plot would run slower than planned)')

    for what, a, b in same:
        print(f'  {"OK  " if abs(a - b) <= 1e-9 else "DIFF"}  {what}: {a:g}')
    print(f'  {"OK  " if not any("max rate" in p for p in problems) else "DIFF"}  engine plot speed '
          f'{DEFAULTS["feed"]:g} mm/min <= firmware max rate {max_rate:g}')
    if problems:
        print('\nThe firmware and the TSP art tool disagree:\n- ' + '\n- '.join(problems))
        return 1
    print('\nFirmware and TSP art tool agree.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
