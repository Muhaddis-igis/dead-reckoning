"""Builds docs/DeadReckoning_Presentation.pptx (python-pptx).

Run from the repository root:  python docs/presentation/build_presentation.py
Visual direction: dark navy background, white / light-grey text, orange and
red accents for incidents (as agreed in the reference material).
"""
from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.util import Emu, Inches, Pt

ROOT = Path(__file__).resolve().parents[2]
SHOTS = ROOT / "docs" / "screenshots"
OUT = ROOT / "docs" / "DeadReckoning_Presentation.pptx"

NAVY = RGBColor(0x0B, 0x11, 0x20)
PANEL = RGBColor(0x11, 0x18, 0x27)
PANEL2 = RGBColor(0x16, 0x20, 0x33)
BORDER = RGBColor(0x24, 0x32, 0x4A)
WHITE = RGBColor(0xF1, 0xF5, 0xF9)
GREY = RGBColor(0x94, 0xA3, 0xB8)
ORANGE = RGBColor(0xFF, 0x8A, 0x3D)
RED = RGBColor(0xEF, 0x44, 0x44)
CYAN = RGBColor(0x38, 0xBD, 0xF8)
GREEN = RGBColor(0x22, 0xC5, 0x5E)
PURPLE = RGBColor(0xC0, 0x84, 0xFC)
FONT = "Segoe UI"
MONO = "Consolas"

prs = Presentation()
prs.slide_width = Inches(13.333)
prs.slide_height = Inches(7.5)
BLANK = prs.slide_layouts[6]
SLIDE_NO = [0]


def rect(slide, x, y, w, h, fill, line=None, shape=MSO_SHAPE.RECTANGLE):
    s = slide.shapes.add_shape(shape, Inches(x), Inches(y), Inches(w), Inches(h))
    s.fill.solid()
    s.fill.fore_color.rgb = fill
    if line is None:
        s.line.fill.background()
    else:
        s.line.color.rgb = line
        s.line.width = Pt(1)
    s.shadow.inherit = False
    return s


def text(slide, x, y, w, h, content, size=16, color=WHITE, bold=False, font=FONT,
         align=PP_ALIGN.LEFT, anchor=MSO_ANCHOR.TOP, spacing=1.1):
    """content: str, or list of paragraphs; a paragraph is str or list of
    (text, color, bold) runs."""
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    tf.margin_left = tf.margin_right = Inches(0.05)
    tf.margin_top = tf.margin_bottom = Inches(0.02)
    paras = content if isinstance(content, list) else [content]
    for i, para in enumerate(paras):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.alignment = align
        p.line_spacing = spacing
        runs = para if isinstance(para, list) else [(para, color, bold)]
        for run_text, run_color, run_bold in runs:
            r = p.add_run()
            r.text = run_text
            r.font.size = Pt(size)
            r.font.name = font
            r.font.bold = run_bold
            r.font.color.rgb = run_color
    return tb


def bullets(slide, x, y, w, h, items, size=16, color=WHITE, gap=6, marker=ORANGE):
    """items: list of str or (str, level)."""
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = tb.text_frame
    tf.word_wrap = True
    for i, it in enumerate(items):
        body, level = (it, 0) if isinstance(it, str) else it
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.space_after = Pt(gap)
        m = p.add_run()
        m.text = ("\u25A0  " if level == 0 else "      \u2013  ")
        m.font.size = Pt(size - 6 if level == 0 else size - 2)
        m.font.color.rgb = marker if level == 0 else GREY
        m.font.name = FONT
        r = p.add_run()
        r.text = body
        r.font.size = Pt(size if level == 0 else size - 2)
        r.font.color.rgb = color if level == 0 else GREY
        r.font.name = FONT
    return tb


def code(slide, x, y, w, h, src, size=12):
    box = rect(slide, x, y, w, h, RGBColor(0x0A, 0x0F, 0x1A), BORDER)
    box.text_frame.text = ""
    t = text(slide, x + 0.15, y + 0.1, w - 0.3, h - 0.2, src.strip("\n").split("\n"),
             size=size, color=RGBColor(0xCB, 0xD5, 0xE1), font=MONO, spacing=1.0)
    return t


def picture(slide, path, x, y, w=None, h=None):
    pic = slide.shapes.add_picture(str(path), Inches(x), Inches(y),
                                   Inches(w) if w else None, Inches(h) if h else None)
    pic.line.color.rgb = BORDER
    pic.line.width = Pt(1)
    return pic


def new_slide(title, kicker=None):
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    bg = s.background.fill
    bg.solid()
    bg.fore_color.rgb = NAVY
    rect(s, 0, 0, 0.12, 7.5, ORANGE)
    if kicker:
        text(s, 0.6, 0.35, 10, 0.35, kicker.upper(), size=12, color=ORANGE, bold=True)
    text(s, 0.6, 0.65, 12, 0.8, title, size=30, bold=True)
    rect(s, 0.6, 1.42, 1.2, 0.05, ORANGE)
    text(s, 0.6, 7.0, 8, 0.3, "DEAD RECKONING  \u00B7  CS-212 Object-Oriented Programming",
         size=10, color=GREY)
    text(s, 11.8, 7.0, 1.0, 0.3, f"{SLIDE_NO[0]:02d}", size=10, color=GREY, align=PP_ALIGN.RIGHT)
    return s


def card(slide, x, y, w, h, title, body, accent=ORANGE, size=13):
    rect(slide, x, y, w, h, PANEL, BORDER)
    rect(slide, x, y, w, 0.06, accent)
    text(slide, x + 0.2, y + 0.18, w - 0.4, 0.4, title, size=16, bold=True, color=accent)
    if isinstance(body, list):
        bullets(slide, x + 0.2, y + 0.65, w - 0.4, h - 0.75, body, size=size, gap=3, marker=accent)
    else:
        text(slide, x + 0.2, y + 0.65, w - 0.4, h - 0.75, body, size=size, color=GREY)


# --------------------------------------------------------------------------- 1
def slide_title():
    SLIDE_NO[0] += 1
    s = prs.slides.add_slide(BLANK)
    s.background.fill.solid()
    s.background.fill.fore_color.rgb = NAVY
    pic = s.shapes.add_picture(str(SHOTS / "04_multiple_incidents.png"), Inches(6.2), Inches(0),
                               height=Inches(7.5))
    # crop to the city canvas region and darken with an overlay
    pic.crop_left, pic.crop_right = 0.36, 0.265  # 37.5 % of width x 67 % of height = 7.13 x 7.5 in
    pic.crop_top, pic.crop_bottom = 0.03, 0.30
    pic.width = Inches(7.133)
    pic.height = Inches(7.5)
    shade = rect(s, 6.2, 0, 7.133, 7.5, NAVY)
    shade.fill.fore_color.rgb = NAVY
    from pptx.oxml.ns import qn
    sp = shade.fill._xPr.find(qn("a:solidFill"))
    clr = sp[0]
    alpha = clr.makeelement(qn("a:alpha"), {"val": "45000"})
    clr.append(alpha)
    rect(s, 0, 0, 0.12, 7.5, ORANGE)

    text(s, 0.7, 0.8, 6, 0.4, "NUST  \u00B7  INSTITUTE OF GEOGRAPHICAL INFORMATION SYSTEMS", size=12,
         color=ORANGE, bold=True)
    text(s, 0.7, 1.35, 5.4, 1.9, ["DEAD", "RECKONING"], size=52, bold=True, spacing=0.95)
    text(s, 0.7, 3.2, 5.2, 1.0, "An Object-Oriented Urban Incident Simulation and Reconstruction System",
         size=19, color=GREY)
    rect(s, 0.7, 4.25, 1.4, 0.06, ORANGE)
    text(s, 0.7, 4.5, 5.4, 1.6, [
        [("CS-212 Object-Oriented Programming", WHITE, True)],
        [("Complex Engineering Problem  \u00B7  BE-2025, 3rd Semester", GREY, False)],
        [("C++17  \u00B7  Qt 6 Widgets  \u00B7  CMake  \u00B7  JSON", GREY, False)],
    ], size=15)
    text(s, 0.7, 6.15, 5.6, 0.9, [
        [("Team: ", ORANGE, True), ("[Student 1]  \u00B7  [Student 2]  \u00B7  [Student 3]", WHITE, False)],
        [("Submitted to: ", ORANGE, True), ("Ms Alvina Anjum", WHITE, False)],
    ], size=13)


# --------------------------------------------------------------------------- 2
def slide_problem():
    s = new_slide("Problem and objectives", "Why this project")
    text(s, 0.6, 1.75, 5.9, 2.6, [
        "City incidents such as building fires, road accidents and utility failures change the state "
        "of many connected objects. A static map only shows the current condition, so it cannot "
        "answer the investigator's question: what did the city look like at 08:03?",
        "",
        "DEAD RECKONING models a small city as interacting objects, records every state change "
        "in order, and rebuilds any earlier moment by replaying that record.",
    ], size=16, color=GREY, spacing=1.2)
    card(s, 6.9, 1.75, 5.8, 4.9, "Objectives", [
        "Model buildings, roads and emergency units with meaningful class hierarchies",
        "Demonstrate abstraction, encapsulation, inheritance and polymorphism in working code",
        "Simulate three incident types with simple, deterministic rules",
        "Keep a chronological event history and reconstruct earlier states",
        "Save and load scenarios as readable JSON",
        "Use a three-layer architecture with a Qt desktop interface",
    ], size=15)


# --------------------------------------------------------------------------- 3
def slide_workflow():
    s = new_slide("What a user can do", "Core workflow")
    steps = [
        ("1", "View the city", "17 roads, 20 buildings (3 utilities) and 6 emergency units at fixed coordinates", CYAN),
        ("2", "Start an incident", "Fire on a building, accident on a road, failure at a utility", RED),
        ("3", "Dispatch units", "Fire trucks, ambulances and repair crews; ETA from distance and speed", ORANGE),
        ("4", "Resolve", "Allowed once a primary responder is on scene; units return to base", GREEN),
        ("5", "Investigate", "Pick any event in the timeline and rebuild the city at that moment", PURPLE),
    ]
    w, gap, y = 2.35, 0.13, 2.0
    for i, (n, t, d, c) in enumerate(steps):
        x = 0.6 + i * (w + gap)
        rect(s, x, y, w, 3.2, PANEL, BORDER)
        rect(s, x, y, w, 0.08, c)
        circle = rect(s, x + 0.25, y + 0.35, 0.7, 0.7, c, shape=MSO_SHAPE.OVAL)
        text(s, x + 0.25, y + 0.43, 0.7, 0.55, n, size=22, bold=True, color=NAVY, align=PP_ALIGN.CENTER)
        text(s, x + 0.2, y + 1.25, w - 0.4, 0.5, t, size=17, bold=True)
        text(s, x + 0.2, y + 1.75, w - 0.4, 1.4, d, size=13, color=GREY)
    text(s, 0.6, 5.6, 12, 1.0, [
        [("Every action becomes an ", GREY, False), ("Event", ORANGE, True),
         (" object. The engine applies it, the logger records it, and the GUI updates through Qt signals. "
          "Invalid requests throw exceptions and never reach the history.", GREY, False)],
    ], size=15)


# --------------------------------------------------------------------------- 4
def slide_interface():
    s = new_slide("Application interface", "Presentation layer")
    picture(s, SHOTS / "04_multiple_incidents.png", 0.6, 1.7, w=8.4)
    notes = [
        ("Left panel", "Incident type, severity, target check, open incidents, emergency units, dispatch and resolve", ORANGE),
        ("City canvas", "Custom QPainter view: click to select, hover tooltips, pulsing incident markers, routes", CYAN),
        ("Right panel", "Details of the selected building, road or unit, plus a city overview", GREEN),
        ("Bottom panel", "Clock, LIVE / HISTORICAL badge, chronological event table, reconstruction slider", PURPLE),
    ]
    y = 1.7
    for title, body, c in notes:
        rect(s, 9.3, y, 0.07, 1.05, c)
        text(s, 9.5, y - 0.02, 3.3, 0.4, title, size=15, bold=True, color=c)
        text(s, 9.5, y + 0.33, 3.3, 0.8, body, size=12, color=GREY)
        y += 1.25


def chip(slide, x, y, w, label, color=WHITE, fill=PANEL2):
    rect(slide, x, y, w, 0.42, fill, BORDER, shape=MSO_SHAPE.ROUNDED_RECTANGLE)
    text(slide, x, y + 0.06, w, 0.32, label, size=12, color=color, font=MONO, align=PP_ALIGN.CENTER)


def arrow_down(slide, x, y, h=0.35):
    a = slide.shapes.add_shape(MSO_SHAPE.DOWN_ARROW, Inches(x), Inches(y), Inches(0.35), Inches(h))
    a.fill.solid()
    a.fill.fore_color.rgb = ORANGE
    a.line.fill.background()


# --------------------------------------------------------------------------- 5
def slide_architecture():
    s = new_slide("Three-layer architecture", "System design")
    layers = [
        ("PRESENTATION", "src/ui  \u00B7  Qt Widgets", CYAN,
         ["MainWindow", "CityView", "IncidentPanel", "EntityInfoPanel", "EventHistoryPanel", "theme"]),
        ("BUSINESS LOGIC", "src/core  \u00B7  QtCore only, no widgets", ORANGE,
         ["SimulationEngine", "City", "CityEntity tree", "Event tree", "EventLogger", "Investigation"]),
        ("DATA", "src/data  \u00B7  JSON files", GREEN,
         ["ScenarioRepository", "QJsonDocument", "QSaveFile", "QtConcurrent", "*.json scenarios"]),
    ]
    y = 1.75
    for name, sub, c, items in layers:
        rect(s, 0.6, y, 12.1, 1.25, PANEL, BORDER)
        rect(s, 0.6, y, 0.08, 1.25, c)
        text(s, 0.85, y + 0.2, 2.6, 0.4, name, size=16, bold=True, color=c)
        text(s, 0.85, y + 0.62, 2.8, 0.5, sub, size=11, color=GREY)
        x = 3.8
        for it in items:
            w = 0.2 + 0.095 * len(it)
            chip(s, x, y + 0.42, w, it)
            x += w + 0.12
        y += 1.25
        if y < 5.4:
            arrow_down(s, 6.5, y + 0.02, 0.3)
            y += 0.37
    text(s, 0.6, 6.35, 12.1, 0.6, [
        [("GUI \u2192 engine: ", ORANGE, True), ("Qt signals request actions; ", GREY, False),
         ("engine \u2192 GUI: ", ORANGE, True), ("cityChanged, eventRecorded, viewModeChanged, clockChanged. ", GREY, False),
         ("Views hold a const reference to the engine, so they can read but never modify the simulation.", GREY, False)]
    ], size=13)


def node(slide, x, y, w, label, stereo=None, color=WHITE, accent=BORDER):
    h = 0.62 if stereo else 0.46
    rect(slide, x, y, w, h, PANEL2, accent)
    if stereo:
        text(slide, x, y + 0.03, w, 0.25, stereo, size=9, color=GREY, align=PP_ALIGN.CENTER)
        text(slide, x, y + 0.25, w, 0.32, label, size=12, bold=True, color=color, font=MONO, align=PP_ALIGN.CENTER)
    else:
        text(slide, x, y + 0.08, w, 0.32, label, size=12, bold=True, color=color, font=MONO, align=PP_ALIGN.CENTER)
    return (x + w / 2, y, y + h)


def link(slide, parent, child):
    """Straight connector from child top to parent bottom (inheritance)."""
    c = slide.shapes.add_connector(1, Inches(child[0]), Inches(child[1]), Inches(parent[0]), Inches(parent[2]))
    c.line.color.rgb = GREY
    c.line.width = Pt(1.25)
    ln = c.line._get_or_add_ln()
    from pptx.oxml.ns import qn
    tail = ln.makeelement(qn("a:tailEnd"), {"type": "triangle", "w": "med", "len": "med"})
    ln.append(tail)


# --------------------------------------------------------------------------- 6
def slide_hierarchy():
    s = new_slide("Class hierarchies", "Inheritance")
    text(s, 0.6, 1.65, 6, 0.35, "City entities", size=15, bold=True, color=ORANGE)
    root = node(s, 2.1, 2.05, 2.6, "CityEntity", "\u00ABabstract\u00BB", ORANGE, ORANGE)
    b = node(s, 0.6, 3.15, 1.8, "Building")
    r = node(s, 2.5, 3.15, 1.4, "Road")
    v = node(s, 4.1, 3.15, 1.9, "Vehicle", "\u00ABabstract\u00BB")
    for ch in (b, r, v):
        link(s, root, ch)
    u = node(s, 0.35, 4.25, 2.3, "UtilityFacility")
    link(s, b, u)
    ev = node(s, 3.75, 4.25, 2.6, "EmergencyVehicle", "\u00ABabstract\u00BB")
    link(s, v, ev)
    ft = node(s, 2.45, 5.4, 1.4, "FireTruck")
    am = node(s, 3.95, 5.4, 1.4, "Ambulance")
    rc = node(s, 5.45, 5.4, 1.4, "RepairCrew")
    for ch in (ft, am, rc):
        link(s, ev, ch)

    text(s, 7.2, 1.65, 6, 0.35, "Events", size=15, bold=True, color=ORANGE)
    e = node(s, 9.0, 2.05, 2.2, "Event", "\u00ABabstract\u00BB", ORANGE, ORANGE)
    ie = node(s, 7.0, 3.15, 2.1, "IncidentEvent", "\u00ABabstract\u00BB")
    d = node(s, 9.25, 3.15, 1.15, "Dispatch")
    a = node(s, 10.5, 3.15, 1.05, "Arrival")
    rs = node(s, 11.65, 3.15, 1.15, "Resolution")
    for ch in (ie, d, a, rs):
        link(s, e, ch)
    f = node(s, 6.7, 4.3, 1.0, "Fire")
    ac = node(s, 8.95, 4.3, 1.35, "Accident")
    inf = node(s, 6.95, 5.15, 2.6, "InfrastructureFailure")
    for ch in (f, ac, inf):
        link(s, ie, ch)
    text(s, 10.15, 5.5, 2.9, 1.45, [
        [("Composition: ", ORANGE, True), ("City owns entities and incidents; the engine owns the cities, log and clock.", GREY, False)],
        [("Association: ", ORANGE, True), ("Investigation and the views use references they do not own.", GREY, False)],
    ], size=11)


# --------------------------------------------------------------------------- 7
def slide_principles():
    s = new_slide("The four OOP principles in the code", "Object-oriented design")
    items = [
        ("Abstraction", CYAN,
         "CityEntity, Vehicle, EmergencyVehicle, Event and IncidentEvent are abstract. The engine works "
         "with the interface, not the concrete class.",
         "// CityEntity\nvirtual Condition\n  condition() const = 0;\n// Event\nvirtual void\n  apply(City&) const = 0;"),
        ("Encapsulation", GREEN,
         "All state is private. A Building can only change through ignite(), extinguish() and "
         "applyDamage(); the GUI only gets const references.",
         "private:\n  Condition m_condition;\n  int m_integrity = 100;"),
        ("Inheritance", ORANGE,
         "Three-level hierarchies: CityEntity \u2192 Building \u2192 UtilityFacility and "
         "CityEntity \u2192 Vehicle \u2192 EmergencyVehicle \u2192 FireTruck.",
         "class UtilityFacility\n  : public Building { ... };"),
        ("Polymorphism", RED,
         "Overridden acceptsIncident(), roleFor(), apply(), clone(), toJson() and resolveIncident() "
         "are called through base-class pointers.",
         "unique_ptr<Event> e =\n make_unique<FireEvent>\n   (...);\ne->apply(city);\n// virtual call"),
    ]
    w, h = 5.95, 2.45
    for i, (title, c, body, snippet) in enumerate(items):
        x = 0.6 + (i % 2) * (w + 0.2)
        y = 1.75 + (i // 2) * (h + 0.2)
        rect(s, x, y, w, h, PANEL, BORDER)
        rect(s, x, y, w, 0.06, c)
        text(s, x + 0.2, y + 0.18, w - 0.4, 0.4, title, size=17, bold=True, color=c)
        text(s, x + 0.2, y + 0.6, 2.85, h - 0.7, body, size=12, color=GREY)
        code(s, x + 3.15, y + 0.6, w - 3.35, h - 0.8, snippet, size=10)


# --------------------------------------------------------------------------- 8
def slide_polymorphism():
    s = new_slide("Polymorphism at work: one apply() for every incident", "Template method + virtual dispatch")
    code(s, 0.6, 1.75, 6.6, 4.9, '''
void IncidentEvent::apply(City& city) const   // final
{
    CityEntity& target = city[m_targetId];   // throws if unknown

    // each entity class decides what it accepts
    if (!target.acceptsIncident(type()))
        throw InvalidTargetError(...);
    if (city.openIncidentOn(m_targetId))
        throw InvalidOperationError(...);

    applyEffect(target);       // virtual hook
    city.addIncident(Incident(m_incidentId, type(),
                     m_targetId, m_severity, time()));
}

void FireEvent::applyEffect(CityEntity& t) const
{   requireKind<Building>(t, "building").ignite(severity()); }
''', size=11)
    card(s, 7.45, 1.75, 5.25, 2.35, "Entities decide validity", [
        "Building accepts Fire",
        "UtilityFacility adds InfrastructureFailure, then calls Building::acceptsIncident()",
        "Road accepts Accident only",
    ], accent=CYAN, size=12)
    card(s, 7.45, 4.3, 5.25, 2.35, "Units decide their role", [
        "FireTruck: Fire primary, Accident support",
        "Ambulance: Accident primary, Fire support",
        "RepairCrew: InfrastructureFailure primary",
        "Resolution requires a primary unit on scene",
    ], accent=ORANGE, size=12)


def table(slide, x, y, w, rows, col_w, size=11, header_color=ORANGE, row_h=0.36, mono_col=1):
    shape = slide.shapes.add_table(len(rows), len(rows[0]), Inches(x), Inches(y), Inches(w),
                                   Inches(row_h * len(rows)))
    tbl = shape.table
    for i, cw in enumerate(col_w):
        tbl.columns[i].width = Inches(cw)
    for r, row in enumerate(rows):
        tbl.rows[r].height = Inches(row_h)
        for c, val in enumerate(row):
            cell = tbl.cell(r, c)
            cell.fill.solid()
            cell.fill.fore_color.rgb = PANEL2 if r == 0 else (PANEL if r % 2 else NAVY)
            cell.margin_left = cell.margin_right = Inches(0.08)
            cell.margin_top = cell.margin_bottom = Inches(0.03)
            cell.vertical_anchor = MSO_ANCHOR.MIDDLE
            tf = cell.text_frame
            tf.word_wrap = True
            p = tf.paragraphs[0]
            p.text = ""
            run = p.add_run()
            run.text = val
            run.font.size = Pt(size)
            run.font.name = MONO if (c == mono_col and r > 0) else FONT
            run.font.bold = r == 0 or c == 0
            run.font.color.rgb = header_color if r == 0 else (WHITE if c == 0 else GREY)
    return tbl


# --------------------------------------------------------------------------- 9
COVERAGE = [
    ("Course outline topic", "Where it appears in DEAD RECKONING"),
    ("Pointers", "unique_ptr ownership, raw observer pointers from City::find(), this, dynamic_cast"),
    ("Classes and objects", "Building, Road, Incident, SimTime, Point2D ... 30+ classes in 3 layers"),
    ("Constructors and destructors", "protected base constructors, copy constructors, virtual ~CityEntity() with live counter"),
    ("Composition", "City owns entities and incidents; SimulationEngine owns City, EventLogger, clock"),
    ("Objects as arguments / returned", "newScenario(City), Investigation::reconstructAt() returns City by value"),
    ("const, this, static", "const getters and const City&, self-assignment check, static liveCount(), ScenarioStart"),
    ("Operator overloading", "SimTime ++ + += < == -, Point2D + - * ==, City::operator[]"),
    ("Friend functions and classes", "friend distance() and operator<<, friend swap(), friend class ScenarioRepository"),
    ("Inheritance", "CityEntity \u2192 Building \u2192 UtilityFacility; Event \u2192 IncidentEvent \u2192 FireEvent"),
    ("Polymorphism, abstract classes", "pure virtual interfaces, overrides, virtual clone() (virtual constructor)"),
    ("Function overloading", "toString(...) for 8 enums, City::find(id) / find(point), reconstructAt(index / time)"),
    ("Templates and containers", "OrderedLog<T>, City::findAs<T>(), all<T>(), parseEnum<>(), std::vector / optional"),
    ("Exception handling", "SimulationError \u2192 InvalidTarget / InvalidOperation / Persistence; strong guarantee"),
    ("Event-driven programming", "Qt signals and slots, mouse events, QTimer clock"),
    ("File handling", "JSON scenarios via QJsonDocument and QSaveFile (atomic write)"),
    ("Multithreading", "ScenarioRepository::saveAsync() writes on a QtConcurrent worker thread"),
    ("Namespaces", "dr, dr::ui, dr::ui::theme, anonymous namespaces for file-local helpers"),
    ("Database handling", "Not used by agreed scope: the JSON data layer stores scenarios instead"),
]


def slide_coverage():
    s = new_slide("Course outline coverage", "CS-212 topics used in the project")
    table(s, 0.6, 1.62, 12.1, COVERAGE, [3.3, 8.8], size=10, row_h=0.265)


# --------------------------------------------------------------------------- 10
def slide_rules():
    s = new_slide("Incident rules and lifecycle", "Business logic")
    rows = [
        ("Incident", "Valid target", "Effect on the city", "Primary unit"),
        ("Fire", "Any building not on fire", "On Fire, integrity -15 % per severity level", "Fire Truck"),
        ("Road accident", "A road without an accident", "Condition Accident, road blocked", "Ambulance"),
        ("Infrastructure failure", "A utility (PWR / H2O / TEL)", "Failed, service offline in its radius", "Repair Crew"),
    ]
    table(s, 0.6, 1.75, 12.1, rows, [2.6, 3.2, 4.3, 2.0], size=13, row_h=0.5, mono_col=None)
    stages = [("Initiated", RED), ("Dispatch", CYAN), ("Arrival", CYAN), ("Resolution", GREEN)]
    x = 0.6
    for i, (name, c) in enumerate(stages):
        shp = rect(s, x, 4.15, 2.75, 0.75, PANEL2, c, shape=MSO_SHAPE.CHEVRON if i else MSO_SHAPE.PENTAGON)
        text(s, x + 0.35, 4.32, 2.1, 0.45, name, size=15, bold=True, color=c, align=PP_ALIGN.CENTER)
        x += 3.05
    bullets(s, 0.6, 5.2, 12.1, 1.6, [
        "Arrival is recorded automatically when the clock reaches the ETA (distance \u00F7 unit speed, straight line, no routing)",
        "Resolution restores the target through the virtual resolveIncident(): fire \u2192 Fire Damaged, road reopened, utility back online",
        "Rules run on a copy of the city first, so a rejected action leaves the live state and the history unchanged",
    ], size=14, gap=5)


# --------------------------------------------------------------------------- 11
def slide_reconstruction():
    s = new_slide("Historical reconstruction by replay", "Investigation")
    picture(s, SHOTS / "05_historical_reconstruction.png", 5.3, 1.7, w=7.4)
    steps = [
        ("1", "Keep the initial city", "stored once when the scenario starts"),
        ("2", "Record events in order", "OrderedLog<LogEntry>, append-only"),
        ("3", "Pick a point in time", "slider, table row or double-click"),
        ("4", "Copy and replay", "City copy(initial); apply events 0..k"),
        ("5", "Show the result", "orange frame and HISTORICAL badge; Esc returns"),
    ]
    y = 1.75
    for n, t, d in steps:
        rect(s, 0.6, y, 0.5, 0.5, ORANGE, shape=MSO_SHAPE.OVAL)
        text(s, 0.6, y + 0.07, 0.5, 0.4, n, size=15, bold=True, color=NAVY, align=PP_ALIGN.CENTER)
        text(s, 1.25, y - 0.03, 3.9, 0.35, t, size=15, bold=True)
        text(s, 1.25, y + 0.3, 3.9, 0.35, d, size=11, color=GREY)
        y += 0.88
    text(s, 0.6, 6.25, 4.6, 0.6, "The log is only read during replay, so viewing the past cannot corrupt the history. "
         "The live clock keeps running in the background.", size=11, color=GREY)


# --------------------------------------------------------------------------- 12
def slide_persistence():
    s = new_slide("Data layer: JSON scenarios", "File handling and multithreading")
    code(s, 0.6, 1.75, 6.0, 4.9, '''
{
  "application": "DEAD RECKONING",
  "formatVersion": 1,
  "clock": 490,
  "initialCity": {
    "entities": [
      { "class": "Building", "id": "B-04",
        "name": "Northgate Market",
        "buildingType": "Commercial",
        "condition": "Normal", "integrity": 100 },
      { "class": "FireTruck", "id": "V-F1", ... }
    ]
  },
  "events": [
    { "seq": 1, "type": "Fire", "time": 480,
      "target": "B-04", "incident": "INC-001",
      "severity": 3 }, ...
  ],
  "currentState": { ... }
}''', size=10)
    card(s, 6.9, 1.75, 5.8, 2.3, "Save", [
        "Snapshot built on the GUI thread",
        "File written by QtConcurrent::run on a worker thread; QFutureWatcher reports back",
        "QSaveFile commits atomically: no half-written files",
    ], accent=GREEN, size=12)
    card(s, 6.9, 4.25, 5.8, 2.4, "Load", [
        "Polymorphic factories: CityEntity::fromJson(), Event::fromJson()",
        "Events are replayed on the initial city to rebuild the current state",
        "Any inconsistency throws PersistenceError and the engine keeps its old state",
    ], accent=CYAN, size=12)


# --------------------------------------------------------------------------- 13
def slide_testing():
    s = new_slide("Testing and error handling", "Verification")
    card(s, 0.6, 1.75, 6.0, 4.9, "dr_core_tests  (52 checks, all passing)", [
        "Value types: SimTime and Point2D operators",
        "City model: counts, hit-testing, deep copy, live-object counter back to zero",
        "Incident rules: valid and invalid targets, duplicate incidents rejected",
        "Response: wrong unit type, early resolution, busy unit, arrival, resolution",
        "Reconstruction: earlier state differs, history unchanged, actions blocked",
        "Persistence: async save, load, replay, corrupt file rejected",
        "Runs without the GUI (registered with CTest)",
    ], accent=GREEN, size=13)
    code(s, 6.9, 1.75, 5.8, 2.5, '''
class SimulationError : public std::runtime_error
class InvalidTargetError    : public SimulationError
class InvalidOperationError : public SimulationError
class PersistenceError      : public SimulationError
''', size=10)
    text(s, 6.9, 4.45, 5.8, 2.2, [
        "Rules throw, the GUI catches in one place (MainWindow::guarded) and shows the reason, e.g. "
        "\u201CA Repair Crew cannot respond to a fire\u201D.",
        "",
        "The interface also prevents most mistakes in advance: buttons stay disabled until the "
        "selected target or unit is valid.",
    ], size=13, color=GREY)


# --------------------------------------------------------------------------- 14
def slide_gallery():
    s = new_slide("Demonstration", "Implementation screenshots")
    big_w = 7.9
    picture(s, SHOTS / "06_latest_state.png", 0.6, 1.65, w=big_w)
    text(s, 0.6, 1.65 + big_w / 1.702 + 0.03, big_w, 0.3,
         "Latest state: accident and utility failure being handled, fire resolved", size=11, color=GREY)
    small = [("02_fire_incident.png", "Fire initiated on Northgate Market"),
             ("03_units_dispatched.png", "Engine 1 and Medic 1 en route")]
    w = 4.0
    h = w / 1.702
    for i, (f, cap) in enumerate(small):
        y = 1.65 + i * (h + 0.4)
        picture(s, SHOTS / f, 8.7, y, w=w)
        text(s, 8.7, y + h + 0.03, w, 0.3, cap, size=11, color=GREY)


# --------------------------------------------------------------------------- 15
def slide_challenges():
    s = new_slide("Challenges and solutions", "Reflection")
    rows = [
        ("Challenge", "Solution"),
        ("Rebuilding past states without corrupting the present",
         "Deep-copying City (virtual clone()) and replaying an append-only log"),
        ("Keeping GUI code free of simulation rules",
         "Panels emit requests; only SimulationEngine changes state; views get const references"),
        ("Rejected actions leaving partial changes",
         "Apply each event to a working copy, commit only on success (strong guarantee)"),
        ("Saving and loading many entity and event types",
         "Virtual toJson() plus static factory functions that rebuild the right subclass"),
        ("Vehicle movement must replay identically",
         "Arrivals are recorded as events; the view only interpolates positions for display"),
        ("Avoiding artificial inheritance",
         "Each level adds real behaviour: UtilityFacility adds failures, EmergencyVehicle adds roles"),
    ]
    table(s, 0.6, 1.75, 12.1, rows, [4.6, 7.5], size=14, row_h=0.68, mono_col=None)


# --------------------------------------------------------------------------- 16
def slide_conclusion():
    s = new_slide("Conclusion and future work", "Summary")
    card(s, 0.6, 1.75, 6.0, 4.9, "What we delivered", [
        "A working Qt 6 desktop simulator of a small city",
        "Three incident types, six emergency units, dispatch and resolution rules",
        "Chronological history with reconstruction of any earlier state",
        "JSON save and load with replay verification",
        "All four OOP principles used where they carry real behaviour",
    ], accent=GREEN, size=14)
    card(s, 6.9, 1.75, 5.8, 4.9, "Future work", [
        "Road-network routing so units follow streets and avoid blocked roads",
        "Simple spread rules (fire to neighbours, outages to buildings in radius)",
        "Editable city layouts loaded from file",
        "Playback mode that animates the timeline",
        "More unit types such as police and tow trucks",
    ], accent=CYAN, size=14)


# --------------------------------------------------------------------------- 17
def slide_thanks():
    s = new_slide("Thank you", "Questions and viva")
    text(s, 0.6, 2.2, 12, 1.0, "Questions?", size=48, bold=True)
    text(s, 0.6, 3.4, 12, 2.0, [
        [("Live demo: ", ORANGE, True), ("start a fire, dispatch a unit, resolve, then reconstruct an earlier state.", GREY, False)],
        [("Build: ", ORANGE, True), ("cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt6>  &&  cmake --build build", GREY, False)],
        [("Source: ", ORANGE, True), ("github.com/Muhaddis-igis/dead-reckoning", GREY, False)],
    ], size=16, spacing=1.5)


for build in (slide_title, slide_problem, slide_workflow, slide_interface, slide_architecture,
              slide_hierarchy, slide_principles, slide_polymorphism, slide_coverage, slide_rules,
              slide_reconstruction, slide_persistence, slide_testing, slide_gallery,
              slide_challenges, slide_conclusion, slide_thanks):
    build()

prs.save(OUT)
print(f"wrote {OUT} ({len(prs.slides)} slides)")
