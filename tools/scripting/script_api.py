#!/usr/bin/env python3
"""The enemy scripts' Lua API, generated from config/script_api.json (decision 0023).

    script_api.py generate   write src/features/scripting/script_api_generated.h,
                             docs/modding/enemy-api.md and docs/modding/ship-api.md
    script_api.py check      fail when either is stale or the table is inconsistent

The table names every entry of the retail test table (lbl_802DFB10) and target table
(lbl_802DFC28) with the Lua call that stands for it, and every test and play of the
ship-battle rules (ship_ai_evaluate_rule). The converter, the runtime binding
and the path checker read the generated header, so they cannot disagree about a name.
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / "config" / "script_api.json"
HEADER = ROOT / "src" / "features" / "scripting" / "script_api_generated.h"
REFERENCE = ROOT / "docs" / "modding" / "enemy-api.md"
SHIP_REFERENCE = ROOT / "docs" / "modding" / "ship-api.md"
SHIP_TESTS = 10
SHIP_OBJECTS = ["", "self", "party", "battle"]
SHIP_CALL = re.compile(r"^(?:(self|party|battle)\.)?([a-z_][a-z0-9_]*)\((value|kind|)\)$")
SHIP_PLAY = re.compile(r"^([a-z_]+)\((unit|spell|)\)$")

TEST_COUNT = 70
PICKER_COUNT = 25
OBJECTS = ["", "self", "battle", "party", "enemies", "target"]
CALL = re.compile(r"^(?:(self|battle|party|enemies|target)\.)?([a-z_][a-z0-9_]*)\(([^()]*)\)$")


class TableError(Exception):
    pass


def parse_argument(text: str, where: str):
    """('none', 0, 1), ('int', n, 1) or ('fraction', a, b)."""
    text = text.strip()
    if text == "":
        return ("none", 0, 1)
    if re.fullmatch(r"\d+/\d+", text):
        a, b = text.split("/")
        return ("fraction", int(a), int(b))
    if re.fullmatch(r"0x[0-9A-Fa-f]+|\d+", text):
        return ("int", int(text, 0), 1)
    raise TableError(f"{where}: cannot read the argument {text!r}")


def parse_call(lua: str, where: str):
    match = CALL.match(lua)
    if not match:
        raise TableError(f"{where}: {lua!r} is not a call of the form object.name(argument)")
    obj = match.group(1) or ""
    kind, value, denominator = parse_argument(match.group(3), where)
    return obj, match.group(2), kind, value, denominator


def load():
    data = json.loads(TABLE.read_text())
    tests = data["tests"]
    pickers = data["pickers"]
    if [t["index"] for t in tests] != list(range(TEST_COUNT)):
        raise TableError(f"tests must list indices 0 to {TEST_COUNT - 1} in order")
    if [p["index"] for p in pickers] != list(range(-1, PICKER_COUNT)):
        raise TableError(f"pickers must list indices -1 to {PICKER_COUNT - 1} in order")
    for section, entries in (("tests", tests), ("pickers", pickers)):
        by_index = {e["index"]: e for e in entries}
        seen = {}
        for e in entries:
            where = f"{section}[{e['index']}]"
            e["parsed"] = parse_call(e["lua"], where)
            if section == "pickers" and e["parsed"][0] != "target":
                raise TableError(f"{where}: a picker is a target.name() call")
            if section == "tests" and e["parsed"][0] == "target":
                raise TableError(f"{where}: a test cannot be a target call")
            if not e.get("what"):
                raise TableError(f"{where}: says nothing about what it does (what)")
            if "same_as" in e:
                other = by_index.get(e["same_as"])
                if other is None or "same_as" in other or other["lua"] != e["lua"]:
                    raise TableError(f"{where}: same_as must name an entry with the same Lua call")
                continue
            key = e["parsed"]
            if key in seen:
                raise TableError(f"{where}: {e['lua']} also names {section}[{seen[key]}]; mark one same_as the other")
            seen[key] = e["index"]
            # An old name kept working after a rename (decision 0022): the call scripts
            # written with it still make, and the converter writes the new one.
            e["parsed_aliases"] = []
            for alias in e.get("aliases", []):
                if section != "tests":
                    raise TableError(f"{where}: only tests take aliases")
                parsed = parse_call(alias, where)
                if parsed in seen:
                    raise TableError(f"{where}: alias {alias} also names {section}[{seen[parsed]}]")
                seen[parsed] = e["index"]
                e["parsed_aliases"].append((alias, parsed))
            if e["index"] >= 0 and not re.fullmatch(r"0x8[0-9A-F]{7}", e.get("address", "")):
                raise TableError(f"{where}: needs the function's retail address")
    ship = data["ship_tests"]
    if [t["test"] for t in ship] != list(range(SHIP_TESTS)):
        raise TableError(f"ship_tests must list tests 0 to {SHIP_TESTS - 1} in order")
    seen = set()
    for t in ship:
        where = f"ship_tests[{t['test']}]"
        match = SHIP_CALL.match(t["lua"])
        if not match:
            raise TableError(f"{where}: {t['lua']!r} is not object.name(value), object.name(kind) or object.name()")
        if not t.get("what"):
            raise TableError(f"{where}: says nothing about what it does (what)")
        t["parsed"] = (match.group(1) or "", match.group(2), match.group(3))
        if t["parsed"][:2] in seen:
            raise TableError(f"{where}: {t['lua']} names another test too")
        seen.add(t["parsed"][:2])
    plays = data["ship_plays"]
    if [p["kind"] for p in plays] != [0, 1, 2, 3, -1]:
        raise TableError("ship_plays must list kinds 0, 1, 2, 3 and -1 (any other kind) in order")
    for p in plays:
        match = SHIP_PLAY.match(p["lua"])
        if not match or set(p["defaults"]) != {"unit", "skill", "lands_in"}:
            raise TableError(f"ship_plays kind {p['kind']}: needs name(unit|spell|) and defaults for unit, skill, lands_in")
        main = {"unit": "unit", "spell": "skill", "": None}[match.group(2)]
        if any((v is None) != (k == main) for k, v in p["defaults"].items()):
            raise TableError(f"ship_plays kind {p['kind']}: the field it takes first has no default, every other one has")
        p["parsed"] = (match.group(1), main)
    always = [t["index"] for t in tests if t.get("always")]
    if always != [30] or tests[30]["lua"] != "always()":
        raise TableError("test 30, and only it, is always(), which the converter drops")
    return data


def c_string(text: str) -> str:
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def header(data) -> str:
    kinds = {"none": "SKIES_API_ARG_NONE", "int": "SKIES_API_ARG_INT", "fraction": "SKIES_API_ARG_FRACTION"}
    objects = ["SKIES_API_GLOBAL", "SKIES_API_SELF", "SKIES_API_BATTLE", "SKIES_API_PARTY", "SKIES_API_ENEMIES",
               "SKIES_API_TARGET"]
    out = [
        "/* Generated by tools/scripting/script_api.py from config/script_api.json; do not edit. */",
        "/* The enemy scripts' Lua API (decision 0023): which retail table entry each call stands for. */",
        "",
        "#ifndef SKIES_SCRIPT_API_GENERATED_H",
        "#define SKIES_SCRIPT_API_GENERATED_H",
        "",
        "enum { " + ", ".join(objects) + " };",
        "enum { SKIES_API_ARG_NONE, SKIES_API_ARG_INT, SKIES_API_ARG_FRACTION };",
        "",
        "typedef struct SkiesApiEntry {",
        "    short index;          /* the retail table's index (-1: no picker) */",
        "    short canonical;      /* the entry the Lua call stands for (same_as, or index) */",
        "    unsigned char object; /* SKIES_API_GLOBAL .. SKIES_API_TARGET */",
        "    unsigned char arg_kind;",
        "    int arg;              /* the argument, or a fraction's numerator */",
        "    int denominator;      /* a fraction's denominator, else 1 */",
        "    const char *method;",
        "    const char *lua;      /* the call as the converter writes it */",
        "    const char *function; /* the port's name of the retail function, or 0 */",
        "} SkiesApiEntry;",
        "",
        f"#define SKIES_API_TEST_COUNT {TEST_COUNT}",
        f"#define SKIES_API_PICKER_COUNT {PICKER_COUNT}",
        "#define SKIES_API_TEST_ALWAYS 30",
        "",
    ]
    for name, entries in (("skies_api_tests", data["tests"]), ("skies_api_pickers", data["pickers"])):
        count = "SKIES_API_TEST_COUNT" if name == "skies_api_tests" else "SKIES_API_PICKER_COUNT + 1"
        out.append(f"static const SkiesApiEntry {name}[{count}] = {{")
        for e in entries:
            obj, method, kind, value, denominator = e["parsed"]
            canonical = e.get("same_as", e["index"])
            function = c_string(e["function"]) if e.get("function") else "0"
            out.append(f"    {{{e['index']}, {canonical}, {objects[OBJECTS.index(obj)]}, {kinds[kind]}, {value}, "
                       f"{denominator}, {c_string(method)}, {c_string(e['lua'])}, {function}}},")
        out.append("};")
        out.append("")
    aliases = [(e, alias, parsed) for e in data["tests"] for alias, parsed in e.get("parsed_aliases", [])]
    out.append("/* Old names of renamed tests, which still work (decision 0022); -1 ends the list. */")
    out.append(f"#define SKIES_API_TEST_ALIAS_COUNT {len(aliases)}")
    out.append(f"static const SkiesApiEntry skies_api_test_aliases[{len(aliases)} + 1] = {{")
    for e, alias, parsed in aliases:
        obj, method, kind, value, denominator = parsed
        out.append(f"    {{{e['index']}, {e['index']}, {objects[OBJECTS.index(obj)]}, {kinds[kind]}, {value}, "
                   f"{denominator}, {c_string(method)}, {c_string(alias)}, {c_string(e['function'])}}},")
    out.append("    {-1, -1, 0, 0, 0, 1, 0, 0, 0},")
    out.append("};")
    out.append("")
    out += [
        "/* The ship-battle rules (ship_ai_evaluate_rule): one call per test, and the plays. */",
        "enum { SKIES_SHIP_GLOBAL, SKIES_SHIP_SELF, SKIES_SHIP_PARTY, SKIES_SHIP_BATTLE };",
        "enum { SKIES_SHIP_ARG_NONE, SKIES_SHIP_ARG_VALUE, SKIES_SHIP_ARG_KIND };",
        "",
        "typedef struct SkiesShipTest {",
        "    short test;           /* the rule's test number */",
        "    unsigned char object; /* SKIES_SHIP_GLOBAL .. SKIES_SHIP_BATTLE */",
        "    unsigned char arg;    /* what the rule's value is to the call */",
        "    const char *method;",
        "    const char *lua;",
        "} SkiesShipTest;",
        "",
        "typedef struct SkiesShipPlay {",
        "    short kind;           /* -1: any other kind (no card) */",
        "    signed char first;    /* the field the constructor takes first: 1 unit, 2 skill, -1 none */",
        "    short unit, skill, lands_in; /* the defaults the converter leaves out */",
        "    const char *name;",
        "} SkiesShipPlay;",
        "",
        f"#define SKIES_SHIP_TEST_COUNT {SHIP_TESTS}",
        "#define SKIES_SHIP_PLAY_COUNT 5",
        "",
        "static const SkiesShipTest skies_ship_tests[SKIES_SHIP_TEST_COUNT] = {",
    ]
    ship_objects = ["SKIES_SHIP_GLOBAL", "SKIES_SHIP_SELF", "SKIES_SHIP_PARTY", "SKIES_SHIP_BATTLE"]
    ship_args = {"": "SKIES_SHIP_ARG_NONE", "value": "SKIES_SHIP_ARG_VALUE", "kind": "SKIES_SHIP_ARG_KIND"}
    for t in data["ship_tests"]:
        obj, method, arg = t["parsed"]
        out.append(f"    {{{t['test']}, {ship_objects[SHIP_OBJECTS.index(obj)]}, {ship_args[arg]}, {c_string(method)}, "
                   f"{c_string(t['lua'])}}},")
    out += ["};", "", "static const SkiesShipPlay skies_ship_plays[SKIES_SHIP_PLAY_COUNT] = {"]
    for p in data["ship_plays"]:
        name, main = p["parsed"]
        first = {"unit": 1, "skill": 2, None: -1}[main]
        d = {k: (0 if v is None else v) for k, v in p["defaults"].items()}
        out.append(f"    {{{p['kind']}, {first}, {d['unit']}, {d['skill']}, {d['lands_in']}, {c_string(name)}}},")
    out += ["};", ""]
    out.append("/* X(index, function) for every retail entry, to compare with the loaded tables. */")
    out.append("#define SKIES_API_TEST_FUNCTIONS(X) \\")
    out += [f"    X({t['index']}, {t['function']}) \\" for t in data["tests"]]
    out.append("")
    out.append("#define SKIES_API_PICKER_FUNCTIONS(X) \\")
    out += [f"    X({p['index']}, {p['function']}) \\" for p in data["pickers"] if p["index"] >= 0]
    out.append("")
    out.append("#endif")
    return "\n".join(out) + "\n"


def reference(data) -> str:
    out = [
        "# Enemy script API",
        "",
        "Generated by `tools/scripting/script_api.py` from `config/script_api.json`; do not edit.",
        "How the scripts are made, loaded and checked is in [enemy-scripts.md](../enemy-scripts.md).",
        "",
        "An enemy's `ai` function is called as `ai(self, battle, party, enemies)` once a round, when",
        "the battle asks it what to do. It returns one action. Each question below is a call of the",
        "game's own test function, so it asks what the disc's program would ask and draws the same",
        "random numbers. A question with an argument takes only the values listed; another value is",
        "an error. Names that end in a bit number or a field offset are the ones not traced yet;",
        "a renamed question keeps its old name working.",
        "",
        "## Actions",
        "",
        "| Lua | Command |",
        "| --- | --- |",
    ]
    notes = {550: "a weapon attack", 551: "guard", 552: "run"}
    for a in data["actions"]:
        command = a["command"]
        what = notes.get(command, "spell `spell` (`spells.<name>`), command 500 + spell" if command == "500 + spell"
                         else "enemy move `move` (`moves.<name>`), its command number")
        out.append(f"| `{a['lua']}` | {what} |")
    out += [
        "",
        "`target` is one of the pickers below; leaving it out means `target.self()`. A picker is",
        "applied after the decision, as the game applies it, so `target.random_party()` names a way",
        "to pick, not a party member.",
        "",
        "## Questions",
        "",
        "| Lua | Asks | Retail test |",
        "| --- | --- | --- |",
    ]
    for t in data["tests"]:
        if t.get("always"):
            lua = "(none)"
            what = t["what"] + "; the converter drops it into its jump"
        else:
            lua = f"`{t['lua']}`"
            what = t["what"]
        extra = f" (does what {t['same_as']} does)" if "same_as" in t else ""
        if t.get("aliases"):
            what += " (formerly " + ", ".join(f"`{a}`" for a in t["aliases"]) + ", which still works)"
        out.append(f"| {lua} | {what} | {t['index']}{extra}: `{t['function']}` |")
    out += [
        "",
        "## Pickers",
        "",
        "| Lua | Picks | Retail picker |",
        "| --- | --- | --- |",
    ]
    for p in data["pickers"]:
        retail = "none (-1)" if p["index"] < 0 else f"{p['index']}: `{p['function']}`"
        if "same_as" in p:
            retail += f" (does what {p['same_as']} does)"
        out.append(f"| `{p['lua']}` | {p['what']} | {retail} |")
    return "\n".join(out) + "\n"


def ship_reference(data) -> str:
    out = [
        "# Ship-battle script API",
        "",
        "Generated by `tools/scripting/script_api.py` from `config/script_api.json`; do not edit.",
        "How the scripts are made, loaded and checked is in [enemy-scripts.md](../enemy-scripts.md).",
        "",
        "A ship battle's route file (`field/r530a.tec` for Vigoro's Draco) becomes `ships/r530a.lua`:",
        "",
        "```lua",
        "ship_ai {",
        "  source = { program = 0x... },  -- the fingerprint of the disc file's rules",
        "  turns = {",
        "    { cannon(3), cannon(2), guard(), cannon(1) },  -- turn 1, rounds 1 to 4",
        "    ...",
        "  },",
        "}",
        "```",
        "",
        "Each round is a play, a `function(self, party, battle)` that returns one, or",
        "`rule(test, value, pass, fail)`, the disc's rule as it is (for a test the API has no",
        "words for). The enemy ship plays the round's entry when the battle asks it for that",
        "round's card. A turn or round the file leaves out is decided by the disc's rules.",
        "",
        "## Plays",
        "",
        "| Lua | Kind | Play | Left out when |",
        "| --- | --- | --- | --- |",
    ]
    for p in data["ship_plays"]:
        name, main = p["parsed"]
        kind = "any other" if p["kind"] == -1 else str(p["kind"])
        defaults = ", ".join(f"`{k} = {v}`" for k, v in p["defaults"].items() if v is not None)
        if p["kind"] == -1:
            defaults = "`kind = -1`, " + defaults
        out.append(f"| `{p['lua']}` | {kind} | {p['what']} | {defaults} |")
    out += [
        "",
        "A play takes a table of the fields that differ from those defaults as its last argument:",
        "`cannon(2, { lands_in = 2 })` fires unit 2's shot to land two rounds on, and",
        "`nothing({ kind = 4 })` is a kind-4 play, which makes no card.",
        "",
        "## Questions",
        "",
        "A question is a call of the game's own rule test (`ship_ai_evaluate_rule`), so it reads",
        "what the disc's rule reads and draws the same random numbers. `kind` is one of",
        "`plays.cannon`, `plays.magic`, `plays.focus` and `plays.guard`.",
        "",
        "| Lua | Asks | Rule test |",
        "| --- | --- | --- |",
        "| (none) | Always: the round's play is written bare | -1 |",
    ]
    for t in data["ship_tests"]:
        out.append(f"| `{t['lua']}` | {t['what']} | {t['test']} |")
    return "\n".join(out) + "\n"


def outputs(data):
    return {HEADER: header(data), REFERENCE: reference(data), SHIP_REFERENCE: ship_reference(data)}


def main(argv) -> int:
    if len(argv) != 2 or argv[1] not in ("generate", "check"):
        print(__doc__)
        return 2
    try:
        data = load()
    except (TableError, KeyError, ValueError) as error:
        print(f"script_api: config/script_api.json: {error}")
        return 1
    stale = []
    for path, text in outputs(data).items():
        if argv[1] == "generate":
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        elif not path.exists() or path.read_text() != text:
            stale.append(path.relative_to(ROOT))
    if stale:
        print("script_api: stale, run `python3 tools/scripting/script_api.py generate`: " +
              ", ".join(str(p) for p in stale))
        return 1
    print(f"script_api: {TEST_COUNT} tests, {PICKER_COUNT} pickers, {SHIP_TESTS} ship tests" +
          (" written" if argv[1] == "generate" else " current"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
