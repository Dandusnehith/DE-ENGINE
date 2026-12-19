#!/usr/bin/env python3
"""Regenerate the documentation website library for the full 23-template catalog.

Reads templates/catalog.json plus the three showcase entries, converts every
template cover to docs/library/<slug>.webp, writes docs/library/catalog.json
and rewrites the template card grid in docs/index.html.
"""
import json
import re
import urllib.parse
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
LIB = ROOT / "docs" / "library"

SHOWCASE = [
    ("Mosslight Post", "Woodland puzzle", "Push parcels onto stamps across 18 hand-crafted routes. Z to undo, H for hints.", "Arrows move   Z: undo   H: hint"),
    ("Vesper Run", "Sunset time trial", "Three courses. Steer, boost, collect energy and skim traffic for close-pass bonuses.", "Arrows steer, Space boost, S brake"),
    ("Orbit Warden", "Space shooter", "Nine sectors, three bosses, assisted aim and upgrade choices every sector.", "Arrows fly, Space pulse when charged"),
]


def slug(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")


def encode_url(path: Path) -> str:
    return urllib.parse.quote(str(path))


def build_entries() -> list:
    entries = []
    for item in json.loads((ROOT / "templates" / "catalog.json").read_text())["projects"]:
        entries.append({"name": item["name"], "genre": item["genre"],
                        "description": item["description"], "controls": item.get("controls", "")})
    for name, genre, description, controls in SHOWCASE:
        entries.append({"name": name, "genre": genre, "description": description,
                        "controls": controls, "added": "0.2.0"})
    entries.sort(key=lambda e: (e.get("added", "0.2.0") != "0.3.0", e["name"]))
    return entries


def card_html(entry: dict) -> str:
    url = urllib.parse.quote(entry["name"])
    return (
        "          <article>\n"
        "            <img src=\"library/%s.webp\" width=\"320\" height=\"180\" alt=\"%s cover\">\n"
        "            <h3>%s</h3>\n"
        "            <p class=\"genre\">%s</p>\n"
        "            <p>%s</p>\n"
        "            <a class=\"textlink\" href=\"https://github.com/Dandusnehith/DE-ENGINE/tree/main/templates/%s\">"
        "Open project <span aria-hidden=\"true\">→</span></a>\n"
        "          </article>"
        % (slug(entry["name"]), entry["name"], entry["name"], entry["genre"],
           entry["description"], url)
    )


def main() -> None:
    entries = build_entries()
    LIB.mkdir(exist_ok=True)
    projects = []
    for entry in entries:
        cover = ROOT / "templates" / entry["name"] / "Assets" / "cover.png"
        target = LIB / (slug(entry["name"]) + ".webp")
        with Image.open(cover) as img:
            img = img.convert("RGBA")
            img.save(target, "WEBP", quality=85)
        projects.append(entry)

    (LIB / "catalog.json").write_text(json.dumps({"format": 1, "projects": projects}, indent=2) + "\n")

    index_path = ROOT / "docs" / "index.html"
    index = index_path.read_text()
    start = index.index('<div class="cards">')
    end = index.index("</div>", start) + len("</div>")
    new_block = '<div class="cards">\n' + "\n".join(card_html(e) for e in projects) + "\n        </div>"
    index = index[:start] + new_block + index[end:]
    index_path.write_text(index)
    print("Wrote %d library covers and %d cards" % (len(projects), len(projects)))


if __name__ == "__main__":
    main()
