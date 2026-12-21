"""CS-212 course outline topics and the places in the code that show them.

Source files mark examples with a comment of the form

    // [CS-212: Operator overloading] SimTime arithmetic and comparison

placed on the line directly above the example. This module lists the topics
in course-outline order, finds every tag, and cuts code snippets from the real
files, so the presentation, the reports and docs/COURSE_CONCEPTS.md always
show code that exists.

Run directly to regenerate docs/COURSE_CONCEPTS.md:

    python tools/cs212_concepts.py
"""
import re
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCAN_DIRS = ("src", "qml", "tests")
TAG_RE = re.compile(r"^\s*//\s*\[CS-212:\s*([^\]]+)\]\s*(.*)$")


@dataclass(frozen=True)
class Topic:
    title: str     # exact text used in the tags
    outline: str   # where it is in the course outline
    summary: str   # one line: how the project uses it


# Order and wording follow the CS-212 course outline (weekly theory topics,
# numbered lab topics and the course description).
TOPICS = [
    Topic("Procedural programming", "Lab 1: Review of procedural programming · CLO 1",
          "Geometry algorithms are plain functions on plain data; the simulation itself is objects "
          "that keep their own state. Both styles side by side show what OOP adds."),
    Topic("Pointers", "Week 1 · Lab 2",
          "unique_ptr owns entities and events, shared_ptr shares immutable log entries, raw pointers "
          "observe without owning, dynamic_cast checks the real type behind a base pointer."),
    Topic("Classes and objects", "Weeks 2-3 · Lab 3",
          "Every city feature is an object with private state and public operations; value classes "
          "such as Point2D and SimTime are small, copyable objects."),
    Topic("Arrays, strings and functions", "Week 4",
          "Arrays of enum values and strings, arrays passed by reference with the size deduced, QString "
          "text building, default arguments and const reference parameters."),
    Topic("Flow control and composite data types", "Weeks 5-6",
          "switch over scoped enums, loops with early exit, and structs as plain records."),
    Topic("Constructors and destructors", "Lab 4 · course description (object construction and destruction)",
          "Validating constructors, protected base constructors, deep-copy constructors, a virtual "
          "destructor with a live-object counter and an RAII database connection."),
    Topic("Composition", "Lab 5",
          "A City is composed of its entities and incidents; the SimulationEngine is composed of cities, "
          "the event log and the clock; Investigation only refers to them (association)."),
    Topic("Objects as arguments and return values", "Lab 6",
          "Whole City objects are passed by value into a new scenario and returned by value from a "
          "reconstruction; routes are returned as vectors of points."),
    Topic("const, this and static", "Lab 7 · course description (static class members)",
          "const member functions and const references everywhere state must not change, `this` in "
          "self-assignment checks, static members for shared values."),
    Topic("Operator overloading", "Lab 8",
          "The clock, points and containers use operators the way built-in types do: t + 5, ++t, a < b, "
          "p1 + p2, city[\"B-03\"]."),
    Topic("Friend functions and friend classes", "Lab 9",
          "distance(), operator<< and swap() are friends of the classes whose private data they need; "
          "ScenarioRepository is a friend class of SimulationEngine."),
    Topic("Inheritance", "Weeks 7-8 · Lab 10",
          "Multilevel hierarchies for entities, vehicles, events and exceptions, with protected "
          "constructors so only derived classes create base parts."),
    Topic("Polymorphism and abstract classes", "Week 9 · Lab 11",
          "Pure virtual interfaces; rules call acceptsIncident(), roleFor(), apply() and clone() through "
          "base-class pointers and references; IncidentEvent::apply() is a template method."),
    Topic("Function overloading and overriding", "Course description (overloading, overriding, overload resolution)",
          "One name, several parameter lists (toString, find, reconstructAt); derived classes override "
          "virtual functions such as baseSpeed()."),
    Topic("Templates and container classes", "Course description (template classes, container classes)",
          "OrderedLog<T> is the project's own container class template; member function templates give "
          "typed access to the city; function templates parse enums and binary values."),
    Topic("Exception handling", "Week 13 · Lab 12 · course description",
          "A SimulationError hierarchy; rules throw, the controller catches and shows the message, and "
          "every change is applied to a copy first so a rejected action changes nothing."),
    Topic("Event-driven programming", "Weeks 10-12 · Lab 12 (event handling)",
          "Qt signals and slots connect the engine to the interface, a QTimer drives the clock, and QML "
          "handlers react to mouse and keyboard input."),
    Topic("File handling", "Week 13",
          "Scenarios are read with QFile and written atomically with QSaveFile as JSON; map geometry is "
          "decoded from a binary format."),
    Topic("Multithreading", "Week 14",
          "Saving and map import run on worker threads with QtConcurrent::run; QFutureWatcher hands the "
          "result back to the GUI thread; database connections are per thread."),
    Topic("Database handling", "Week 15 · Lab 13",
          "GeoPackage map files are SQLite databases read through Qt SQL: metadata tables, PRAGMA, "
          "prepared statements and GROUP BY statistics."),
    Topic("Namespaces", "Course description (namespaces)",
          "All code is in namespace dr, QML types in dr::ui, and file-local helpers in anonymous namespaces."),
    Topic("Advanced topics", "Weeks 16-17",
          "Move semantics, std::optional and std::variant, lambdas, and C++ classes registered as QML "
          "types that generate 3D meshes."),
]
TITLES = {t.title for t in TOPICS}


@dataclass
class Tag:
    topic: str
    note: str
    path: Path     # absolute
    line: int      # 1-based line of the tag comment
    target: int    # 1-based line of the first code line after the tag(s)

    @property
    def rel(self):
        return self.path.relative_to(ROOT).as_posix()


def _source_files():
    for d in SCAN_DIRS:
        for p in sorted((ROOT / d).rglob("*")):
            if p.suffix in (".h", ".cpp", ".qml") and p.is_file():
                yield p


def scan():
    """All tags in the code, in topic order, then file order."""
    tags = []
    for p in _source_files():
        lines = p.read_text(encoding="utf-8").splitlines()
        for i, text in enumerate(lines):
            m = TAG_RE.match(text)
            if not m:
                continue
            topic = m.group(1).strip()
            if topic not in TITLES:
                raise SystemExit(f"{p}:{i + 1}: unknown CS-212 topic '{topic}'")
            j = i + 1
            while j < len(lines) and TAG_RE.match(lines[j]):
                j += 1
            tags.append(Tag(topic, m.group(2).strip(), p, i + 1, j + 1))
    order = {t.title: k for k, t in enumerate(TOPICS)}
    tags.sort(key=lambda t: (order[t.topic], t.rel, t.line))
    return tags


def by_topic(tags=None):
    tags = scan() if tags is None else tags
    out = {t.title: [] for t in TOPICS}
    for t in tags:
        out[t.topic].append(t)
    return out


def find(topic, file_part, tags=None):
    """The first tag of `topic` in a file whose path contains `file_part`."""
    for t in (scan() if tags is None else tags):
        if t.topic == topic and file_part in t.rel:
            return t
    raise SystemExit(f"no [CS-212: {topic}] tag in a file matching '{file_part}'")


def snippet(tag, count, before=0):
    """`before` code lines above and `count` code lines from the tagged line,
    tag comments removed, common indentation stripped.
    Returns (first_line_number, text)."""
    lines = tag.path.read_text(encoding="utf-8").splitlines()
    head = []
    k = tag.line - 2
    while k >= 0 and len(head) < before:
        if not TAG_RE.match(lines[k]):
            head.insert(0, (k + 1, lines[k].rstrip()))
        k -= 1
    body = [s for _, s in head]
    first = head[0][0] if head else tag.target
    k = tag.target - 1
    taken = 0
    while k < len(lines) and taken < count:
        if not TAG_RE.match(lines[k]):
            body.append(lines[k].rstrip())
            taken += 1
        k += 1
    while body and not body[-1].strip():
        body.pop()
    indent = min((len(s) - len(s.lstrip()) for s in body if s.strip()), default=0)
    return first, "\n".join(s[indent:] for s in body)


def write_index(path=ROOT / "docs" / "COURSE_CONCEPTS.md"):
    groups = by_topic()
    total = sum(len(v) for v in groups.values())
    out = [
        "# CS-212 course outline concepts in DEAD RECKONING",
        "",
        "Generated by `tools/cs212_concepts.py` from the `// [CS-212: <topic>]` comments in the source. "
        "Each comment sits directly above the code it refers to, so you can also find them with "
        "`grep -rn \"CS-212:\" src qml`.",
        "",
        f"{len(TOPICS)} topics, {total} marked places.",
        "",
        "| # | Topic | Course outline | Marked places |",
        "|---|---|---|---|",
    ]
    for k, t in enumerate(TOPICS, 1):
        anchor = re.sub(r"[^a-z0-9 -]", "", t.title.lower()).replace(" ", "-")
        out.append(f"| {k} | [{t.title}](#{anchor}) | {t.outline} | {len(groups[t.title])} |")
    for t in TOPICS:
        out += ["", f"## {t.title}", "", f"*Course outline: {t.outline}*", "", t.summary, ""]
        for tag in groups[t.title]:
            out.append(f"- [`{tag.rel}:{tag.target}`](../{tag.rel}#L{tag.target}) {tag.note}")
        if groups[t.title]:
            first = groups[t.title][0]
            start, code = snippet(first, 12)
            lang = "qml" if first.path.suffix == ".qml" else "cpp"
            out += ["", f"`{first.rel}`, from line {start}:", "", f"```{lang}", code, "```"]
    path.write_text("\n".join(out) + "\n", encoding="utf-8")
    return total


if __name__ == "__main__":
    missing = [t.title for t, v in zip(TOPICS, by_topic().values()) if not v]
    if missing:
        sys.exit("topics without a tag: " + ", ".join(missing))
    n = write_index()
    print(f"wrote docs/COURSE_CONCEPTS.md ({len(TOPICS)} topics, {n} tags)")
