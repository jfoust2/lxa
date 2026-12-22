"""Per-application manifest: what a program asked for and did not get.

An application's manifest (``app.json`` in its layer) keeps a ``missing``
list across runs.  After each run the list lxa reports (pylxa
``Lxa.missing()``, or the file ``LXA_MISSING_JSON`` names, schema
``lxa-missing/1``) is merged into it:

- a new item is added with ``status: "open"``;
- an item seen again gets its ``last_seen``, ``runs`` and ``count`` updated;
- every item records whether the last run asked for it (``seen_last_run``).
  An item that is not asked for any more is not marked resolved
  automatically: the run may not have reached the part of the program that
  asks.  The user (or a tool acting for them) sets ``resolved``;
- ``ignored`` and ``resolved`` decisions and ``note`` texts are kept.  A
  resolved item that is missing again is reopened.

Every other key of the manifest is kept as it is.

    python -m rdd.appmanifest merge APP.json RUN-MISSING.json
    python -m rdd.appmanifest show APP.json
    python -m rdd.appmanifest set APP.json NAME ignored|open|resolved [note]
"""
import datetime
import json
import os
import sys
import tempfile

SCHEMA = "lxa-app/1"
STATUSES = ("open", "ignored", "resolved")

# kinds whose number `a` is part of what is missing (a font size); for the
# others it is a detail (the library version asked for) kept as "wanted"
_SIZED = ("font", "font-size")


def _key(kind, name, a):
    """Items are the same thing when kind and name match - and the size,
    for fonts.  The kind "font-size" and "font" of one size are kept apart:
    one has no such font at all, the other lacks a size."""
    return (kind, name.lower(), a if kind in _SIZED else None)


def load(path):
    """The manifest at `path`, or a new one."""
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            m = json.load(f)
    else:
        m = {}
    m.setdefault("schema", SCHEMA)
    m.setdefault("missing", [])
    return m


def save(path, manifest):
    """Write atomically, so an interrupted run never leaves half a file."""
    d = os.path.dirname(os.path.abspath(path))
    os.makedirs(d, exist_ok=True)
    fd, tmp = tempfile.mkstemp(dir=d, prefix=".app-", suffix=".json")
    with os.fdopen(fd, "w", encoding="utf-8", newline="\n") as f:
        json.dump(manifest, f, indent=2, ensure_ascii=False)
        f.write("\n")
    os.replace(tmp, path)


def _run_items(run):
    """Normalise one run's records: pylxa Lxa.missing() dicts or the
    lxa-missing/1 file (whose kind is a word)."""
    kinds = {1: "library", 2: "library-version", 3: "library-refused", 4: "not-a-library",
             5: "device", 6: "device-unit", 7: "font", 8: "font-size", 9: "volume"}
    if isinstance(run, dict):
        run = run.get("missing", [])
    out = []
    for r in run:
        kind = r["kind"]
        if isinstance(kind, int):
            kind = kinds.get(kind, "?")
        out.append({"kind": kind, "name": r["name"], "a": r.get("a", 0), "b": r.get("b", 0),
                    "count": r.get("count", 1), "task": r.get("task", ""), "text": r.get("text", "")})
    return out


def merge(manifest, run, today=None):
    """Merge one run's missing records into `manifest` (in place); returns
    the list of items that are new or reopened."""
    today = today or datetime.date.today().isoformat()
    items = manifest.setdefault("missing", [])
    index = {_key(i["kind"], i["name"], i.get("wanted")): i for i in items}
    for i in items:
        i["seen_last_run"] = False
    news = []
    for r in _run_items(run):
        k = _key(r["kind"], r["name"], r["a"])
        item = index.get(k)
        if item is None:
            item = {"kind": r["kind"], "name": r["name"], "status": "open", "first_seen": today,
                    "runs": 0}
            items.append(item)
            index[k] = item
            news.append(item)
        elif item.get("status") == "resolved":
            item["status"] = "open"
            news.append(item)
        item["wanted"] = r["a"]
        if r["kind"] in ("library-version", "font-size", "device-unit"):
            item["found"] = r["b"]
        item["text"] = r["text"]
        item["asked_by"] = r["task"]
        item["count"] = r["count"]
        item["last_seen"] = today
        item["runs"] = item.get("runs", 0) + 1
        item["seen_last_run"] = True
    return news


def merge_file(manifest_path, run, today=None):
    """Load, merge and save; returns the new or reopened items."""
    m = load(manifest_path)
    news = merge(m, run, today)
    save(manifest_path, m)
    return news


def set_status(manifest, name, status, note=None):
    """Mark every item called `name` (case-insensitive) open, ignored or
    resolved; returns how many changed."""
    if status not in STATUSES:
        raise ValueError("status must be one of %s" % ", ".join(STATUSES))
    n = 0
    for i in manifest.get("missing", []):
        if i["name"].lower() == name.lower():
            i["status"] = status
            if note is not None:
                i["note"] = note
            n += 1
    return n


def describe(manifest):
    """Lines for a person: open items first, then ignored, then resolved."""
    order = {"open": 0, "ignored": 1, "resolved": 2}
    lines = []
    for i in sorted(manifest.get("missing", []), key=lambda i: (order.get(i.get("status"), 3), i["name"].lower())):
        seen = "" if i.get("seen_last_run") else "  (not asked for in the last run)"
        note = ("  - " + i["note"]) if i.get("note") else ""
        lines.append("%-8s %s%s%s" % (i.get("status", "?"), i.get("text") or i["name"], seen, note))
    return lines


def main(argv):
    if len(argv) >= 3 and argv[0] == "merge":
        with open(argv[2], encoding="utf-8") as f:
            run = json.load(f)
        news = merge_file(argv[1], run)
        for i in news:
            print("new: %s" % (i.get("text") or i["name"]))
        return 0
    if len(argv) == 2 and argv[0] == "show":
        for line in describe(load(argv[1])):
            print(line)
        return 0
    if len(argv) >= 4 and argv[0] == "set":
        m = load(argv[1])
        n = set_status(m, argv[2], argv[3], argv[4] if len(argv) > 4 else None)
        save(argv[1], m)
        print("%d item(s) changed" % n)
        return 0 if n else 1
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
