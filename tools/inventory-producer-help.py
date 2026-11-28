#!/usr/bin/env python3
"""Inventory a locally extracted DirectMusic Producer CHM without copying its body text."""

import argparse
import csv
from collections import defaultdict
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit
import posixpath


class Sitemap(HTMLParser):
    def __init__(self):
        super().__init__()
        self.parents = []
        self.last_name = ""
        self.item = None
        self.entries = []

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if tag == "ul":
            self.parents.append(self.last_name if self.parents else "")
        elif tag == "object" and attrs.get("type") == "text/sitemap":
            self.item = defaultdict(list)
        elif tag == "param" and self.item is not None:
            self.item[attrs.get("name", "").lower()].append(attrs.get("value", ""))

    def handle_endtag(self, tag):
        if tag == "object" and self.item is not None:
            self.last_name = next(iter(self.item["keyword"] or self.item["name"]), "")
            self.entries.append((tuple(filter(None, self.parents)), self.last_name, self.item))
            self.item = None
        elif tag == "ul" and self.parents:
            self.parents.pop()


class Article(HTMLParser):
    def __init__(self):
        super().__init__()
        self.reading_title = False
        self.title_parts = []
        self.links = []

    def handle_starttag(self, tag, attrs):
        if tag == "title":
            self.reading_title = True
        elif tag == "a" and (href := dict(attrs).get("href")):
            self.links.append(href)

    def handle_endtag(self, tag):
        if tag == "title":
            self.reading_title = False

    def handle_data(self, data):
        if self.reading_title:
            self.title_parts.append(data)


def read_html(path, parser):
    data = path.read_bytes()
    try:
        parser.feed(data.decode("utf-8-sig"))
    except UnicodeDecodeError:
        parser.feed(data.decode("windows-1252", errors="replace"))
    parser.close()
    return parser


def local_topic(href, current=""):
    href = href.replace("\\", "/")
    if href.lower().startswith(("mk:@msitstore:", "ms-its:")) and "::" in href:
        archive, href = href.split("::", 1)
        if not archive.lower().endswith("dmusprod.chm"):
            return None
        href = "/" + href.lstrip("/")
    parsed = urlsplit(href)
    if parsed.scheme or parsed.netloc or href.startswith(("#", "?")):
        return None
    path = unquote(parsed.path)
    if not path.lower().endswith((".htm", ".html")):
        return None
    return posixpath.normpath(posixpath.join(posixpath.dirname(current), path)).lstrip("/").lower()


def scan(root):
    contents = read_html(root / "DirectMusic_Producer.hhc", Sitemap())
    index = read_html(root / "DirectMusic_Producer.hhk", Sitemap())
    pages = {}
    incoming = defaultdict(set)
    for path in sorted(root.rglob("*")):
        if path.suffix.lower() not in (".htm", ".html"):
            continue
        source = path.relative_to(root).as_posix().lower()
        article = read_html(path, Article())
        pages[source] = " ".join("".join(article.title_parts).split())
        for href in article.links:
            if (target := local_topic(href, source)) and target != source:
                incoming[target].add(source)

    contents_paths = defaultdict(list)
    keywords = defaultdict(set)
    for number, (parents, name, item) in enumerate(contents.entries, start=1):
        for href in item["local"]:
            if target := local_topic(href):
                contents_paths[target].append((number, " / ".join((*parents, name))))
    for parents, name, item in index.entries:
        for href in item["local"]:
            if target := local_topic(href):
                keywords[target].add(" / ".join((*parents, name)))

    missing = (set(contents_paths) | set(keywords) | set(incoming)) - set(pages)
    counts = (
        f"{len(pages)} HTML pages, {len(contents.entries)} contents entries ({len(contents_paths)} targets), "
        f"{len(index.entries)} index entries ({len(keywords)} targets), "
        f"{len(incoming)} targets linked from articles, {len(missing)} unresolved destinations"
    )
    print(counts)
    for path in sorted(missing):
        print(f"Unresolved: {path}")
    return pages, contents_paths, keywords, incoming


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("extracted_chm", type=Path)
    parser.add_argument("inventory", type=Path)
    args = parser.parse_args()
    pages, contents, keywords, incoming = scan(args.extracted_chm)
    previous = {}
    if args.inventory.exists():
        with args.inventory.open(encoding="utf-8", newline="") as stream:
            previous = {row["source"]: row for row in csv.DictReader(stream, delimiter="\t")}
        if stale := previous.keys() - pages.keys():
            parser.error(f"the input no longer contains {len(stale)} existing inventory rows")

    with args.inventory.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(("source", "title", "contents_order", "contents_path", "index_terms",
                         "incoming_links", "article", "coverage", "verification"))
        for source, title in pages.items():
            old = previous.get(source, {})
            writer.writerow((source, title, ", ".join(str(n) for n, _ in contents[source]),
                             " | ".join(path for _, path in contents[source]),
                             " | ".join(sorted(keywords[source])), len(incoming[source]),
                             old.get("article", ""), old.get("coverage", "pending"),
                             old.get("verification") or "pending"))


if __name__ == "__main__":
    main()
