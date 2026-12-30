# A first, rough layout of the combined board: every part placed, no tracks yet.
#
#   "C:\Program Files\KiCad\10.0\bin\python.exe" docs/pcb/gen-layout.py
#
# Reads the parts and their connections from the schematic (made by gen-schematic.mjs), places
# them by the table below, and writes docs/pcb/mzpedal-board/mzpedal-board.kicad_pcb. KiCad
# shows the connections still to make as thin lines. Rough: the board's size and the places
# change once the HiFiBerry card has been measured.

import os
import subprocess
import tempfile
import xml.etree.ElementTree as ET

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'mzpedal-board')
SHARE = os.environ.get('KICAD_SHARE', r'C:\Program Files\KiCad\10.0\share\kicad')
CLI = os.environ.get('KICAD_CLI', r'C:\Program Files\KiCad\10.0\bin\kicad-cli.exe')
SCH = os.path.join(OUT, 'mzpedal-board.kicad_sch')
PCB = os.path.join(OUT, 'mzpedal-board.kicad_pcb')

W, H = 100.0, 75.0          # the board, mm
X0, Y0 = 100.0, 100.0       # its top left corner on KiCad's page

# where each part goes: (x, y, turn) in mm from the board's top left, to the part's pin 1
PLACE = {
    # off-board plugs along the top edge: power in, the Pi's power, the LEDs, the jacks, the card
    'J1': (11, 7, 0), 'J4': (20, 7, 0), 'J12': (30, 7, 0), 'J13': (39, 7, 0),
    'J2': (54, 7, 0), 'J3': (63, 7, 0), 'J5': (73, 7, 0), 'J6': (85, 7, 0),
    # power, on the left: the star point (D1, C1, C2), the buck, the Pi's filter
    'D1': (5, 16, 0), 'C1': (22, 17, 0), 'C2': (30, 15, 0),
    'U2': (16, 26, 0), 'L1': (30, 30, 0), 'C11': (31, 45, 0), 'C12': (20, 47, 0),
    # the relay and its driver, in the middle
    'K1': (44, 24, 0), 'D2': (42, 16, 0), 'C3': (57, 17, 0),
    'Q1': (44, 43, 0), 'R18': (42, 49, 0), 'R20': (42, 53, 0), 'R19': (42, 57, 0),
    # the audio supply and the buffer, on the right, away from the buck
    'R3': (63, 15, 0), 'C9': (79, 16, 0), 'C10': (88, 15, 0),
    'R1': (63, 20, 0), 'R2': (63, 24, 0), 'C4': (79, 23, 0),
    'C6': (63, 30, 0), 'U1': (71, 30, 0),
    'R4': (62, 43, 0), 'R5': (62, 47, 0),
    'R6': (83, 30, 0), 'R7': (83, 34, 0), 'C5': (95, 40, 0),
    'C7': (82, 41, 0), 'R8': (83, 46, 0), 'R9': (83, 50, 0),
    'C8': (63, 55, 0), 'R10': (72, 55, 0), 'R11': (72, 59, 0),
    # the panel's plugs along the bottom edge, and their resistors
    'J7': (12, 69, 0), 'J8': (43, 69, 0), 'J9': (57, 69, 0), 'J10': (73, 69, 0), 'J11': (82, 69, 0),
    'R35': (12, 59, 0), 'R36': (12, 63, 0), 'R34': (86, 63, 0),
}
HOLES = [(4, 4), (W - 4, 4), (4, H - 4), (W - 4, H - 4)]
BUCK_BOX = (2.0, 24.7, 17.3, 37.4)  # the Pololu S9V11F5S6CMA, 15.2 x 12.7 mm (0.6 x 0.5 in), lying flat on its right-angle header, parts up, OUT at the top

mm = pcbnew.FromMM
at = lambda x, y: pcbnew.VECTOR2I(mm(X0 + x), mm(Y0 + y))


def netlist():
    path = os.path.join(tempfile.gettempdir(), 'mzpedal-board-net.xml')
    subprocess.run([CLI, 'sch', 'export', 'netlist', '--format', 'kicadxml', '-o', path, SCH],
                   check=True, capture_output=True)
    root = ET.parse(path).getroot()
    parts = {}
    for c in root.iter('comp'):
        parts[c.get('ref')] = dict(value=c.findtext('value'), footprint=c.findtext('footprint'),
                                   uuid=c.find('tstamps').text.split()[0])
    pads = {}
    for n in root.iter('net'):
        name = n.get('name').lstrip('/')
        for node in n.iter('node'):
            if not name.startswith('unconnected-'):
                pads[(node.get('ref'), node.get('pin'))] = name
    return parts, pads


def load(fpid):
    lib, name = fpid.split(':')
    fp = pcbnew.FootprintLoad(os.path.join(SHARE, 'footprints', lib + '.pretty'), name)
    if fp is None:
        raise SystemExit('no footprint ' + fpid)
    fp.SetFPID(pcbnew.LIB_ID(lib, name))
    return fp


def line(board, layer, x1, y1, x2, y2, width=0.12, rect=False):
    s = pcbnew.PCB_SHAPE(board)
    s.SetShape(pcbnew.SHAPE_T_RECT if rect else pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(at(x1, y1))
    s.SetEnd(at(x2, y2))
    s.SetLayer(layer)
    s.SetWidth(mm(width))
    board.Add(s)


def text(board, layer, s, x, y, size=1.0):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(s)
    t.SetPosition(at(x, y))
    t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
    t.SetTextThickness(mm(size * 0.15))
    board.Add(t)


def main():
    parts, pads = netlist()
    missing = set(parts) - set(PLACE)
    if missing:
        raise SystemExit('no place for ' + ', '.join(sorted(missing)))

    board = pcbnew.BOARD()
    for name in sorted(set(pads.values())):
        board.Add(pcbnew.NETINFO_ITEM(board, name))

    for ref, p in sorted(parts.items()):
        fp = load(p['footprint'])
        fp.SetReference(ref)
        fp.SetValue(p['value'])
        fp.SetPath(pcbnew.KIID_PATH('/' + p['uuid']))
        x, y, turn = PLACE[ref]
        fp.SetPosition(at(x, y))
        fp.SetOrientationDegrees(turn)
        board.Add(fp)
        for pad in fp.Pads():
            net = pads.get((ref, pad.GetNumber()))
            if net:
                pad.SetNet(board.FindNet(net))
        # a plug's name, in words, on the silkscreen beside it
        if ref.startswith('J'):
            v = fp.Value()
            v.SetLayer(pcbnew.F_SilkS)
            v.SetTextSize(pcbnew.VECTOR2I(mm(0.9), mm(0.9)))
            v.SetTextThickness(mm(0.14))
            v.SetPosition(at(x + 1.5, y + (-3.6 if y < H / 2 else 4.6)))
            fp.Reference().SetVisible(False)   # the name says more than J7

    for i, (x, y) in enumerate(HOLES, 1):
        fp = load('MountingHole:MountingHole_3.2mm_M3_Pad')
        fp.SetReference('H%d' % i)
        fp.SetPosition(at(x, y))
        fp.SetAttributes(fp.GetAttributes() | pcbnew.FP_BOARD_ONLY | pcbnew.FP_EXCLUDE_FROM_BOM)
        board.Add(fp)
        for pad in fp.Pads():
            pad.SetNet(board.FindNet('GND'))

    line(board, pcbnew.Edge_Cuts, 0, 0, W, H, 0.1, rect=True)
    x1, y1, x2, y2 = BUCK_BOX
    line(board, pcbnew.F_SilkS, x1, y1, x2, y2, rect=True)
    text(board, pcbnew.F_SilkS, '5V REG', (x1 + x2) / 2 - 2, (y1 + y2) / 2, 0.9)
    for i, name in enumerate(['OUT', 'GND', 'IN']):   # beside the pins used, as on the module
        text(board, pcbnew.F_SilkS, name, 12.8, 26 + 2.54 * i, 0.8)
    text(board, pcbnew.F_SilkS, 'MzPedal combined board v0.1 (rough)', 56, 63.5, 1.0)
    text(board, pcbnew.F_SilkS, 'STAR', 15, 21, 0.9)

    # the ground plane: the whole underside
    zone = pcbnew.ZONE(board)
    zone.SetLayer(pcbnew.B_Cu)
    zone.SetNet(board.FindNet('GND'))
    outline = zone.Outline()
    outline.NewOutline()
    for x, y in [(0.5, 0.5), (W - 0.5, 0.5), (W - 0.5, H - 0.5), (0.5, H - 0.5)]:
        outline.Append(at(x, y))
    zone.SetLocalClearance(mm(0.4))
    zone.SetMinThickness(mm(0.25))
    board.Add(zone)
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())

    tb = board.GetTitleBlock()
    tb.SetTitle('MzPedal combined board')
    tb.SetRevision('0.1 rough')
    tb.SetComment(0, 'Made by docs/pcb/gen-layout.py - a first placement, not yet routed')

    pcbnew.SaveBoard(PCB, board)
    print('wrote', os.path.relpath(PCB), '-', len(parts), 'parts')


main()
