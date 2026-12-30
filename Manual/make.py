#!/usr/bin/env python3
"""Makes the manual from README.md, Video/Help/help.md and the chapters in this folder:
    python3 Manual/make.py <version> <folder>
writes Twinlane Manual.pdf (needs pandoc and xelatex) and Twinlane Manual.txt."""
import re, subprocess, sys, pathlib, tempfile
here = pathlib.Path(__file__).parent; root = here.parent; version = sys.argv[1]; out = pathlib.Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
sections = {}; order = []; name = None; code = False
for line in (root / "README.md").read_text("utf8").split("\n"):
    if line.startswith("```"): code = not code
    m = None if code else re.match(r"## (.+)", line)
    if m: name = m[1].strip(); sections[name] = []; order.append(name)
    elif name: sections[name].append(line)
parts = [
    ("The grid and the song", ["The window", "Step settings", "Keys", "Tracks and groups", "Track controls", "Lane clocks", "Note columns", "Audio past the end of a pattern", "Pattern text", "First minute", "Games"]),
    ("Sounds", ["Finding an instrument", "Changing an instrument", "Modular synth", "Drum rack", "Piano", "How long the song is", "SoundFonts and SFZ", "Two controllers at once", "Sample editor", "Slices", "Sample commands", "Piano roll", "Recording code as a sample", "Recording a sample", "Audio files", "Files", "Synth library", "VST plug-ins"]),
    ("Audio and recording", ["Recording", "The twinlane's time", "Editing audio in the twinlane", "Rendering a pattern", "Patchbay: a guitar synth with cables"]),
    ("Effects and mixing", ["Effects", "Note effects", "Arp and repeat", "Looper", "Limiter and Maximizer", "Side-chain", "Tune and Stereo", "LFO", "LFOs that switch, and move each other", "Mixer"]),
    ("Writing with help", ["Generate notes", "MIDI files", "Sheet music"]),
    ("Code", ["Blocks in four languages", "Code lane", "Writing code", "SuperCollider", "SuperCollider effects and instruments as code", "ChucK", "Csound", "Pure Data, and Portal", "Patterns: code that plays the instruments", "Text tracker"]),
    ("Pictures and other programs", ["Video", "@video", "Blender, Godot, Processing and ossia score", "Inside Reaper and other DAWs"]),
    ("Finishing, and looking after it", ["Exporting files", "Windows", "Updates", "Known limits"]),
]
left_out = {"Build on Windows", "Example songs", "Roadmap", "Code", "License"}
used = [s for _, p in parts for s in p]; missing = [s for s in order if s not in used and s not in left_out]; wrong = [s for s in used if s not in sections and s != "@video"]
nested = {"Synth library"}
if missing: print("Not in the manual:", missing)
if [w for w in wrong if w not in nested]: sys.exit("No such section: " + str(wrong))
titles = {"First minute": "The demos", "Code": "The code", "Windows": "Scopes and meters"}
def lower(lines, by):
    o = []; c = False
    for l in lines:
        if l.startswith("```"): c = not c
        o.append("#" * by + l if not c and re.match(r"#+ ", l) else l)
    return o
md = [(here / "start.md").read_text("utf8")]
for title, names in parts:
    md.append("# " + title + "\n")
    for n in names:
        if n in nested: continue
        if n == "@video": md.append("## The video editor, step by step\n\n" + "\n".join(lower((root / "Video/Help/help.md").read_text("utf8").split("\n"), 2))); continue
        body = list(sections[n])
        if n == "First minute": body = [l for l in body if not l.startswith("A new project holds")]; body = ["Pick one under File > Load a demo, then press Space:"] + body
        md.append("## " + titles.get(n, n) + "\n" + "\n".join(body))
md += [(here / "trouble.md").read_text("utf8"), (here / "words.md").read_text("utf8"), "# License\n\n" + "\n".join(sections["License"])]
text = "\n\n".join(md)
text = re.sub(r"\]\((?!http)[^)]*\)", "]", text).replace("‖", "|||")
text = re.sub(r"(?<!!)\[([^\]]+)\](?!\()", lambda m: m[0], text)
def widths(m): # columns as wide as what is in them, instead of all the same
    rows = [[c.strip() for c in re.split(r"(?<!\\\\)\|", r.strip().strip("|"))] for r in m[0].strip().split("\n")]; n = len(rows[0]); w = []
    for k in range(n): cells = [len(re.sub(r"[*`]", "", r[k])) for i, r in enumerate(rows) if i != 1 and k < len(r)]; w.append(min(max(cells), 60) if k else min(max(cells), 26))
    r = m[0].strip().split("\n"); r[1] = "|" + "|".join("-" * max(5, round(120 * x / sum(w))) for x in w) + "|"; return "\n".join(r) + "\n"
text = re.sub(r"(?m)^\|.*\|[ ]*\n\|[ :|-]+\|[ ]*\n(?:\|.*\|[ ]*(?:\n|\Z))+", widths, text)
with tempfile.TemporaryDirectory() as t:
    t = pathlib.Path(t); src = t / "manual.md"
    pics = {p.stem: p for p in sorted((here / "pictures").glob("*.png"))} if (here / "pictures").exists() else {}
    notes = dict(l.split("|") for l in (here / "pictures/where.txt").read_text("utf8").strip().split("\n")) if pics else {}
    book = text
    for stem, where in notes.items():
        head, caption = where.split(" :: "); assert head in book, head
        book = book.replace(head + "\n", head + "\n\n![" + caption + "](" + str(pics[stem].resolve()) + ")\n", 1)
    src.write_text(book, "utf8")
    front = pics.get("cover"); cover = t / "cover.tex"; cover.write_text("\\begin{titlepage}\\vspace*{6mm}{\\fontsize{40}{44}\\selectfont\\bfseries twin{\\color{link}|||}lane\\par}\\vspace{4mm}{\\Large\\color{link} Digital Artist Workstation\\par}\\vspace{4mm}{\\Large Manual\\par}\\vspace{2mm}{\\color{link}Version " + version + "\\par}\\vspace{12mm}" + ("\\includegraphics{" + str(front.resolve()) + "}" if front else "") + "\\vfill{\\small A tracker and DAW for Windows, with SuperCollider, ChucK, Csound and Pure Data inside. Free and open source.\\par}\\end{titlepage}\n", "utf8")
    subprocess.run(["pandoc", str(src), "-f", "markdown-implicit_figures+pipe_tables+lists_without_preceding_blankline-tex_math_dollars-yaml_metadata_block+hard_line_breaks-hard_line_breaks+autolink_bare_uris".replace("-implicit_figures", ""), "-o", str(out / "Twinlane Manual.pdf"), "--pdf-engine=xelatex", "--toc", "--toc-depth=2", "--top-level-division=chapter",
        "-H", str(here / "look.tex"), "-V", "documentclass=report", "-V", "classoption=openany", "-V", "geometry:a5paper,margin=16mm,top=18mm,bottom=18mm", "-V", "fontsize=10pt", "-V", "mainfont=DejaVu Sans", "-V", "mainfontoptions=Scale=0.86", "-V", "monofont=DejaVu Sans Mono", "-V", "monofontoptions=Scale=0.78",
        "-B", str(cover), "-V", "colorlinks=true", "-V", "linkcolor=ink", "-V", "urlcolor=link", "-V", "toccolor=ink", "--metadata", "pagetitle=Twinlane Manual"], check=True)
    plain = t / "plain.md"; plain.write_text(text, "utf8")
    body = subprocess.run(["pandoc", str(plain), "-f", "markdown-tex_math_dollars-yaml_metadata_block+lists_without_preceding_blankline", "-t", "plain", "--columns=78", "--toc", "--toc-depth=2", "-s", "--metadata", "title=TWINLANE MANUAL, version " + version], check=True, capture_output=True, text=True).stdout
    (out / "Twinlane Manual.txt").write_text(body.replace("\n", "\r\n"), "utf-8-sig", newline="")
