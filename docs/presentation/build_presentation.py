"""Builds docs/DeadReckoning_Presentation.pptx (python-pptx + Pillow).

Run from the repository root:  python docs/presentation/build_presentation.py

Visual direction "Cinematic Geospatial Command", taken from the reference
material: midnight-navy command-centre backgrounds with a faint GIS grid and
street-network lines, cyan for spatial data, fire orange for incidents.
Every screenshot is a real capture from `DeadReckoning --capture`; the cover
uses the scene-only capture (panels hidden) with a gradient laid over it.
"""
import random
import re
import sys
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
# Code snippets from the real source (tools/cs212_concepts.py)
# =============================================================================
sys.path.insert(0, str(ROOT / "tools"))
import cs212_concepts as cc  # noqa: E402

TAGS = cc.scan()
TOPIC = {t.title: t for t in cc.TOPICS}

KEYWORDS = set(
    "class struct enum public private protected virtual override final const constexpr static friend "
    "return template typename using namespace operator new delete default noexcept explicit switch case "
    "for if else while break try catch throw auto this signals inline function property".split())
TOKEN = re.compile(r'(//.*$)|("(?:\\.|[^"\\])*")|([A-Za-z_]\w*)|(\s+)|(.)')
CODE_BG = RGBColor(0x0B, 0x14, 0x22)


def code_runs(line):
    runs = []
    for m in TOKEN.finditer(line):
        comment, string, word, space, other = m.groups()
        if comment:
            runs.append((comment, STEEL))
        elif string:
            runs.append((string, ORANGE))
        elif word:
            runs.append((word, CYAN if word in KEYWORDS else MIST))
        else:
            runs.append((space or other, MIST))
    return runs or [(" ", MIST)]


def excerpt(topic, file_part, count, before=0):
    tag = cc.find(topic, file_part, TAGS)
    start, code = cc.snippet(tag, count, before)
    return f"{tag.rel}:{start}", code


def code_panel(slide, x, y, w, h, excerpts, max_size=14):
    """Dark panel with one or more labelled code excerpts (label, code)."""
    rect(slide, x, y, w, h, CODE_BG, DEEP, alpha=0.94)
    lines = [l for _, code in excerpts for l in code.split("\n")]
    longest = max(len(l) for l in lines)
    by_width = (w - 0.4) * 72 / (0.55 * max(longest, 40))
    by_height = (h - 0.3 - 0.34 * len(excerpts) - 0.08 * (len(excerpts) - 1)) * 72 / (1.2 * len(lines))
    size = max(7.5, min(max_size, by_width, by_height))
    lh = size * 1.2 / 72
    cy = y + 0.16
    for label, code in excerpts:
        text(slide, x + 0.2, cy, w - 0.4, 0.26, label, size=9, color=CYAN, font=MONO)
        cy += 0.32
        n = len(code.split("\n"))
        tb = slide.shapes.add_textbox(Inches(x + 0.2), Inches(cy), Inches(w - 0.4), Inches(n * lh + 0.05))
        tf = tb.text_frame
        tf.word_wrap = False
        tf.margin_left = tf.margin_right = tf.margin_top = tf.margin_bottom = 0
        for i, l in enumerate(code.split("\n")):
            p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
            p.line_spacing = 1.0
            for t, c in code_runs(l):
                r = p.add_run()
                r.text = t
                r.font.size = Pt(size)
                r.font.name = MONO
                r.font.color.rgb = c
        cy += n * lh + 0.12
    return size


# =============================================================================
# Speaker script (speaker notes + docs/presentation/Presentation_Script.*)
# =============================================================================
SPEAKERS = {1: "[Student 1]", 2: "[Student 2]", 3: "[Student 3]"}
SCRIPT = []  # (slide number, title, speaker, text)


def say(slide, speaker, title, words):
    words = " ".join(words.split())
    SCRIPT.append((SLIDE_NO[0], title, speaker, words))
    slide.notes_slide.notes_text_frame.text = f"{SPEAKERS[speaker]}:\n{words}"


# =============================================================================
# Slides
# =============================================================================
TOTAL_MAIN = 32
# Slide number of each outline topic (checked while building).
CONCEPT_SLIDE = {
    "Procedural programming": 8, "Pointers": 9, "Classes and objects": 10,
    "Constructors and destructors": 11, "Composition": 12, "Objects as arguments and return values": 13,
    "const, this and static": 14, "Arrays, strings and functions": 15,
    "Flow control and composite data types": 15, "Operator overloading": 16,
    "Friend functions and friend classes": 17, "Inheritance": 18, "Polymorphism and abstract classes": 19,
    "Function overloading and overriding": 20, "Templates and container classes": 21,
    "Exception handling": 22, "Event-driven programming": 23, "File handling": 24, "Multithreading": 25,
    "Database handling": 26, "Namespaces": 27, "Advanced topics": 27,
}


def new_slide(bg="bg_content.jpg"):
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    background(s, GEN / bg)
    return s


def slide_cover():
    s = new_slide("cover.jpg")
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
    x = 0.78
    for label in ("C++17", "QT 6", "QT QUICK 3D", "QML", "QT SQL", "CMAKE"):
        x += tag(s, x, 5.5, label) + 0.1
    text(s, 0.75, 6.1, 6.8, 0.9, [
        [("CS-212 Object-Oriented Programming  \u00B7  Complex Engineering Problem  \u00B7  BE-2025", SOFT, False)],
        [("Team  ", ORANGE, True), ("[Student 1]  \u00B7  [Student 2]  \u00B7  [Student 3]", MIST, False),
         ("      Submitted to  ", ORANGE, True), ("Ms Alvina Anjum", MIST, False)],
    ], size=12, spacing=1.25)
    say(s, 1, "Cover", """
        Good morning. We are [Student 1], [Student 2] and [Student 3]. Our CS-212 complex engineering problem is
        DEAD RECKONING, an object-oriented urban incident simulation and reconstruction system written in C++17
        with Qt 6. I will present the problem, the design and the first course topics. [Student 2] takes the
        middle of the course outline, from composition to templates, and [Student 3] covers exceptions, files,
        threads and the database, then testing, a short demonstration and our conclusions.""")


def slide_problem():
    s = content_slide("The problem", "A map shows the present. An investigation needs the past.")
    text(s, 0.62, 1.75, 6.2, 2.4, [
        "A building fire, a crash on a main road and a substation failure each change the state of "
        "many connected objects: the target, the roads around it and the units sent to it.",
        "",
        [("A live map answers ", SOFT, False), ("\u201CWhat is happening now?\u201D", MIST, True),
         (" After the event, reviewers ask ", SOFT, False),
         ("\u201CWhat did the city look like at 08:03, and who was where?\u201D", ORANGE, True)],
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
    say(s, 1, "The problem", """
        A live map answers what is happening now. After an emergency the question changes: what did the city
        look like at 08:03, and who was where? A fire, a road accident or a substation failure changes several
        connected objects at once, so a static picture cannot answer that. Our objectives are on the right: model
        the city as class hierarchies, simulate three incident types with clear rules, send units along the
        streets, record every change as an event, and rebuild any earlier moment by replaying those events. It
        all runs in a 3D view, scenarios are saved as JSON, and the city can also be built from a real map file.""")


def slide_comparison():
    s = content_slide("Existing solutions", "What already exists, and what we add")
    rows = [
        ("Kind of tool", "Examples", "What it does", "Gap DEAD RECKONING addresses"),
        ("Computer-aided dispatch (CAD)", "Commercial systems in emergency control rooms",
         "Live call handling, unit status and dispatch", "Licensed and operational; not open for studying how a response unfolded"),
        ("Desktop GIS", "QGIS, ArcGIS Pro", "Display and analysis of map layers",
         "Layers are static; no incident rules, no unit lifecycle"),
        ("Traffic simulators", "SUMO, MATSim", "Vehicle flows on road networks",
         "No incidents, response roles or replay of a response"),
        ("DEAD RECKONING", "This project (open source, C++17 / Qt 6)",
         "Incidents, dispatch, ordered event log, replay, 3D view",
         "Small and readable; loads real GeoPackage maps; educational, not operational"),
    ]
    widths = [2.75, 3.0, 3.0, 3.33]
    shape = s.shapes.add_table(len(rows), 4, Inches(0.62), Inches(1.75), Inches(sum(widths)), Inches(0.62 * len(rows)))
    tbl = shape.table
    tbl_pr = shape._element.graphic.graphicData.tbl.tblPr
    for attr in ("bandRow", "firstRow"):
        tbl_pr.set(attr, "0")
    for c, wd in enumerate(widths):
        tbl.columns[c].width = Inches(wd)
    for r, row in enumerate(rows):
        tbl.rows[r].height = Inches(0.5 if r == 0 else 0.78)
        for c, val in enumerate(row):
            cell = tbl.cell(r, c)
            cell.fill.solid()
            last = r == len(rows) - 1
            cell.fill.fore_color.rgb = DEEP if r == 0 else (RGBColor(0x1C, 0x35, 0x4D) if last else PANEL)
            cell.margin_left = cell.margin_right = Inches(0.1)
            cell.vertical_anchor = MSO_ANCHOR.MIDDLE
            p = cell.text_frame.paragraphs[0]
            p.text = ""
            run = p.add_run()
            run.text = val
            run.font.size = Pt(12 if r == 0 else 12)
            run.font.name = FONT
            run.font.bold = r == 0 or c == 0
            run.font.color.rgb = CYAN if r == 0 else (ORANGE if last and c == 0 else (MIST if c == 0 else SOFT))
    text(s, 0.62, 6.4, 12.1, 0.4, "DEAD RECKONING does not replace any of these tools. It joins their ideas "
         "(incident rules, a street network, map data, a time-ordered record) in one small object-oriented program.",
         size=11, color=STEEL)
    say(s, 1, "Existing solutions", """
        The proposal stage asks for a comparison with existing solutions. Computer-aided dispatch systems run
        real control rooms, but they are licensed operational products, not something a student can open and
        study. Desktop GIS such as QGIS or ArcGIS shows and analyses map layers, but the layers do not change by
        themselves: there are no incident rules and no unit lifecycle. Traffic simulators such as SUMO and MATSim
        model vehicle flows, not emergency roles or the replay of a response. Our project is much smaller than
        all of these. What it adds is one readable program that joins incident rules, routing, real map data and
        a time-ordered record you can replay.""")


def slide_solution():
    s = content_slide("Proposed solution", "DEAD RECKONING: simulate, respond, reconstruct")
    picture(s, SHOTS / "01_city_overview.jpg", 0.62, 1.72, w=7.6)
    caption(s, 0.62, 1.72 + 7.6 / 1.702 + 0.05, 7.6, "Real capture.",
            "Built-in city: 17 roads, 20 buildings (3 utilities), 6 emergency units.")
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
    say(s, 1, "Proposed solution", """
        This is a real capture of the built-in city: 17 road sections, 20 buildings of which 3 are utilities,
        and 6 emergency units. You can start a fire, a road accident or an infrastructure failure, send units that
        drive along the roads, and resolve the incident once the right unit is on scene. Every change goes into an
        event history, and clicking any event rebuilds the city as it was at that moment. Scenarios are saved
        as JSON, and the same city can be generated from a GeoPackage map with real buildings and streets.""")


def slide_architecture():
    s = content_slide("System architecture", "Three layers: presentation, business logic, data")
    pw = 8.2
    ph = pw / aspect(UML / "architecture_diagram.png")
    picture(s, UML / "architecture_diagram.png", 0.62, 1.68 + (5.2 - ph) / 2, w=pw)
    x = 0.62 + pw + 0.2
    w = 12.71 - x
    layers = [
        ("1  PRESENTATION (UI)", "qml/ views and the C++ bridge in src/controllers, src/rendering. "
         "QML never touches domain classes.", CYAN),
        ("2  BUSINESS LOGIC", "src/simulation, src/investigation, src/models, src/events. "
         "SimulationEngine is the only writer of state; every change is an Event.", ORANGE),
        ("3  DATA", "src/persistence (JSON files) and src/geodata (GeoPackage database through Qt SQL).", CYAN),
    ]
    y = 1.68
    for k, body, c in layers:
        panel(s, x, y, w, 1.6, c)
        text(s, x + 0.18, y + 0.14, w - 0.3, 0.3, k, size=11, bold=True, color=c, font=MONO)
        text(s, x + 0.18, y + 0.45, w - 0.3, 1.1, body, size=11, color=SOFT, spacing=1.05)
        y += 1.8
    say(s, 1, "Three-layer architecture", """
        The CEP asks for a three-layer architecture, and this is how the code is split. The presentation layer is
        the QML interface plus a thin C++ bridge that turns domain objects into rows the interface can show. The
        business logic layer is the simulation engine, the event classes and the city model. The data layer saves
        scenarios as JSON files and reads map data from a GeoPackage database. Control goes one way: the interface
        calls the controller, the controller calls the engine, and the engine reports back with Qt signals. The
        business and data layers build as a library with no GUI dependency, which is why our tests run without a
        window.""")


def slide_uml():
    s = content_slide("System design", "UML class design: inheritance, association, composition")
    iw = 10.2
    picture(s, UML / "class_overview.png", 0.62 + (12.08 - iw) / 2, 1.62, w=iw)
    y = 1.62 + iw / aspect(UML / "class_overview.png") + 0.14
    items = [
        ("INHERITANCE  \u25B7", "Hollow triangle. CityEntity \u2192 Vehicle \u2192 EmergencyVehicle \u2192 FireTruck; "
         "Event \u2192 IncidentEvent \u2192 FireEvent.", ORANGE),
        ("COMPOSITION  \u25C6", "Filled diamond. City owns its entities and incidents; the engine owns the cities "
         "and the EventLogger.", CYAN),
        ("ASSOCIATION  \u2192", "Investigation reads the initial city and the log without owning them; an incident "
         "refers to its responders by ID.", CYAN),
        ("ACCESS CONTROL", "Data private; base constructors and hooks protected; operations public. "
         "Friend only where needed (ScenarioRepository).", ORANGE),
    ]
    w, gap = 2.9, 0.16
    h = 6.85 - y
    for i, (k, body, c) in enumerate(items):
        x = 0.62 + i * (w + gap)
        panel(s, x, y, w, h, c)
        text(s, x + 0.16, y + 0.13, w - 0.3, 0.3, k, size=11, bold=True, color=c, font=MONO)
        text(s, x + 0.16, y + 0.42, w - 0.3, h - 0.45, body, size=11, color=SOFT, spacing=1.03)
    say(s, 1, "UML class design", """
        This is the class overview; the full class diagram with attributes, methods and multiplicities is in the
        repository and in the design report. Hollow triangles are inheritance: CityEntity, Vehicle,
        EmergencyVehicle and FireTruck form four levels. Filled diamonds are composition: a City owns its
        entities and incidents, so they are destroyed with it. Plain arrows are associations: Investigation reads
        the initial city and the log but does not own them. For access control, all data members are private,
        base-class constructors and hook functions are protected, and the operations are public.""")


def slide_outline_map():
    s = content_slide("Course outline", "CS-212 topics, one headline each")
    cols, cw, ch = 4, 2.95, 0.78
    for i, t in enumerate(cc.TOPICS):
        r, c = divmod(i, cols)
        x = 0.62 + c * (cw + 0.093)
        y = 1.66 + r * (ch + 0.06)
        accent = ORANGE if t.title in ("Inheritance", "Polymorphism and abstract classes") else CYAN
        rect(s, x, y, cw, ch, PANEL, DEEP, alpha=0.9)
        rect(s, x, y, 0.05, ch, accent)
        text(s, x + 0.14, y + 0.07, 0.4, 0.3, f"{i + 1:02d}", size=10, color=accent, bold=True, font=MONO)
        text(s, x + 0.52, y + 0.06, cw - 0.62, 0.45, t.title, size=11, bold=True, color=MIST, spacing=0.95,
             anchor=MSO_ANCHOR.TOP)
        text(s, x + cw - 0.95, y + ch - 0.27, 0.85, 0.24, f"slide {CONCEPT_SLIDE[t.title]}", size=9, color=STEEL,
             font=MONO, align=PP_ALIGN.RIGHT)
    text(s, 7.05, 6.25, 5.65, 0.6, [[("In the code: ", CYAN, True),
                                    ("every example carries a comment // [CS-212: topic]. "
                                     f"docs/COURSE_CONCEPTS.md lists all {len(TAGS)} marked places.", SOFT, False)]],
         size=11, spacing=1.05)
    say(s, 1, "Course outline map", f"""
        From here the headlines follow the CS-212 course outline: {len(cc.TOPICS)} topics, from procedural
        programming and pointers to multithreading, database handling and the advanced topics. Each concept slide
        shows real code from our repository with its file name and line number. In the source itself every example
        is marked with a comment that starts with CS-212 and the topic name, so the examiner can search for any
        topic. The file COURSE_CONCEPTS.md lists all {len(TAGS)} marked places.""")


def concept_slide(title, excerpts, points, why, speaker, notes, title_size=32):
    t = TOPIC[title]
    s = new_slide()
    assert CONCEPT_SLIDE[title] == SLIDE_NO[0], (title, SLIDE_NO[0])
    text(s, 0.62, 0.42, 11.5, 0.3, f"{SLIDE_NO[0]:02d}  \u00B7  CS-212 COURSE OUTLINE  \u00B7  {t.outline.upper()}",
         size=11, color=CYAN, bold=True, font=MONO)
    text(s, 0.62, 0.66, 12.1, 0.8, title, size=title_size, bold=True, color=MIST)
    line(s, 0.66, 1.43, 2.4, 1.43, ORANGE, 1.5)
    node_dot(s, 2.4, 1.43, ORANGE, 0.05)
    line(s, 2.45, 1.43, 12.7, 1.43, DEEP, 0.75)
    footer(s, SLIDE_NO[0])
    text(s, 0.62, 1.58, 12.1, 0.62, t.summary, size=13, color=SOFT, spacing=1.05)
    code_panel(s, 0.62, 2.32, 7.6, 4.55, excerpts)
    x, w = 8.42, 4.28
    panel(s, x, 2.32, w, 4.55, CYAN, "In DEAD RECKONING", title_size=13)
    bullets(s, x + 0.18, 2.78, w - 0.32, 2.6, points, size=11.5, gap=5)
    rect(s, x + 0.2, 5.62, w - 0.4, 0.02, DEEP)
    text(s, x + 0.2, 5.7, w - 0.4, 0.28, "WHY IT MATTERS HERE", size=9.5, color=ORANGE, bold=True, font=MONO)
    text(s, x + 0.2, 5.96, w - 0.4, 0.88, why, size=11, color=MIST, spacing=1.03)
    say(s, speaker, title, notes)
    return s


def concept_pair(left, right, speaker, notes):
    s = new_slide()
    footer(s, SLIDE_NO[0])
    text(s, 0.62, 0.42, 11.5, 0.3, f"{SLIDE_NO[0]:02d}  \u00B7  CS-212 COURSE OUTLINE", size=11, color=CYAN,
         bold=True, font=MONO)
    for i, (title, excerpts, points) in enumerate((left, right)):
        t = TOPIC[title]
        assert CONCEPT_SLIDE[title] == SLIDE_NO[0], (title, SLIDE_NO[0])
        x, w = 0.62 + i * 6.14, 5.94
        text(s, x, 0.7, w, 0.62, title, size=22, bold=True, color=MIST, anchor=MSO_ANCHOR.BOTTOM)
        line(s, x + 0.04, 1.36, x + 1.2, 1.36, ORANGE, 1.5)
        line(s, x + 1.2, 1.36, x + w, 1.36, DEEP, 0.75)
        text(s, x, 1.45, w, 0.28, t.outline.upper(), size=9.5, color=CYAN, bold=True, font=MONO)
        text(s, x, 1.75, w, 0.75, t.summary, size=11, color=SOFT, spacing=1.03)
        code_panel(s, x, 2.55, w, 3.0, excerpts, max_size=11)
        bullets(s, x, 5.68, w, 1.2, points, size=11, gap=3)
    say(s, speaker, f"{left[0]} / {right[0]}", notes)
    return s


def slide_testing():
    s = content_slide("Testing", "Unit and integration tests: 111 checks, 0 failed")
    # Counts printed by build/dr_core_tests (one line per group).
    groups = [
        ("value types", "Unit", 5, "SimTime and Point2D operators, distance()"),
        ("city model", "Unit", 9, "default city contents, deep copy, operator[] throws, liveCount() back to 0"),
        ("incident rules", "Unit", 10, "valid and invalid targets, history unchanged after a rejected action"),
        ("response and reconstruction", "Integration", 22, "dispatch, arrival, resolution, return; replay twice gives the same state"),
        ("road network", "Unit", 5, "12 intersections, routes stay on roads, failures close roads"),
        ("persistence", "Integration", 10, "save on a worker thread, load, broken file rejected"),
        ("shapes and local frames", "Unit", 14, "polygon area and containment, degree lengths, WKB in both byte orders"),
        ("geopackage import", "Integration", 36, "test .gpkg written with SQL, roles, junctions, then a full fire response"),
    ]
    assert sum(g[2] for g in groups) == 111
    rows = [("Test group", "Kind", "Checks", "What it verifies")] + [(a, b, str(c), d) for a, b, c, d in groups]
    widths = [2.35, 1.15, 0.8, 4.0]
    shape = s.shapes.add_table(len(rows), 4, Inches(0.62), Inches(1.7), Inches(sum(widths)), Inches(0.4 * len(rows)))
    tbl = shape.table
    tbl_pr = shape._element.graphic.graphicData.tbl.tblPr
    for attr in ("bandRow", "firstRow"):
        tbl_pr.set(attr, "0")
    for c, wd in enumerate(widths):
        tbl.columns[c].width = Inches(wd)
    for r, row in enumerate(rows):
        tbl.rows[r].height = Inches(0.5)
        for c, val in enumerate(row):
            cell = tbl.cell(r, c)
            cell.fill.solid()
            cell.fill.fore_color.rgb = DEEP if r == 0 else (PANEL if r % 2 else NAVY)
            cell.margin_left = cell.margin_right = Inches(0.08)
            cell.vertical_anchor = MSO_ANCHOR.MIDDLE
            p = cell.text_frame.paragraphs[0]
            p.text = ""
            run = p.add_run()
            run.text = val
            run.font.size = Pt(10.5)
            run.font.name = FONT
            run.font.bold = r == 0 or c == 0
            colour = CYAN if r == 0 else (ORANGE if c == 1 and val == "Integration" else (MIST if c == 0 else SOFT))
            run.font.color.rgb = colour
    x, w = 9.15, 3.55
    panel(s, x, 1.7, w, 5.15, ORANGE, "Whole-application runs", title_size=13)
    bullets(s, x + 0.18, 2.2, w - 0.32, 4.6, [
        [("--capture ", MIST, True), ("drives the real interface: incidents, dispatch, replay, screenshots.", SOFT, False)],
        [("--map --capture ", MIST, True), ("imports the sample map, walks the four dialog steps, saves, reloads "
                                            "and compares the event count.", SOFT, False)],
        [("Old files ", MIST, True), ("a format-1 scenario from version 2 must still load.", SOFT, False)],
        [("Exit code 0 ", MIST, True), ("only when every step passed; every screenshot in the deck comes from these runs.",
                                        SOFT, False)],
    ], size=11, gap=6, marker=ORANGE)
    text(s, 0.62, 6.48, 8.3, 0.36, "dr_core_tests builds without any GUI module and is registered with CTest.",
         size=11, color=STEEL)
    say(s, 3, "Testing", """
        The CEP asks for unit and integration testing. dr_core_tests has eight groups and 111 checks, and all of
        them pass. Unit groups test one class or a few: the operators, the city model, the incident rules, the
        road network and the geometry. Integration groups run several layers together: a full fire response with
        replay, saving on a worker thread and loading again, and a GeoPackage that the test writes with SQL and
        then imports and simulates. On top of that, the capture mode runs the real application: it clicks through
        a scenario, walks the four steps of the import dialog, saves and reloads, and returns exit code zero only
        if every step worked.""")


def slide_demo():
    s = content_slide("Demonstration", "Built-in city: incident, dispatch, reconstruction")
    big = 7.9
    picture(s, SHOTS / "06_historical_reconstruction.jpg", 0.62, 1.68, w=big)
    caption(s, 0.62, 1.68 + big / 1.702 + 0.05, big, "Historical view.",
            "City after event #2 (08:01): Northgate Market burning, Engine 1 just dispatched.")
    small = [("03_units_dispatched.jpg", "08:03", "Engine 1 and Medic 1 drive along the streets"),
             ("07_latest_state.jpg", "08:14", "Fire resolved, Engine 1 returning to base")]
    w = 3.8
    x = 12.7 - w
    h = w / 1.702
    for i, (f, t, cap) in enumerate(small):
        y = 1.68 + i * (h + 0.45)
        picture(s, SHOTS / f, x, y, w=w)
        caption(s, x, y + h + 0.04, w, t, cap)
    text(s, 0.62, 6.68, 8.0, 0.3, "Screenshots from DeadReckoning --capture, a scripted session in the real application.",
         size=10, color=STEEL)
    say(s, 3, "Demonstration: built-in city", """
        Here is the flow in the running program; if time allows we show it live. A fire starts at Northgate
        Market. We dispatch Engine 1 and Medic 1, and they drive along the street network on a shortest-path
        route. When the fire truck is on scene the incident can be resolved, and the units drive back. The large
        picture is the historical view: we clicked event two in the history, so the city is rebuilt by replaying
        the first two events. The view is tinted orange so nobody confuses it with the live state, and the live
        clock keeps running in the background.""")


def slide_custom_map():
    s = content_slide("Demonstration", "Custom map: real buildings and streets from a GeoPackage")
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
    say(s, 3, "Demonstration: custom map", """
        The same simulation also runs on real map data. This is the NUST H-12 campus from OpenStreetMap, stored in
        a GeoPackage. The import reads the file through Qt SQL, decodes the geometry, places it in metres around a
        reference point, and asks the user which attribute values mean hospital, fire station and so on. Roads are
        split at junctions and only the largest connected network is kept, so every unit can reach every road. The
        result is 121 buildings and 401 road sections, and fires, accidents, dispatch and replay all work on it.""")


def slide_challenges():
    s = content_slide("Challenges", "Problems we hit, and how we solved them")
    items = [
        ("Replay must be exact", "Vehicle positions first followed the frame rate.",
         "Position is computed from route, departure time and speed, so a replay always matches."),
        ("A rejected action must change nothing", "An exception half-way through left the city half-changed.",
         "Every event is applied to a copy of the city; the copy replaces the live city only on success."),
        ("Copying polymorphic objects", "A City holds base-class pointers; a plain copy would slice or share them.",
         "Virtual clone() in every class; the City copy constructor clones each entity."),
        ("Map files without GDAL", "GeoPackage geometry is binary and SQLite connections are per thread.",
         "Own WKB reader on top of Qt SQL; the worker thread opens its own connection."),
        ("Real roads do not connect", "OSM lines stop short of each other and cross without shared nodes.",
         "Join ends within 3 m, split at junctions, keep only the largest connected network."),
        ("3D rendering pitfalls", "A colour-adjustment effect turned the scene black; flames rendered white.",
         "A separate MultiEffect layer for colour; normal (SourceOver) blending for the particles."),
    ]
    w, h = 3.95, 2.45
    for i, (k, problem, fix) in enumerate(items):
        r, c = divmod(i, 3)
        x = 0.62 + c * (w + 0.115)
        y = 1.7 + r * (h + 0.15)
        panel(s, x, y, w, h, ORANGE if r == 0 else CYAN)
        text(s, x + 0.18, y + 0.15, w - 0.3, 0.32, k, size=13, bold=True, color=MIST)
        text(s, x + 0.18, y + 0.55, w - 0.3, 0.8, [[("Problem  ", ORANGE, True), (problem, SOFT, False)]],
             size=10.5, spacing=1.03)
        text(s, x + 0.18, y + 1.4, w - 0.3, 0.95, [[("Solution  ", CYAN, True), (fix, SOFT, False)]],
             size=10.5, spacing=1.03)
    say(s, 3, "Challenges and solutions", """
        Six problems taught us the most. Replay was not exact at first because vehicles moved with the frame
        rate; now a position is calculated from the route, the departure time and the speed. A rule that failed
        half-way could leave the city half-changed; now every event is applied to a copy first. Copying a city
        full of base-class pointers needed a virtual clone function. Reading GeoPackage files without GDAL meant
        writing our own binary geometry reader, and because database connections belong to one thread, the worker
        opens its own. Real roads from OpenStreetMap often do not touch, so we join close ends and keep the largest
        network. And two Qt Quick 3D effects behaved badly on our setup, so we replaced them.""")


def slide_conclusion():
    s = new_slide("bg_section.jpg")
    header(s, SLIDE_NO[0], "Conclusion and future work", "What we built, and where it could go")
    footer(s, SLIDE_NO[0])
    panel(s, 0.62, 1.75, 4.15, 3.45, CYAN, "Delivered")
    bullets(s, 0.82, 2.28, 3.8, 2.85, [
        "Interactive Qt Quick 3D city with selection and camera control",
        "Three incident types with visible 3D effects",
        "Road-network dispatch and a full unit lifecycle",
        "Event history and replay-based reconstruction",
        "GeoPackage import: real footprints and streets",
        f"All {len(cc.TOPICS)} course outline topics, {len(TAGS)} marked places",
        "UML diagrams, reports, 111 passing checks",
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
    say(s, 3, "Conclusion and future work", """
        To conclude: we built an interactive 3D city with three incident types, dispatch along the street network,
        an ordered event history and exact reconstruction of any earlier moment, and it also runs on real map
        data. Every topic of the course outline is used in the code and marked there. Next steps would be more map
        formats, fire that spreads to neighbouring buildings, traffic-aware travel times and automatic dispatch
        suggestions. Thank you. We are happy to take questions, and each of us can answer for the part they
        presented.""")


def slide_coverage():
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    background(s, GEN / "bg_content.jpg")
    text(s, 0.62, 0.42, 9, 0.3, "APPENDIX  \u00B7  COURSE OUTLINE", size=11, color=CYAN, bold=True, font=MONO)
    text(s, 0.62, 0.7, 12.1, 0.75, "Where each CS-212 topic is in the code", size=28, bold=True)
    line(s, 0.66, 1.43, 12.7, 1.43, DEEP, 0.75)
    footer(s, SLIDE_NO[0])
    groups = cc.by_topic(TAGS)
    rows = [("Topic", "Slide", "Marked places (file:line)")]
    for t in cc.TOPICS:
        places = ", ".join(f"{g.rel.split('/')[-1]}:{g.target}" for g in groups[t.title][:4])
        more = len(groups[t.title]) - 4
        rows.append((t.title, str(CONCEPT_SLIDE[t.title]), places + (f" (+{more})" if more > 0 else "")))
    row_h = 0.235
    shape = s.shapes.add_table(len(rows), 3, Inches(0.62), Inches(1.55), Inches(12.08), Inches(row_h * len(rows)))
    tbl = shape.table
    tbl.columns[0].width = Inches(3.5)
    tbl.columns[1].width = Inches(0.7)
    tbl.columns[2].width = Inches(7.88)
    tbl_pr = shape._element.graphic.graphicData.tbl.tblPr
    for attr in ("bandRow", "firstRow"):
        tbl_pr.set(attr, "0")
    for r, row in enumerate(rows):
        tbl.rows[r].height = Inches(row_h)
        for c, val in enumerate(row):
            cell = tbl.cell(r, c)
            cell.fill.solid()
            cell.fill.fore_color.rgb = DEEP if r == 0 else (PANEL if r % 2 else NAVY)
            cell.margin_left = cell.margin_right = Inches(0.08)
            cell.margin_top = cell.margin_bottom = Inches(0.01)
            cell.vertical_anchor = MSO_ANCHOR.MIDDLE
            p = cell.text_frame.paragraphs[0]
            p.text = ""
            run = p.add_run()
            run.text = val
            run.font.size = Pt(9)
            run.font.name = MONO if c == 2 and r else FONT
            run.font.bold = r == 0 or c == 0
            run.font.color.rgb = CYAN if r == 0 else (MIST if c == 0 else SOFT)
    say(s, 3, "Appendix: concept index", """
        Backup slide for questions: every course outline topic with the slide that presents it and the first
        marked places in the code. The complete list with links is docs/COURSE_CONCEPTS.md.""")


# --- concept slides -------------------------------------------------------------
# An excerpt is (topic, "file#key", count, before): the tag of `topic` in a file
# whose path contains `file`, whose note or tagged line contains `key`.

def pick(topic, spec):
    file_part, _, key = spec.partition("#")
    for t in TAGS:
        if t.topic != topic or file_part not in t.rel:
            continue
        target_line = t.path.read_text(encoding="utf-8").splitlines()[t.target - 1]
        if not key or key in t.note or key in target_line:
            return t
    raise SystemExit(f"no [CS-212: {topic}] tag for '{spec}'")


def ex(topic, spec, count, before=0):
    tag = pick(topic, spec)
    start, code = cc.snippet(tag, count, before)
    return f"{tag.rel}:{start}", code


def oneliners(label, specs):
    """Single tagged lines from several files, each followed by its location."""
    out = []
    for topic, spec in specs:
        tag = pick(topic, spec)
        _, code = cc.snippet(tag, 1)
        out.append(f"{code.strip()}  // {tag.rel.split('/')[-1]}:{tag.target}")
    return label, "\n".join(out)


def concept_slides():
    P = "Procedural programming"
    concept_slide(P, [ex(P, "Shapes.h", 6), ex(P, "Building.cpp", 2, 2)], [
        "Shapes.h: plain functions on vectors of points (length, area, point in polygon, simplify)",
        "Geometry.h: distanceToSegment() for picking a road with the mouse",
        "Building::contains() is a member function that calls the procedural algorithm",
    ], "Algorithms without state stay simple functions; things with identity and changing state, such as a "
       "building that can burn, become objects.", 1, """
        The first outline topic is the review of procedural programming. Shapes.h, on the left, is written in
        procedural style: free functions that take vectors of points and return a number or a new vector, with no
        object state at all. Below it, Building::contains is a member function of an object, and it simply calls the
        procedural point-in-polygon function. So both styles are used side by side. Algorithms stay functions;
        things that have an identity and change over time, like a building that can catch fire, are objects with
        private state.""")

    P = "Pointers"
    concept_slide(P, [ex(P, "City.cpp", 2, 5), ex(P, "City.h#find", 1), ex(P, "City.h#dynamic_cast", 1),
                      ex(P, "City.h#unique_ptr", 1), ex(P, "EventLogger.h", 2, 1)], [
        "std::unique_ptr: the City owns every entity and frees it automatically",
        "find() returns a raw pointer that only observes, nullptr when the ID is unknown",
        "dynamic_cast<T*> inside findAs<T>() checks the real type",
        "std::shared_ptr<const Event>: the history and a replay share one immutable event",
    ], "Each pointer type says who owns the object, so the project has no manual delete.", 1, """
        Pointers are week one of the outline. The City keeps its entities in a vector of unique pointers, so the
        City owns them and they are freed when the City is destroyed. The copy constructor at the top clones each
        entity through its base-class pointer. find returns a raw pointer that only observes and is nullptr when
        the ID does not exist. findAs uses dynamic_cast to check the real type behind the base pointer. Log entries
        hold a shared pointer to a const event, so the history and a replay share the same event. Because the
        pointer type always states ownership, there is no manual delete anywhere in the code.""")

    P = "Classes and objects"
    concept_slide(P, [ex(P, "Geometry.h", 8), ex(P, "Building.h#ignite", 3), ex(P, "Building.h#private", 6, 1)], [
        "About 60 classes and structs: entities, events, engine, repository, map reader, controllers",
        "Point2D and SimTime are small value classes, copied like an int",
        "Building data is private; ignite(), extinguish() and applyDamage() are the only way to change it",
    ], "Because state can only change through member functions, every change can be checked and recorded.", 1, """
        Classes and objects, weeks two and three. Point2D is a small value class: private x and y, public
        constructors and accessors. A Building object keeps its type, outline, floors, condition and integrity
        private. The only way to change them is through member functions such as ignite, extinguish and
        applyDamage, which enforce the rules, for example that integrity never drops below zero. That
        encapsulation is what lets the engine check and record every change.""")

    P = "Constructors and destructors"
    concept_slide(P, [ex(P, "CityEntity.cpp#member initialiser", 7), ex(P, "CityEntity.cpp#destructor", 4),
                      ex(P, "GeoPackage.cpp", 5), ex(P, "GeoPackage.h", 2)], [
        "Member initialiser lists; the constructor rejects an empty ID by throwing",
        "Protected base constructors: a CityEntity can only exist as a derived object",
        "Virtual destructor and a static live-object counter, checked by the tests",
        "RAII: GeoPackage opens its database in the constructor and closes it in the destructor; copying is deleted",
    ], "The tests check that liveCount() returns to its start value: every object that was built was destroyed.",
        1, """
        Constructors and destructors. The CityEntity constructor uses a member initialiser list and throws if the
        ID is empty, so an invalid object can never exist. It also increments a static counter that the
        destructor decrements; the destructor is virtual, so deleting through a base pointer destroys the full
        derived object. Our tests check that the counter is back to its start value after a city goes out of
        scope. GeoPackage uses RAII: the constructor opens the database connection, the destructor closes it, and
        the copy constructor is deleted because two objects must not own the same connection. With that I hand
        over to [Student 2].""")

    P = "Composition"
    concept_slide(P, [ex(P, "City.h", 1, 4), ex(P, "SimulationEngine.h", 6), ex(P, "Investigation.h", 2),
                      ex(P, "Incident.h", 1)], [
        "City is composed of entities and incidents: they are created, copied and destroyed with it",
        "SimulationEngine is composed of the initial city, the current city, the EventLogger and the clock",
        "Association: Investigation holds references and owns nothing",
        "Aggregation by ID: an Incident lists its responders but does not own the vehicles",
    ], "Copying a City copies everything it is composed of, which is exactly what replay needs.", 2, """
        Thank you. I continue with composition, lab five. A City is composed of its entities and incidents:
        they are created with it, copied with it and destroyed with it. The SimulationEngine is composed of the
        initial city, the current city, the event logger and the clock. Investigation is different: it only holds
        references to the engine's data, which is an association, not ownership. And an incident lists its
        responders by ID, so it refers to vehicles without owning them. The UML diagram shows these as filled
        diamonds and plain arrows.""")

    P = "Objects as arguments and return values"
    concept_slide(P, [ex(P, "SimulationEngine.h", 1), ex(P, "Investigation.cpp", 10), ex(P, "RoadNetwork.h", 1)], [
        "newScenario(City initial): the whole city is passed by value and moved into the engine",
        "reconstructAt() builds a City and returns it by value",
        "route() takes two points by const reference and returns a Route (vector of points)",
        "Incident::fromJson() and City::fromJson() return new objects",
    ], "Returning a City by value keeps historical views independent: changing one can never touch the live city.",
        2, """
        Objects as arguments and return values, lab six. newScenario takes a whole City by value and moves it
        into the engine. On the left, reconstructAt copies the initial city, replays the events and returns the
        City object by value; the compiler moves it out, so it is cheap. route takes two points by const reference
        and returns a Route object. Because a reconstruction is a separate object, looking at the past can never
        change the live city.""")

    P = "const, this and static"
    concept_slide(P, [ex(P, "CityEntity.cpp", 8, 2), ex(P, "CityEntity.h#liveCount", 1),
                      ex(P, "SimTime.h", 1, 1), ex(P, "CityEntity.h#const QString", 3)], [
        "const member functions on every getter; const City& wherever a city is only read",
        "this: self-assignment check and return *this in assignment operators",
        "static data member s_liveCount and static liveCount()",
        "static const SimTime::ScenarioStart, static constexpr FormatVersion",
    ], "const lets the compiler prove that drawing or describing the city cannot change it.", 2, """
        Lab seven: const, this and static. The assignment operator uses this to check for self-assignment and
        returns star-this. liveCount is a static member function reading a static data member shared by all
        entities. ScenarioStart is a static constant: every new scenario starts at 08:00. And every getter is a
        const member function returning a const reference, so code that only reads the city, such as the
        interface or describe, gets a const City reference and the compiler stops it from changing anything.""")

    concept_pair(
        ("Arrays, strings and functions",
         [ex("Arrays, strings and functions", "Types.cpp#passed by reference", 9),
          ex("Arrays, strings and functions", "Event.cpp", 4)],
         ["Arrays of enum values passed by reference, size N deduced",
          "QString building with arg(); default argument severity = 2"]),
        ("Flow control and composite data types",
         [ex("Flow control and composite data types", "Event.cpp", 5),
          ex("Flow control and composite data types", "EventLogger.h", 4)],
         ["switch over enum class EventType creates the right event class",
          "structs as records: LogEntry, LayerInfo, Feature, ImportReport"]),
        2, """
        Weeks four to six together. On the left, parseEnum takes an array by reference, and the template deduces
        its size N, so one loop serves every enum. The severity texts are an array of C strings, and descriptions
        are built with QString arg. Functions use const references and default arguments, such as severity equals
        two. On the right, a switch over the scoped enum EventType decides which event class to create when a
        file is loaded, and LogEntry is a struct: a plain record of an event and its description.""")

    P = "Operator overloading"
    concept_slide(P, [ex(P, "SimTime.h", 11), ex(P, "Geometry.h", 3), ex(P, "City.h", 2)], [
        "SimTime: + += ++ (prefix and postfix) - == != < <=",
        "Point2D: + - * += == !=",
        "City::operator[]: lookup by ID that throws InvalidTargetError",
        "OrderedLog::operator[] with a range check",
    ], "Clock code reads like arithmetic: eta = now + minutes, while (t < end) ++t.", 2, """
        Operator overloading, lab eight. SimTime overloads plus, plus-equals, prefix and postfix increment, minus
        and the comparisons, so clock code reads like arithmetic: the arrival time is now plus travel minutes.
        Notice the prefix version returns a reference and the postfix version returns the old value. Point2D
        overloads vector arithmetic. The City subscript operator looks up an entity by ID and throws if it does not
        exist, unlike find, which returns nullptr.""")

    P = "Friend functions and friend classes"
    concept_slide(P, [ex(P, "Geometry.h#distance", 4), ex(P, "City.h", 3), ex(P, "SimulationEngine.h", 2, 2)], [
        "distance() and operator<< read Point2D's private coordinates",
        "friend swap() exchanges two cities' internals for copy-and-swap assignment",
        "friend class ScenarioRepository may call SimulationEngine::restore(); nobody else can",
    ], "The friend class keeps restore() out of the public interface: only loading a file may replace the history.",
        2, """
        Lab nine, friends. distance and the output operator are friend functions of Point2D, so they can read its
        private coordinates without public setters. City has a friend swap that exchanges the internals of two
        cities, used by the copy-and-swap assignment operator. And ScenarioRepository is a friend class of the
        engine: restore, which replaces the whole history, is private, so only loading a file can call it. That is
        friendship used to keep an interface smaller, not to break encapsulation.""")

    P = "Inheritance"
    concept_slide(P, [oneliners("class declarations (one line each)", [
        (P, "Building.h"), (P, "UtilityFacility.h"), (P, "models/Vehicle.h#class"), (P, "EmergencyVehicle.h#Vehicle ->"),
        (P, "IncidentEvents.h"), (P, "Exceptions.h")]), ex(P, "EmergencyVehicle.h#four levels", 9),
        ex(P, "models/Vehicle.h#protected", 1, 1)], [
        "Four levels: CityEntity \u2192 Vehicle \u2192 EmergencyVehicle \u2192 FireTruck",
        "CityEntity \u2192 Building \u2192 UtilityFacility; Event \u2192 IncidentEvent \u2192 FireEvent",
        "SimulationError \u2192 PersistenceError \u2192 GeoDataError",
        "final leaf classes; protected constructors in the bases",
    ], "Shared behaviour (movement, routing, JSON) is written once in Vehicle; each unit adds only what differs.",
        2, """
        Inheritance, weeks seven and eight. We have four hierarchies. Entities: CityEntity, then Building and
        UtilityFacility, and CityEntity, Vehicle, EmergencyVehicle and FireTruck, four levels deep. Events: Event,
        IncidentEvent, FireEvent. And exceptions. Movement along a route, timing and JSON are written once in
        Vehicle; FireTruck only adds its label, its speed, its marker and its role. Leaf classes are final, and
        base constructors are protected so a plain Vehicle cannot be created.""")

    P = "Polymorphism and abstract classes"
    concept_slide(P, [ex(P, "CityEntity.h", 6), ex(P, "Event.cpp", 3, 1), ex(P, "EmergencyVehicle.h", 1)], [
        "CityEntity, Vehicle, EmergencyVehicle, Event and IncidentEvent are abstract",
        "acceptsIncident(): a Building accepts fire, a Road accidents, a UtilityFacility failures",
        "roleFor(): FireTruck is primary for fire, Ambulance for accidents, RepairCrew for failures",
        "IncidentEvent::apply() is final (template method); applyEffect() is the virtual hook",
    ], "The engine never asks what type an entity is; it asks the object, so a new entity type needs no engine change.",
        2, """
        Polymorphism and abstract classes, week nine. CityEntity has pure virtual functions such as kind,
        typeLabel and clone, so it is abstract. When an incident is applied, the code calls acceptsIncident
        through a base-class reference, and each class answers for itself: buildings accept fires, roads
        accidents, utilities failures. Dispatch asks roleFor in the same way. IncidentEvent::apply is a template
        method: it is final and does the shared checks, then calls the virtual applyEffect for the part that
        differs. The engine never switches on the entity type.""")

    P = "Function overloading and overriding"
    concept_slide(P, [ex(P, "Types.h", 8), ex(P, "City.h", 1, 2), ex(P, "Investigation.h", 1, 1),
                      oneliners("overriding", [(P, "models/Vehicle.h"), (P, "EmergencyVehicle.h")])], [
        "toString(): eight overloads, the compiler picks one from the argument type",
        "City::find(id) and find(point); reconstructAt(index) and reconstructAt(time)",
        "Overriding: FireTruck, Ambulance and RepairCrew replace Vehicle::baseSpeed()",
        "override is written on every overriding function",
    ], "Overloading is chosen at compile time from the arguments; overriding is chosen at run time from the object.",
        2, """
        The course description also names function overloading, overriding and overload resolution. toString has
        eight overloads, one per enum, and the compiler resolves the call from the argument type at compile time.
        find works with an ID or a map position, and reconstructAt with an event index or a time. Overriding is
        the run-time counterpart: Vehicle has a virtual baseSpeed of 70, and each unit overrides it, the fire
        truck with 60. We write override on every overriding function so the compiler catches mistakes.""")

    P = "Templates and container classes"
    concept_slide(P, [ex(P, "OrderedLog.h", 6), ex(P, "City.h", 4), ex(P, "EventLogger.h", 1),
                      ex(P, "Types.cpp", 3)], [
        "OrderedLog<T>: our own append-only container class template",
        "City::findAs<T>() and all<T>(): member function templates",
        "parseEnum<Enum, N>() and WkbReader::read<T>(): function templates",
        "Standard containers: vector, QList, QStringList, std::optional",
    ], "OrderedLog has no erase or insert, so the event history cannot be reordered, which replay depends on.", 2, """
        Templates and container classes. OrderedLog is our own class template: an append-only container with
        bounds-checked access and no erase or insert, so the history cannot be reordered. EventLogger
        instantiates it with LogEntry. City has member function templates, findAs and all, which return typed
        pointers without exposing the storage. parseEnum and the binary reader are function templates. That
        completes my part; [Student 3] continues with exception handling.""")

    P = "Exception handling"
    concept_slide(P, [ex(P, "Exceptions.h", 4), ex(P, "SimulationEngine.cpp", 3, 2), ex(P, "SimulationController.cpp", 12)], [
        "SimulationError \u2192 InvalidTargetError, InvalidOperationError, PersistenceError \u2192 GeoDataError",
        "Rules throw: a fire on a road, dispatching a busy unit, resolving with no primary unit",
        "guarded() catches them and shows the message in the interface",
        "Loading translates replay errors into PersistenceError",
    ], "Applying events to a copy gives the strong guarantee: a rejected action leaves the city and history unchanged.",
        3, """
        Thank you. Exception handling, week thirteen. We have our own hierarchy derived from runtime_error. Rules
        throw when an action is not allowed, for example a fire on a road or dispatching a unit that is already
        busy. In the engine, every event is applied to a working copy of the city, and the copy replaces the live
        city only if nothing was thrown. That is the strong exception guarantee. The controller runs every user
        action inside guarded, catches the exception and shows its message, so the user sees why it was rejected
        and nothing is half-changed.""")

    P = "Event-driven programming"
    concept_slide(P, [ex(P, "SimulationEngine.h", 6), ex(P, "SimulationController.cpp#QTimer", 4),
                      ex(P, "CityScene.qml#mouse", 4)], [
        "SimulationEngine emits signals; the controller's slots refresh the list models",
        "Q_PROPERTY change notifications update the QML bindings",
        "QTimer: one tick per simulated minute, a second timer for smooth movement",
        "QML handlers: mouse click to select, drag to rotate, keys to pan and zoom",
    ], "Nothing polls: the program waits for an input or a timer and reacts to it.", 3, """
        Event-driven programming, weeks ten to twelve. The engine emits Qt signals such as cityChanged and
        eventRecorded, and the controller connects slots to them that refresh the interface. A QTimer fires
        once per simulated minute and advances the clock; a second timer moves vehicles smoothly between ticks.
        In QML, mouse and key handlers react to the user: a click without dragging selects the building, road or
        vehicle under the cursor. Nothing polls; the program reacts to events.""")

    P = "File handling"
    concept_slide(P, [ex(P, "ScenarioRepository.cpp#QSaveFile", 10), ex(P, "ScenarioRepository.cpp#QFile", 7)], [
        "A scenario file holds the initial city, every event and the clock, as readable JSON",
        "QSaveFile writes to a temporary file and renames it: a crash never leaves half a file",
        "Loading checks the application name and format version; format 1 files still load",
        "WkbReader decodes binary geometry: byte order, header, rings and lines",
    ], "Loading replays the saved events, so the saved history and the restored city cannot disagree.", 3, """
        File handling, also week thirteen. A scenario is saved as JSON with the initial city, every event and the
        clock. Saving uses QSaveFile, which writes to a temporary file and renames it at the end, so an error never
        leaves half a file behind. Loading opens the file with QFile, checks that it is a DEAD RECKONING file and a
        supported version, and then replays the events rather than trusting a stored state. We also read binary
        data: map geometry in Well-Known Binary format, in either byte order.""")

    P = "Multithreading"
    concept_slide(P, [ex(P, "ScenarioRepository.cpp", 1, 3), ex(P, "MapImportController.cpp#delivers", 2),
                      ex(P, "MapImportController.cpp#worker", 8)], [
        "saveAsync(): the JSON is built on the GUI thread, the file is written on a pool thread",
        "Map import: QtConcurrent::run on a worker, QFutureWatcher signals the GUI thread",
        "Exceptions are caught inside the worker and returned as a value",
        "QAtomicInt gives unique database connection names from any thread",
    ], "The window keeps drawing while a large map is imported, and no data is shared between threads.", 3, """
        Multithreading, week fourteen. Saving takes a snapshot of the scenario on the GUI thread and writes the
        file on a thread-pool thread with QtConcurrent run. Map import is heavier, so it runs entirely on a worker
        thread. A QFutureWatcher emits finished on the GUI thread, and only then is the new city installed. The
        worker catches exceptions itself and returns either an error text or a result. Database connections may
        only be used by the thread that created them, so the worker opens its own, with a unique name from an
        atomic counter.""")

    P = "Database handling"
    concept_slide(P, [ex(P, "GeoPackage.cpp#read-only", 3), ex(P, "GeoPackage.cpp#join", 5),
                      ex(P, "GeoPackage.cpp#GROUP BY", 4)], [
        "A GeoPackage is an SQLite database; Qt SQL opens it read-only with the QSQLITE driver",
        "Layers come from a join of gpkg_contents and gpkg_geometry_columns",
        "PRAGMA table_info lists the attribute fields",
        "Value counts with GROUP BY fill the role table in the import dialog; identifiers are quoted",
    ], "SQL does the counting and filtering, so the dialog can list thousands of features' values instantly.", 3, """
        Database handling, week fifteen and lab thirteen. A GeoPackage map file is an SQLite database, so we open
        it read-only through Qt SQL. The layer list comes from a join of two GeoPackage metadata tables. PRAGMA
        table_info gives the fields of each layer. For the import dialog we run a GROUP BY query that counts how
        often each value appears, for example how many features have amenity equals hospital. The limit is a bound
        parameter, and table and field names are quoted; a test checks that a malicious field name is rejected.""")

    concept_pair(
        ("Namespaces",
         [oneliners("namespace declarations", [("Namespaces", "City.h"), ("Namespaces", "FootprintGeometry.h"),
                                               ("Namespaces", "Types.cpp")])],
         ["dr for all project code, dr::ui for QML types",
          "Anonymous namespaces keep helpers private to one file"]),
        ("Advanced topics",
         [ex("Advanced topics", "City.h", 2), ex("Advanced topics", "SimulationEngine.h", 1),
          ex("Advanced topics", "MapImportController.cpp", 1), ex("Advanced topics", "Investigation.cpp", 2)],
         ["Move semantics, std::optional, std::variant, lambdas",
          "C++ classes registered with QML that generate 3D meshes"]),
        3, """
        The last two outline items. Namespaces: all our code is in namespace dr, the QML types in dr::ui, and
        helpers used by only one file are in anonymous namespaces. For the advanced topics in weeks sixteen and
        seventeen, City has move operations, the historical view is a std::optional city that exists only while
        it is shown, the import returns a std::variant holding either an error or a result, replay passes a lambda
        to a member function template, and our footprint and road meshes are C++ classes that QML uses as 3D
        geometry.""")


# =============================================================================
# Presentation script (Markdown + Word), written from the speaker notes
# =============================================================================
WPM = 130  # speaking rate used for the timing column


def seconds(words):
    return round(len(words.split()) / WPM * 60 / 5) * 5


def write_script_markdown(path):
    total = sum(seconds(w) for *_, w in SCRIPT)
    out = [
        "# DEAD RECKONING: presentation script",
        "",
        "Three speakers, one block of slides each. Slide numbers match `docs/DeadReckoning_Presentation.pptx`; "
        "the same text is in the speaker notes of each slide. Generated by `docs/presentation/build_presentation.py`.",
        "",
        f"Estimated speaking time at {WPM} words per minute: about {total // 60} min {total % 60:02d} s "
        "for the main slides, plus the live demonstration and questions.",
        "",
        "| Speaker | Slides | Part | Time |",
        "|---|---|---|---|",
    ]
    for sp in (1, 2, 3):
        mine = [e for e in SCRIPT if e[2] == sp and e[0] <= TOTAL_MAIN]
        t = sum(seconds(e[3]) for e in mine)
        part = {1: "Problem, design, outline topics 1-6", 2: "Outline topics 7-15",
                3: "Outline topics 16-22, testing, demo, conclusion"}[sp]
        out.append(f"| {SPEAKERS[sp]} | {mine[0][0]}-{mine[-1][0]} | {part} | {t // 60}:{t % 60:02d} |")
    out += ["", "Replace [Student 1], [Student 2] and [Student 3] with your names.", ""]
    current = None
    for n, title, sp, words in SCRIPT:
        if sp != current and n <= TOTAL_MAIN:
            out += [f"## {SPEAKERS[sp]}", ""]
            current = sp
        if n > TOTAL_MAIN:
            out += ["## Backup (questions only)", ""]
        out += [f"### Slide {n}: {title}  ({seconds(words)} s)", "", words, ""]
    path.write_text("\n".join(out), encoding="utf-8")


def write_script_docx(path):
    from docx import Document
    from docx.enum.text import WD_ALIGN_PARAGRAPH
    from docx.oxml import OxmlElement
    from docx.shared import Pt as DPt

    doc = Document()
    for st in ("Normal", "Title", "Heading 1", "Heading 2", "Heading 3"):
        style = doc.styles[st]
        style.font.name = "Times New Roman"
        style.font.color.rgb = None
        rpr = style.element.get_or_add_rPr()
        fonts = rpr.find(qn("w:rFonts"))
        if fonts is None:
            fonts = OxmlElement("w:rFonts")
            rpr.append(fonts)
        for a in ("w:ascii", "w:hAnsi", "w:cs", "w:eastAsia"):
            fonts.set(qn(a), "Times New Roman")
    doc.styles["Normal"].font.size = DPt(12)
    for st, size in (("Title", 20), ("Heading 1", 15), ("Heading 2", 13), ("Heading 3", 12)):
        doc.styles[st].font.size = DPt(size)
        doc.styles[st].font.bold = True
        doc.styles[st].font.color.rgb = None

    def black(p):
        for r in p.runs:
            r.font.color.rgb = None
        return p

    t = black(doc.add_paragraph("DEAD RECKONING: Presentation Script", style="Title"))
    t.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p = doc.add_paragraph("CS-212 Object-Oriented Programming, Complex Engineering Problem, BE-2025. "
                          "Submitted to Ms Alvina Anjum.")
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    total = sum(seconds(w) for n, _, _, w in SCRIPT if n <= TOTAL_MAIN)
    doc.add_paragraph(
        f"Three speakers present {TOTAL_MAIN} slides; slide {TOTAL_MAIN + 1} is a backup for questions. Slide numbers "
        "match DeadReckoning_Presentation.pptx, and the same text is stored in the speaker notes of every slide. "
        f"At {WPM} words per minute the main slides take about {total // 60} minutes {total % 60} seconds, "
        "plus the live demonstration and questions. Replace the placeholders with the team members' names.")

    rows = []
    for sp in (1, 2, 3):
        mine = [e for e in SCRIPT if e[2] == sp and e[0] <= TOTAL_MAIN]
        tm = sum(seconds(e[3]) for e in mine)
        rows.append((SPEAKERS[sp], f"{mine[0][0]} to {mine[-1][0]}",
                     ", ".join(e[1] for e in mine), f"{tm // 60}:{tm % 60:02d}"))
    table = doc.add_table(rows=1, cols=4)
    table.style = "Table Grid"
    for i, h in enumerate(("Speaker", "Slides", "Topics", "Time")):
        cell = table.rows[0].cells[i]
        cell.text = ""
        run = cell.paragraphs[0].add_run(h)
        run.bold = True
    for r in rows:
        cells = table.add_row().cells
        for i, v in enumerate(r):
            cells[i].text = v

    current = None
    for n, title, sp, words in SCRIPT:
        if n > TOTAL_MAIN and current != "backup":
            black(doc.add_heading("Backup slide (questions only)", level=1))
            current = "backup"
        elif sp != current and n <= TOTAL_MAIN:
            black(doc.add_heading(f"{SPEAKERS[sp]}", level=1))
            current = sp
        black(doc.add_heading(f"Slide {n}: {title} ({seconds(words)} s)", level=3))
        doc.add_paragraph(words)
    doc.save(path)


def main():
    GEN.mkdir(parents=True, exist_ok=True)
    make_content_background(GEN / "bg_content.jpg")
    make_section_background(GEN / "bg_section.jpg")
    make_cover(GEN / "cover.jpg")

    slide_cover()          # 1   [Student 1]
    slide_problem()        # 2
    slide_comparison()     # 3
    slide_solution()       # 4
    slide_architecture()   # 5
    slide_uml()            # 6
    slide_outline_map()    # 7
    concept_slides()       # 8-27 (Student 1: 8-11, Student 2: 12-21, Student 3: 22-27)
    slide_testing()        # 28  [Student 3]
    slide_demo()           # 29
    slide_custom_map()     # 30
    slide_challenges()     # 31
    slide_conclusion()     # 32
    slide_coverage()       # appendix
    assert SLIDE_NO[0] == TOTAL_MAIN + 1, SLIDE_NO[0]
    prs.save(OUT)
    write_script_markdown(ROOT / "docs" / "presentation" / "Presentation_Script.md")
    write_script_docx(ROOT / "docs" / "DeadReckoning_Presentation_Script.docx")
    print(f"wrote {OUT} ({len(prs.slides)} slides) and the presentation script")


if __name__ == "__main__":
    main()
