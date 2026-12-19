"""Builds docs/DeadReckoning_Presentation.pptx (python-pptx + Pillow).

Run from the repository root:  python docs/presentation/build_presentation.py

Visual direction "Cinematic Geospatial Command", taken from the reference
material: midnight-navy command-centre backgrounds with a faint GIS grid and
street-network lines, cyan for spatial data, fire orange for incidents.
Every screenshot is a real capture from `DeadReckoning --capture`; the cover
uses the scene-only capture (panels hidden) with a gradient laid over it.
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter
from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_CONNECTOR, MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.oxml.ns import qn
from pptx.util import Inches, Pt

ROOT = Path(__file__).resolve().parents[2]
SHOTS = ROOT / "docs" / "screenshots"
UML = ROOT / "docs" / "uml"
GEN = ROOT / "docs" / "presentation" / "generated"
OUT = ROOT / "docs" / "DeadReckoning_Presentation.pptx"

# --- palette (Presentation Color palette.png) --------------------------------
HEX = {
    "navy": "101B2B",   # main background
    "deep": "233C55",   # panels, lines
    "cyan": "20B8D5",   # spatial data and technology
    "orange": "F07832", # incidents and action
    "mist": "E8EDF2",   # text and contrast
    "steel": "65758A",  # secondary information
}
NAVY, DEEP, CYAN, ORANGE, MIST, STEEL = (RGBColor.from_string(HEX[k]) for k in
                                          ("navy", "deep", "cyan", "orange", "mist", "steel"))
PANEL = RGBColor(0x15, 0x25, 0x39)
SOFT = RGBColor(0xB4, 0xC0, 0xCD)   # body text on navy (between mist and steel)
FONT = "Segoe UI"
MONO = "Consolas"

W_IN, H_IN = 13.333, 7.5
PX_W, PX_H = 1920, 1080

TOTAL_MAIN = 11


def rgb(key, a=255):
    h = HEX[key]
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), a)


# =============================================================================
# Generated backgrounds
# =============================================================================
def draw_grid(d, step, colour, x0=0, x1=PX_W):
    for x in range((x0 // step) * step, x1, step):
        d.line([(x, 0), (x, PX_H)], fill=colour, width=1)
    for y in range(0, PX_H, step):
        d.line([(x0, y), (x1, y)], fill=colour, width=1)


def street_network(rng, region, n_paths, colour, node_colour, width=2):
    """Manhattan-style polylines with nodes, like a road layer on a GIS map."""
    layer = Image.new("RGBA", (PX_W, PX_H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    x0, y0, x1, y1 = region
    for _ in range(n_paths):
        x, y = rng.randint(x0, x1), rng.randint(y0, y1)
        pts = [(x, y)]
        for _ in range(rng.randint(3, 6)):
            if rng.random() < 0.5:
                x = min(max(x + rng.choice([-1, 1]) * rng.randint(60, 260), x0), x1)
            else:
                y = min(max(y + rng.choice([-1, 1]) * rng.randint(50, 200), y0), y1)
            pts.append((x, y))
        d.line(pts, fill=colour, width=width, joint="curve")
        for p in pts:
            r = 3
            d.ellipse([p[0] - r, p[1] - r, p[0] + r, p[1] + r], fill=node_colour)
    return layer


def glow(centre, radius, colour):
    layer = Image.new("RGBA", (PX_W, PX_H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    cx, cy = centre
    d.ellipse([cx - radius, cy - radius, cx + radius, cy + radius], fill=colour)
    return layer.filter(ImageFilter.GaussianBlur(radius * 0.55))


def hud_corners(d, colour, inset=26, arm=46):
    for (cx, cy, sx, sy) in ((inset, inset, 1, 1), (PX_W - inset, inset, -1, 1),
                             (inset, PX_H - inset, 1, -1), (PX_W - inset, PX_H - inset, -1, -1)):
        d.line([(cx, cy), (cx + sx * arm, cy)], fill=colour, width=2)
        d.line([(cx, cy), (cx, cy + sy * arm)], fill=colour, width=2)


def make_content_background(path):
    rng = random.Random(7)
    img = Image.new("RGBA", (PX_W, PX_H), rgb("navy"))
    img.alpha_composite(glow((PX_W + 80, -60), 520, rgb("cyan", 46)))
    img.alpha_composite(glow((-120, PX_H + 80), 460, rgb("orange", 34)))
    d = ImageDraw.Draw(img)
    draw_grid(d, 48, rgb("deep", 70))
    draw_grid(d, 240, rgb("deep", 150))
    img.alpha_composite(street_network(rng, (1380, 40, 1900, 330), 6, rgb("cyan", 55), rgb("cyan", 120)))
    img.alpha_composite(street_network(rng, (20, 820, 520, 1060), 5, rgb("orange", 38), rgb("orange", 90)))
    d = ImageDraw.Draw(img)
    hud_corners(d, rgb("steel", 150))
    img.convert("RGB").save(path, quality=92)


def make_section_background(path):
    """Darker variant with a stronger network for the message slides."""
    rng = random.Random(11)
    img = Image.new("RGBA", (PX_W, PX_H), rgb("navy"))
    img.alpha_composite(glow((PX_W * 0.78, PX_H * 0.45), 560, rgb("cyan", 40)))
    img.alpha_composite(glow((PX_W * 0.84, PX_H * 0.52), 120, rgb("orange", 120)))
    d = ImageDraw.Draw(img)
    draw_grid(d, 48, rgb("deep", 60))
    img.alpha_composite(street_network(rng, (980, 60, 1880, 1020), 22, rgb("cyan", 70), rgb("cyan", 150)))
    d = ImageDraw.Draw(img)
    cx, cy = int(PX_W * 0.84), int(PX_H * 0.52)
    for r, a in ((16, 255), (44, 130), (86, 60)):
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=rgb("orange", a), width=3)
    hud_corners(d, rgb("steel", 150))
    img.convert("RGB").save(path, quality=92)


def make_cover(path):
    shot = Image.open(SHOTS / "00_scene_cover.jpg").convert("RGBA")
    w, h = shot.size
    scale = PX_W / w
    shot = shot.resize((PX_W, round(h * scale)), Image.LANCZOS)
    top = (shot.height - PX_H) // 2
    img = shot.crop((0, top, PX_W, top + PX_H))
    # left-to-right and bottom gradients so the title reads over the city
    grad = Image.new("RGBA", (PX_W, PX_H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(grad)
    navy = rgb("navy")[:3]
    for x in range(PX_W):
        t = x / PX_W
        a = 250 if t < 0.28 else max(0, int(250 * (1 - (t - 0.28) / 0.42)))
        gd.line([(x, 0), (x, PX_H)], fill=navy + (a,))
    img.alpha_composite(grad)
    grad = Image.new("RGBA", (PX_W, PX_H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(grad)
    for y in range(PX_H):
        t = y / PX_H
        a = 0 if t < 0.72 else int(200 * (t - 0.72) / 0.28)
        gd.line([(0, y), (PX_W, y)], fill=navy + (a,))
    img.alpha_composite(grad)
    d = ImageDraw.Draw(img)
    for x in range(0, 760, 48):
        d.line([(x, 0), (x, PX_H)], fill=rgb("deep", 60))
    for y in range(0, PX_H, 48):
        d.line([(0, y), (760, y)], fill=rgb("deep", 60))
    hud_corners(d, rgb("mist", 120))
    img.convert("RGB").save(path, quality=92)


# =============================================================================
# pptx helpers
# =============================================================================
prs = Presentation()
prs.slide_width = Inches(W_IN)
prs.slide_height = Inches(H_IN)
BLANK = prs.slide_layouts[6]
SLIDE_NO = [0]


def set_alpha(shape, alpha):
    """alpha 0..1 for a solid-filled shape."""
    fill = shape.fill._xPr.find(qn("a:solidFill"))
    clr = fill[0]
    for old in clr.findall(qn("a:alpha")):
        clr.remove(old)
    clr.append(clr.makeelement(qn("a:alpha"), {"val": str(int(alpha * 100000))}))


def rect(slide, x, y, w, h, fill=None, line=None, shape=MSO_SHAPE.RECTANGLE, alpha=None, line_w=1.0):
    s = slide.shapes.add_shape(shape, Inches(x), Inches(y), Inches(w), Inches(h))
    if fill is None:
        s.fill.background()
    else:
        s.fill.solid()
        s.fill.fore_color.rgb = fill
        if alpha is not None:
            set_alpha(s, alpha)
    if line is None:
        s.line.fill.background()
    else:
        s.line.color.rgb = line
        s.line.width = Pt(line_w)
    s.shadow.inherit = False
    if s.has_text_frame:
        s.text_frame.text = ""
    return s


def text(slide, x, y, w, h, content, size=16, color=MIST, bold=False, font=FONT,
         align=PP_ALIGN.LEFT, anchor=MSO_ANCHOR.TOP, spacing=1.1, space_after=0):
    """content: str, or list of paragraphs; a paragraph is a str or a list of
    (text, color, bold) runs."""
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    tf.margin_left = tf.margin_right = Inches(0.04)
    tf.margin_top = tf.margin_bottom = Inches(0.02)
    paras = content if isinstance(content, list) else [content]
    for i, para in enumerate(paras):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.alignment = align
        p.line_spacing = spacing
        p.space_after = Pt(space_after)
        runs = para if isinstance(para, list) else [(para, color, bold)]
        for run_text, run_color, run_bold in runs:
            r = p.add_run()
            r.text = run_text
            r.font.size = Pt(size)
            r.font.name = font
            r.font.bold = run_bold
            r.font.color.rgb = run_color
    return tb


def bullets(slide, x, y, w, h, items, size=15, color=SOFT, gap=6, marker=CYAN):
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.margin_left = tf.margin_right = Inches(0.04)
    for i, item in enumerate(items):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.space_after = Pt(gap)
        p.line_spacing = 1.08
        m = p.add_run()
        m.text = "\u25C6  "
        m.font.size = Pt(size - 5)
        m.font.color.rgb = marker
        m.font.name = FONT
        runs = item if isinstance(item, list) else [(item, color, False)]
        for t, c, b in runs:
            r = p.add_run()
            r.text = t
            r.font.size = Pt(size)
            r.font.color.rgb = c
            r.font.bold = b
            r.font.name = FONT
    return tb


def picture(slide, path, x, y, w=None, h=None, border=DEEP):
    pic = slide.shapes.add_picture(str(path), Inches(x), Inches(y),
                                   Inches(w) if w else None, Inches(h) if h else None)
    if border is not None:
        pic.line.color.rgb = border
        pic.line.width = Pt(1.25)
    return pic


def aspect(path):
    with Image.open(path) as im:
        return im.width / im.height


def background(slide, path):
    slide.shapes.add_picture(str(path), 0, 0, prs.slide_width, prs.slide_height)


def line(slide, x1, y1, x2, y2, color=CYAN, width=1.25, dash=False):
    c = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, Inches(x1), Inches(y1), Inches(x2), Inches(y2))
    c.line.color.rgb = color
    c.line.width = Pt(width)
    if dash:
        ln = c.line._get_or_add_ln()
        ln.append(ln.makeelement(qn("a:prstDash"), {"val": "dash"}))
    return c


def node_dot(slide, x, y, color=CYAN, r=0.06):
    rect(slide, x - r, y - r, 2 * r, 2 * r, color, shape=MSO_SHAPE.OVAL)


def header(slide, number, kicker, title):
    text(slide, 0.62, 0.42, 9, 0.3, f"{number:02d}  \u00B7  {kicker.upper()}", size=11,
         color=CYAN, bold=True, font=MONO)
    text(slide, 0.62, 0.7, 12.1, 0.75, title, size=28, bold=True, color=MIST)
    line(slide, 0.66, 1.43, 2.4, 1.43, CYAN, 1.5)
    node_dot(slide, 2.4, 1.43, CYAN, 0.05)
    line(slide, 2.45, 1.43, 12.7, 1.43, DEEP, 0.75)


def footer(slide, number):
    text(slide, 0.62, 7.02, 8, 0.25, "DEAD RECKONING  \u00B7  CS-212 OBJECT-ORIENTED PROGRAMMING  \u00B7  NUST IGIS",
         size=9, color=STEEL, font=MONO)
    label = f"{number:02d} / {TOTAL_MAIN:02d}" if number <= TOTAL_MAIN else "APPENDIX"
    text(slide, 10.7, 7.02, 2.0, 0.25, label, size=9, color=STEEL, font=MONO, align=PP_ALIGN.RIGHT)


def content_slide(kicker, title):
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    background(s, GEN / "bg_content.jpg")
    header(s, SLIDE_NO[0], kicker, title)
    footer(s, SLIDE_NO[0])
    return s


def panel(slide, x, y, w, h, accent=CYAN, title=None, title_size=15):
    rect(slide, x, y, w, h, PANEL, DEEP, alpha=0.88)
    rect(slide, x, y, w, 0.05, accent)
    if title:
        text(slide, x + 0.2, y + 0.16, w - 0.4, 0.4, title, size=title_size, bold=True, color=accent)


def tag(slide, x, y, label, color=CYAN, w=None):
    w = w or 0.22 + 0.085 * len(label)
    rect(slide, x, y, w, 0.32, PANEL, color, shape=MSO_SHAPE.ROUNDED_RECTANGLE, line_w=0.75)
    text(slide, x, y + 0.035, w, 0.26, label, size=10, color=color, font=MONO, align=PP_ALIGN.CENTER)
    return w


def caption(slide, x, y, w, label, body):
    text(slide, x, y, w, 0.3, [[(label + "  ", CYAN, True), (body, SOFT, False)]], size=11)


# =============================================================================
# Slides
# =============================================================================
def slide_cover():
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    background(s, GEN / "cover.jpg")
    text(s, 0.75, 0.62, 7, 0.3, "NUST  \u00B7  INSTITUTE OF GEOGRAPHICAL INFORMATION SYSTEMS",
         size=11, color=CYAN, bold=True, font=MONO)
    text(s, 0.75, 1.35, 6.5, 2.2, ["DEAD", "RECKONING"], size=60, bold=True, spacing=0.9)
    rect(s, 0.8, 3.38, 0.5, 0.06, ORANGE)
    line(s, 1.32, 3.41, 3.4, 3.41, STEEL, 0.75)
    text(s, 0.75, 3.6, 5.6, 0.9, "An Object-Oriented Urban Incident Simulation and Reconstruction System",
         size=18, color=SOFT)
    text(s, 0.75, 4.55, 5.6, 0.8, [[("Every emergency happens somewhere. ", MIST, True),
                                    ("Understanding that place can change how we respond.", SOFT, False)]],
         size=14, spacing=1.15)
    tag(s, 0.78, 5.5, "C++17")
    tag(s, 1.55, 5.5, "QT 6")
    tag(s, 2.25, 5.5, "QT QUICK 3D")
    tag(s, 3.57, 5.5, "QML")
    tag(s, 4.15, 5.5, "CMAKE \u00B7 JSON")
    text(s, 0.75, 6.1, 6.5, 0.9, [
        [("CS-212 Object-Oriented Programming  \u00B7  Complex Engineering Problem  \u00B7  BE-2025", SOFT, False)],
        [("Team  ", ORANGE, True), ("[Student 1]  \u00B7  [Student 2]  \u00B7  [Student 3]", MIST, False),
         ("      Submitted to  ", ORANGE, True), ("Ms Alvina Anjum", MIST, False)],
    ], size=12, spacing=1.25)


def slide_problem():
    s = content_slide("The problem", "A map shows the present. An investigation needs the past.")
    text(s, 0.62, 1.75, 6.2, 2.4, [
        "A building fire, a crash on a main road and a substation failure each change the state of "
        "many connected objects: the target, the roads around it and the units sent to it.",
        "",
        [("A live map answers ", SOFT, False), ("\u201Cwhat is happening now?\u201D", MIST, True),
         (" After the event, reviewers ask ", SOFT, False),
         ("\u201Cwhat did the city look like at 08:03, and who was where?\u201D", ORANGE, True)],
    ], size=15, color=SOFT, spacing=1.2)
    panel(s, 0.62, 4.3, 6.2, 2.45, ORANGE, "What is missing in a static view")
    bullets(s, 0.82, 4.8, 5.8, 1.9, [
        "No ordered record of who did what and when",
        "No way to rebuild an earlier state of the city",
        "Rules (who may respond to what) live in people's heads",
    ], size=14, marker=ORANGE)
    panel(s, 7.1, 1.75, 5.6, 5.0, CYAN, "Objectives")
    bullets(s, 7.3, 2.3, 5.2, 4.4, [
        "Model buildings, roads and emergency units as C++ class hierarchies",
        "Simulate fires, road accidents and infrastructure failures with clear rules",
        "Dispatch units that drive along the street network",
        "Record every state change as an event, in order",
        "Rebuild any earlier state by replaying events",
        "Show it all in an interactive 3D city (Qt Quick 3D)",
        "Save and load scenarios as JSON",
        "Build the same city from a real GeoPackage map",
    ], size=14)


def slide_gis():
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    background(s, GEN / "bg_section.jpg")
    header(s, SLIDE_NO[0], "GIS and emergency response", "Location is part of every decision")
    footer(s, SLIDE_NO[0])
    text(s, 0.62, 1.75, 7.2, 1.3, [[("\u201CEvery emergency happens somewhere. ", MIST, True),
                                    ("Understanding that place can change how we respond.\u201D", ORANGE, True)]],
         size=22, spacing=1.1)
    cards = [
        ("PLACE", "Features with geometry",
         "Buildings have footprints and floors, roads are segments with lanes. Clicking the 3D city "
         "is a spatial query: which feature is here?", CYAN),
        ("NETWORK", "Roads form a graph",
         "In the built-in city 17 roads meet at 12 intersections. Units take the shortest path; a blocked "
         "road costs six times more, so traffic routes around it.", CYAN),
        ("PROXIMITY", "Bases and service areas",
         "Each unit starts from its home base building. A failed power substation takes its 260 m "
         "service radius offline, drawn on the ground.", ORANGE),
        ("TIME", "State changes over time",
         "Every change is a timestamped event. The city at 08:03 is the initial city plus the events "
         "up to 08:03.", ORANGE),
    ]
    w, gap = 3.55, 0.17
    for i, (k, t, body, c) in enumerate(cards):
        x = 0.62 + (i % 2) * (w + gap)
        y = 3.15 + (i // 2) * 1.9
        panel(s, x, y, w, 1.75, c)
        text(s, x + 0.2, y + 0.16, w - 0.4, 0.3, k, size=11, color=c, bold=True, font=MONO)
        text(s, x + 0.2, y + 0.43, w - 0.4, 0.35, t, size=14, bold=True)
        text(s, x + 0.2, y + 0.8, w - 0.4, 0.95, body, size=11, color=SOFT, spacing=1.05)
    text(s, 8.2, 6.35, 4.5, 0.5, "Built-in district, or real footprints and streets imported from a GeoPackage.",
         size=10, color=STEEL, align=PP_ALIGN.RIGHT)


def slide_solution():
    s = content_slide("Proposed solution", "DEAD RECKONING: simulate, respond, reconstruct")
    picture(s, SHOTS / "01_city_overview.jpg", 0.62, 1.72, w=7.6)
    caption(s, 0.62, 1.72 + 7.6 / 1.702 + 0.05, 7.6, "Real capture.",
            "Default city: 17 roads, 20 buildings (3 utilities), 6 emergency units.")
    feats = [
        ("3D city", "Qt Quick 3D scene, rotate / pan / zoom, click to select", CYAN),
        ("Incidents", "Fire, road accident, infrastructure failure, each with visible effects", ORANGE),
        ("Dispatch", "Units drive along roads; Available \u2192 Responding \u2192 At Scene \u2192 Returning", CYAN),
        ("Event history", "Every change recorded in order with time, type, entity and description", CYAN),
        ("Reconstruction", "Pick an event and see the city exactly as it was", ORANGE),
        ("Persistence", "Scenarios saved and loaded as JSON on a worker thread", CYAN),
        ("Custom maps", "GeoPackage buildings and roads become the same 3D city", ORANGE),
    ]
    y = 1.72
    for t, body, c in feats:
        rect(s, 8.5, y + 0.04, 0.06, 0.52, c)
        text(s, 8.7, y, 4.0, 0.3, t, size=14, bold=True, color=MIST)
        text(s, 8.7, y + 0.28, 4.0, 0.4, body, size=11, color=SOFT, spacing=1.0)
        y += 0.7


def slide_architecture():
    s = content_slide("System architecture", "Five layers, one direction of control")
    pw = 8.45
    ph = pw / aspect(UML / "architecture_diagram.png")
    picture(s, UML / "architecture_diagram.png", 0.62, 1.68 + (5.2 - ph) / 2, w=pw)
    x = 0.62 + pw + 0.2
    w = 12.71 - x
    panel(s, x, 1.68, w, 5.2, CYAN, "How the layers talk")
    bullets(s, x + 0.2, 2.2, w - 0.35, 4.6, [
        [("QML", MIST, True), (" draws the city and panels and never touches domain classes.", SOFT, False)],
        [("SimulationController", MIST, True), (" exposes list models, properties and Q_INVOKABLE requests.", SOFT, False)],
        [("SimulationEngine", MIST, True), (" is the only writer of state; every change is an Event.", SOFT, False)],
        [("Domain model", MIST, True), (" (dr_core) needs no GUI module, so 111 checks run headless.", SOFT, False)],
        [("MapImporter", MIST, True), (" reads GeoPackage layers through Qt SQL on a worker thread.", SOFT, False)],
        [("ScenarioRepository", MIST, True), (" writes JSON through QSaveFile and QtConcurrent.", SOFT, False)],
    ], size=11, gap=6)


def slide_oop():
    s = content_slide("Object-oriented design", "Hierarchies that carry real behaviour")
    iw = 10.2
    picture(s, UML / "class_overview.png", 0.62 + (12.08 - iw) / 2, 1.62, w=iw)
    y = 1.62 + iw / aspect(UML / "class_overview.png") + 0.14
    items = [
        ("ABSTRACTION", "CityEntity, Vehicle, EmergencyVehicle, Event and IncidentEvent are abstract interfaces.", CYAN),
        ("ENCAPSULATION", "State is private; a Building changes only via ignite(), extinguish(), applyDamage().", CYAN),
        ("INHERITANCE", "CityEntity \u2192 Vehicle \u2192 EmergencyVehicle \u2192 FireTruck: four levels.", ORANGE),
        ("POLYMORPHISM", "acceptsIncident(), roleFor(), apply(), clone() are called through base pointers.", ORANGE),
    ]
    w, gap = 2.9, 0.16
    h = 6.85 - y
    for i, (k, body, c) in enumerate(items):
        x = 0.62 + i * (w + gap)
        panel(s, x, y, w, h, c)
        text(s, x + 0.16, y + 0.13, w - 0.3, 0.3, k, size=11, bold=True, color=c, font=MONO)
        text(s, x + 0.16, y + 0.42, w - 0.3, h - 0.45, body, size=11, color=SOFT, spacing=1.03)


def slide_workflows():
    s = content_slide("Core functionality", "From incident to resolution")
    shots = [
        ("02_fire_incident.jpg", "FIRE", "Building ignites; flames and smoke; integrity drops", ORANGE),
        ("05_road_accident.jpg", "ROAD ACCIDENT", "Road closed; crashed cars and hazard light", ORANGE),
        ("04_multiple_incidents.jpg", "INFRASTRUCTURE FAILURE", "Substation offline; service radius shown", CYAN),
    ]
    w, gap = 3.95, 0.12
    ph = w / 1.702
    for i, (f, k, body, c) in enumerate(shots):
        x = 0.62 + i * (w + gap)
        picture(s, SHOTS / f, x, 1.68, w=w)
        text(s, x, 1.68 + ph + 0.06, w, 0.28, k, size=11, bold=True, color=c, font=MONO)
        text(s, x, 1.68 + ph + 0.32, w, 0.3, body, size=11, color=SOFT)
    y = 1.68 + ph + 0.82
    stages = [("AVAILABLE", STEEL), ("RESPONDING", CYAN), ("AT SCENE", ORANGE), ("RETURNING", STEEL), ("AVAILABLE", STEEL)]
    sw = 2.25  # 5 shapes + 4 gaps fit in 12.08 in
    for i, (name, c) in enumerate(stages):
        x = 0.62 + i * (sw + 0.15)
        shp = MSO_SHAPE.PENTAGON if i == 0 else MSO_SHAPE.CHEVRON
        rect(s, x, y, sw + 0.1, 0.5, PANEL, c, shape=shp, alpha=0.9)
        text(s, x + 0.25, y + 0.11, sw - 0.3, 0.3, name, size=11, bold=True, color=c, font=MONO, align=PP_ALIGN.CENTER)
    text(s, 0.62, y + 0.62, 12.1, 0.9, [
        [("Dispatch ", MIST, True), ("routes a unit over the road graph (Dijkstra). ", SOFT, False),
         ("Arrival ", MIST, True), ("is recorded when the clock reaches the ETA. ", SOFT, False),
         ("Resolution ", MIST, True), ("needs a primary unit on scene (FireTruck for fire, Ambulance for accidents, "
                                       "RepairCrew for failures). All responders then drive back to base.", SOFT, False)],
    ], size=12, spacing=1.1)


def slide_reconstruction():
    s = content_slide("Historical reconstruction", "Rebuild any moment by replaying the record")
    picture(s, SHOTS / "06_historical_reconstruction.jpg", 5.25, 1.68, w=7.45)
    caption(s, 5.25, 1.68 + 7.45 / 1.702 + 0.05, 7.45, "Real capture.",
            "City after event #2 (08:01): Northgate Market burning, Engine 1 just dispatched.")
    steps = [
        ("Keep the initial city", "stored once when the scenario starts"),
        ("Record events in order", "OrderedLog<LogEntry>, append-only"),
        ("Pick a moment", "click an event or drag along the timeline"),
        ("Copy and replay", "City copy(initial); apply events 0..k"),
        ("Show it as history", "desaturated, orange frame; live clock keeps running"),
    ]
    y = 1.72
    for i, (t, d) in enumerate(steps):
        rect(s, 0.62, y, 0.44, 0.44, PANEL, ORANGE if i == 3 else CYAN, shape=MSO_SHAPE.OVAL, line_w=1.5)
        text(s, 0.62, y + 0.07, 0.44, 0.3, str(i + 1), size=13, bold=True,
             color=ORANGE if i == 3 else CYAN, align=PP_ALIGN.CENTER, font=MONO)
        if i < len(steps) - 1:
            line(s, 0.84, y + 0.46, 0.84, y + 0.84, DEEP, 1.0)
        text(s, 1.22, y - 0.02, 3.9, 0.3, t, size=14, bold=True)
        text(s, 1.22, y + 0.27, 3.9, 0.3, d, size=11, color=SOFT, font=MONO if i in (1, 3) else FONT)
        y += 0.86
    panel(s, 0.62, 6.08, 4.35, 0.78, ORANGE)
    text(s, 0.8, 6.18, 4.05, 0.62, "The log is only read during replay, so looking at the past can never "
         "change it. Movement is computed from route and time, so replay is exact.", size=10, color=SOFT)


def slide_custom_map():
    s = content_slide("Custom maps", "Real buildings and streets from a GeoPackage")
    big = 7.6
    picture(s, SHOTS / "map_03_dispatch.jpg", 0.62, 1.68, w=big)
    caption(s, 0.62, 1.68 + big / 1.702 + 0.05, big, "Real capture.",
            "NUST H-12 from OpenStreetMap: 121 buildings, 401 road sections, a fire and two units en route.")
    x, w = 8.45, 4.25
    h = w / 1.702
    picture(s, SHOTS / "map_07_import_step2.jpg", x, 1.68, w=w)
    caption(s, x, 1.68 + h + 0.04, w, "Import dialog.", "Field values mapped to simulation roles.")
    steps = [
        ("Read", "Qt SQL reads the .gpkg, WkbReader decodes geometry"),
        ("Place", "LocalFrame: metres around a reference point"),
        ("Classify", "field = value \u2192 role, e.g. amenity = hospital"),
        ("Connect", "Split at junctions, keep the largest network"),
    ]
    y = 1.68 + h + 0.42
    for i, (k, body) in enumerate(steps):
        c = ORANGE if i == 2 else CYAN
        rect(s, x, y + 0.04, 0.06, 0.46, c)
        text(s, x + 0.18, y, w - 0.2, 0.28, k, size=13, bold=True, color=MIST)
        text(s, x + 0.18, y + 0.27, w - 0.2, 0.28, body, size=10, color=SOFT, spacing=1.0)
        y += 0.54


def slide_demo():
    s = content_slide("Demonstration", "The running application")
    big = 7.9
    picture(s, SHOTS / "07_latest_state.jpg", 0.62, 1.68, w=big)
    caption(s, 0.62, 1.68 + big / 1.702 + 0.05, big, "08:14",
            "Fire resolved, accident and failure still open, Engine 1 returning to base.")
    small = [("03_units_dispatched.jpg", "08:03", "Engine 1 and Medic 1 en route"),
             ("05_road_accident.jpg", "08:14", "Mall Road closed, details on the right")]
    w = 3.8
    x = 12.7 - w
    h = w / 1.702
    for i, (f, t, cap) in enumerate(small):
        y = 1.68 + i * (h + 0.45)
        picture(s, SHOTS / f, x, y, w=w)
        caption(s, x, y + h + 0.04, w, t, cap)
    text(s, 0.62, 6.68, 8.0, 0.3, "All screenshots are produced by DeadReckoning --capture, a scripted session in the real application.",
         size=10, color=STEEL)


def slide_conclusion():
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    background(s, GEN / "bg_section.jpg")
    header(s, SLIDE_NO[0], "Conclusion and future work", "What we built, and where it could go")
    footer(s, SLIDE_NO[0])
    panel(s, 0.62, 1.75, 4.15, 3.45, CYAN, "Delivered")
    bullets(s, 0.82, 2.28, 3.8, 2.85, [
        "Interactive Qt Quick 3D city with selection and camera control",
        "Three incident types with visible 3D effects",
        "Road-network dispatch and a full unit lifecycle",
        "Event history and replay-based reconstruction",
        "GeoPackage import: real footprints and streets",
        "JSON save / load, 111 passing core checks",
        "UML class, use-case and architecture diagrams",
    ], size=12, gap=4)
    panel(s, 4.95, 1.75, 4.15, 3.45, ORANGE, "Future work")
    bullets(s, 5.15, 2.28, 3.8, 2.85, [
        "Shapefile / GeoJSON import, courtyards (polygon holes)",
        "Fire spread to neighbouring buildings over time",
        "Traffic-aware travel times and incident priorities",
        "Automatic dispatch suggestions from distance and role",
        "Side-by-side comparison of two moments in time",
    ], size=12, gap=5, marker=ORANGE)
    text(s, 0.62, 5.55, 8.5, 0.9, [[("Every emergency happens somewhere. ", MIST, True),
                                   ("Understanding that place can change how we respond.", ORANGE, True)]],
         size=18, spacing=1.1)
    text(s, 9.6, 5.55, 3.1, 0.9, ["Thank you", "Questions?"], size=20, bold=True, align=PP_ALIGN.RIGHT, spacing=1.0)


COVERAGE = [
    ("Course outline topic", "Where it appears in DEAD RECKONING"),
    ("Pointers", "unique_ptr ownership, shared_ptr log entries, observer pointers from City::find(), dynamic_cast"),
    ("Classes and objects", "About 60 classes and structs across models, events, simulation, geodata, persistence, rendering and controllers"),
    ("Constructors and destructors", "Protected base constructors, copy constructors, virtual ~CityEntity(), RAII GeoPackage connection"),
    ("Composition / aggregation", "City owns entities and incidents; SimulationEngine owns cities and EventLogger"),
    ("Objects as arguments / returned", "newScenario(City), Investigation::reconstructAt() returns City, route() returns Route"),
    ("const, this, static", "const getters and const City&, self-assignment check, static liveCount(), ScenarioStart"),
    ("Operator overloading", "SimTime ++ + += - < ==, Point2D + - * ==, City::operator[], OrderedLog::operator[]"),
    ("Friend functions and classes", "friend distance() and operator<<, friend swap(), friend class ScenarioRepository"),
    ("Inheritance", "CityEntity \u2192 Building \u2192 UtilityFacility; Vehicle \u2192 EmergencyVehicle \u2192 FireTruck"),
    ("Polymorphism, abstract classes", "Pure virtual interfaces, overrides, virtual clone(), template method apply()"),
    ("Function overloading", "toString() for 8 enums, City::find(id) / find(point), reconstructAt(index / time)"),
    ("Templates", "OrderedLog<T>, City::findAs<T>(), City::all<T>(), parseEnum<>(), WkbReader::read<T>()"),
    ("Exception handling", "SimulationError \u2192 InvalidTarget / InvalidOperation / Persistence \u2192 GeoData, shown as UI messages"),
    ("Event-driven programming", "Qt signals and slots, Q_PROPERTY notifications, QML mouse and key handlers, QTimer"),
    ("File handling", "JSON scenarios via QJsonDocument, QFile and QSaveFile (atomic write); binary WKB geometry"),
    ("Multithreading", "saveAsync() and the map import with QtConcurrent::run and QFutureWatcher"),
    ("Namespaces", "dr, dr::ui, anonymous namespaces for file-local helpers"),
    ("Database handling", "GeoPackage (SQLite) read with Qt SQL: metadata tables, PRAGMA table_info, value counts with COUNT(*) ... GROUP BY"),
]


def slide_coverage():
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    background(s, GEN / "bg_content.jpg")
    text(s, 0.62, 0.42, 9, 0.3, "APPENDIX  \u00B7  COURSE OUTLINE", size=11, color=CYAN, bold=True, font=MONO)
    text(s, 0.62, 0.7, 12.1, 0.75, "CS-212 topics used in the project", size=28, bold=True)
    line(s, 0.66, 1.43, 12.7, 1.43, DEEP, 0.75)
    footer(s, SLIDE_NO[0])
    rows, cols = len(COVERAGE), 2
    row_h = 0.27
    shape = s.shapes.add_table(rows, cols, Inches(0.62), Inches(1.6), Inches(12.08), Inches(row_h * rows))
    tbl = shape.table
    tbl.columns[0].width = Inches(3.3)
    tbl.columns[1].width = Inches(8.78)
    tbl_pr = shape._element.graphic.graphicData.tbl.tblPr
    for attr in ("bandRow", "firstRow"):
        tbl_pr.set(attr, "0")
    for r, row in enumerate(COVERAGE):
        tbl.rows[r].height = Inches(row_h)
        for c, val in enumerate(row):
            cell = tbl.cell(r, c)
            cell.fill.solid()
            cell.fill.fore_color.rgb = DEEP if r == 0 else (PANEL if r % 2 else NAVY)
            cell.margin_left = cell.margin_right = Inches(0.08)
            cell.margin_top = cell.margin_bottom = Inches(0.02)
            cell.vertical_anchor = MSO_ANCHOR.MIDDLE
            p = cell.text_frame.paragraphs[0]
            p.text = ""
            run = p.add_run()
            run.text = val
            run.font.size = Pt(10)
            run.font.name = FONT
            run.font.bold = r == 0 or c == 0
            run.font.color.rgb = CYAN if r == 0 else (MIST if c == 0 else SOFT)


def main():
    GEN.mkdir(parents=True, exist_ok=True)
    make_content_background(GEN / "bg_content.jpg")
    make_section_background(GEN / "bg_section.jpg")
    make_cover(GEN / "cover.jpg")

    slide_cover()
    slide_problem()
    slide_gis()
    slide_solution()
    slide_architecture()
    slide_oop()
    slide_workflows()
    slide_reconstruction()
    slide_custom_map()
    slide_demo()
    slide_conclusion()
    slide_coverage()
    prs.save(OUT)
    print(f"wrote {OUT} ({len(prs.slides)} slides)")


if __name__ == "__main__":
    main()
