#!/usr/bin/env python3
"""Give a freshly consolidated source one set of declarations (decision 0021, step 2).

    python3 tools/port/consolidate.py src/engine/graphics/draw_command.c 0x801CED24 0x801D0B48
    python3 tools/port/unify.py src/engine/graphics/draw_command.c

After consolidate.py each function still has the types, externs and prototypes its own
file had, and where they disagree the source does not compile. This does the mechanical
part of settling them, without changing what any function compiles to:

- struct and union types with the same body become one type under the first name; a
  second type with the same name and another body is renamed `<Name>_<address>`;
- each data symbol and outside function is declared once, each function of the source
  is declared once from its definition, all above the first function;
- a function whose old declaration of a callee disagrees with the one kept (other
  parameter types than pointers for pointers, or another count) keeps calling it as it
  did, through a cast, and a function whose view of a data symbol disagrees reads it
  through a cast: both are listed, to be settled by hand in a commit of their own;
- static helpers with one name and one body are kept once; with other bodies the later
  ones are renamed `<name>_<address>`.

`--rename Old=New` renames a type everywhere (the first name a body had is seldom the
best). The report says what still needs a person. Prove the result with
tools/port/samecode.py (`--asm`), which also notices a header's inline function that
lost its `FP_CONTRACT` state when its include moved to the top.
"""

from __future__ import annotations

import argparse
import re
import sys
from collections import Counter, OrderedDict
from pathlib import Path

import names

MARKER_RE = re.compile(r"^(/\* --- 0x([0-9A-F]{8})\b.*--- \*/)$", re.MULTILINE)
SCALARS = {"f32": "float", "f64": "double", "u32": "unsigned int", "s32": "int", "u16": "unsigned short",
           "s16": "short", "u8": "unsigned char", "s8": "signed char", "unsigned": "unsigned int",
           "signed int": "int", "signed short": "short"}
KEYWORDS = {"int", "float", "char", "short", "long", "double", "void", "unsigned", "signed", "const",
            "struct", "union", "enum", "volatile"}
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.DOTALL)
# A retail data symbol in a source: lbl_<address>, or the name config/names.json gives it.
DATA = names.data_pattern()


def squash(text: str) -> str:
    return " ".join(COMMENT_RE.sub(" ", text).split())


def split_commas(text: str) -> list[str]:
    parts, depth, current = [], 0, ""
    for char in text:
        if char in "([{":
            depth += 1
        elif char in ")]}":
            depth -= 1
        if char == "," and depth == 0:
            parts.append(current.strip())
            current = ""
        else:
            current += char
    if current.strip():
        parts.append(current.strip())
    return parts


def param_type(param: str) -> str:
    """A parameter's type without its name."""
    param = squash(param)
    if param in ("void", "..."):
        return param
    if "(*" in param:
        return re.sub(r"\(\*\s*\w*\)", "(*)", param)
    array = param.endswith("]")
    if array:
        param = param[:param.index("[")].strip()
    tokens = param.replace("*", " * ").split()
    if (len(tokens) > 1 and re.fullmatch(r"[A-Za-z_]\w*", tokens[-1]) and tokens[-1] not in KEYWORDS
            and tokens[-2] not in ("struct", "union", "enum")
            and not (len(tokens) == 2 and tokens[0] in ("const", "volatile"))):
        tokens = tokens[:-1]
    result = " ".join(tokens).replace(" *", " *").replace("* *", "**")
    return result + " *" if array else result


def normal_type(text: str) -> str:
    """A type as the machine sees it: every pointer alike, scalar aliases resolved."""
    text = squash(text).replace("const ", "").replace("volatile ", "")
    if "*" in text or "(" in text:
        return "pointer"
    text = SCALARS.get(text, text)
    # a 32-bit argument is passed the same way signed or unsigned (a narrower one is
    # widened by its own sign either way); samecode checks the rest
    return "int" if text == "unsigned int" else text


def signature(result: str, params: str) -> tuple:
    types = tuple(normal_type(param_type(p)) for p in split_commas(params))
    # a result's sign is the caller's business: it widens the result to index with it,
    # or converts it to a float, by the sign it declared
    kept = squash(result).replace("const ", "").replace("volatile ", "")
    kept = "pointer" if "*" in kept or "(" in kept else SCALARS.get(kept, kept)
    return (kept, () if types == ("void",) else types)


def same_call(use: tuple, kept: tuple) -> bool:
    """Whether a function that declared the callee as `use` can call it as `kept`. One
    that ignores a result can; one that reads the result of a callee kept as void (a
    tail call in retail) cannot."""
    return use[1] == kept[1] and (use[0] == kept[0] or use[0] == "void")


class Section:
    def __init__(self, address: str, marker: str, text: str):
        self.address, self.marker, self.text = address, marker, text
        self.renames: dict[str, str] = {}
        self.externs: list[tuple[str, str]] = []  # (symbol, declaration text without `extern`)
        self.asserts: list[str] = []
        self.macros: "OrderedDict[str, str]" = OrderedDict()

    def rename(self, text: str) -> str:
        for old, new in self.renames.items():
            text = re.sub(r"\b%s\b" % re.escape(old), new, text)
        return text


def is_definition(lines: list[str], i: int) -> bool:
    """Whether the statement that starts at line i reaches a `{` before its `;` (a
    function definition, or an initialised table), when it does not open one itself."""
    if "{" in lines[i] or lines[i].startswith("#") or re.match(r"(typedef|struct|union|enum)\b[^;(]*$", lines[i]):
        return False  # (a record whose brace is on the next line is not a definition either)
    for line in lines[i:]:
        line = COMMENT_RE.sub("", line)
        semicolon, brace = line.find(";"), line.find("{")
        if brace >= 0 and (semicolon < 0 or brace < semicolon):
            return True
        if semicolon >= 0:
            return False
    return False


def take_macros(text: str) -> tuple[str, "OrderedDict[str, str]"]:
    """The text without its #define blocks, and the blocks by macro name."""
    kept, macros, lines, i = [], OrderedDict(), text.split("\n"), 0
    while i < len(lines):
        match = re.match(r"#define\s+(\w+)", lines[i])
        if not match:
            kept.append(lines[i])
            i += 1
            continue
        block = [lines[i]]
        while block[-1].rstrip().endswith("\\") and i + 1 < len(lines):
            i += 1
            block.append(lines[i])
        i += 1
        macros[match.group(1)] = "\n".join(block)
    return "\n".join(kept), macros


def take_statements(section: Section, start_re: re.Pattern, whole: bool = False) -> list[str]:
    """Remove and return the column-0 statements that begin with start_re, each up to
    the `;` that closes it."""
    lines = section.text.split("\n")
    kept, taken, i = [], [], 0
    while i < len(lines):
        if start_re.match(lines[i]) and (whole or not is_definition(lines, i)):
            statement, depth = [], 0
            while i < len(lines):
                line = COMMENT_RE.sub("", lines[i])
                statement.append(lines[i])
                depth += line.count("{") + line.count("(") - line.count("}") - line.count(")")
                i += 1
                if depth <= 0 and line.rstrip().endswith(";"):
                    break
            taken.append("\n".join(statement))
        else:
            kept.append(lines[i])
            i += 1
    section.text = "\n".join(kept)
    return taken


def declared_symbols(declaration: str) -> list[tuple[str, str]]:
    """(symbol, one-symbol declaration) for each declarator of an extern statement."""
    body = squash(declaration).rstrip(";").strip()
    if "{" in body:  # a record laid out in the declaration itself (`extern struct { ... } lbl_X;`)
        match = re.search(r"\}\s*\**\s*(\w+)\s*(?:\[[^\]]*\]\s*)*$", body)
        return [(match.group(1), body)]
    if "(" not in body and "," in body:
        first, *others = split_commas(body)
        match = re.match(r"^(.*?)([\*\s]*\b\w+(?:\[[^\]]*\])*)$", first)
        base = match.group(1).strip()
        return [declared_symbols(f"{base} {d.strip()};")[0] for d in [match.group(2)] + others]
    pieces = split_commas(body)
    if "(" in body and len(pieces) > 1:
        # `extern int f(int), g(char *), *h(void);`: several prototypes behind one type
        match = re.match(r"^(.*?)([\*\s]*\b\w+\s*\(.*\))$", pieces[0], re.DOTALL)
        if match and not match.group(1).rstrip().endswith("("):
            base = match.group(1).strip()
            return [declared_symbols(f"{base} {d.strip()};")[0] for d in [match.group(2)] + pieces[1:]]
    match = re.search(r"\b(%s|fn_[0-9A-F]{8})\b" % DATA, body) or re.search(r"\(\s*\*+\s*(\w+)\s*\)", body)
    if not match:
        match = re.search(r"(\w+)\s*\(", body) or re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", body)
    return [(match.group(1), body)]


def function_parts(symbol: str, declaration: str):
    match = re.match(r"^(.*?)\b%s\s*\((.*)\)$" % re.escape(symbol), declaration, re.DOTALL)
    return (match.group(1).strip(), match.group(2)) if match else None


def short_scalars(text: str) -> str:
    """`unsigned short` and `u16` spelled one way."""
    for long, short in (("unsigned int", "u32"), ("signed int", "s32"), ("unsigned short", "u16"),
                        ("signed short", "s16"), ("unsigned char", "u8"), ("signed char", "s8")):
        text = re.sub(r"\b%s\b" % long, short, text)
    return text


def one_member_each(body: str) -> str:
    """`f32 x, y, z;` as `f32 x; f32 y; f32 z;`, so two spellings of a record compare equal."""
    def expand(match: re.Match) -> str:
        return " ".join(f"{match.group(1)} {name.strip()};" for name in match.group(2).split(","))
    return re.sub(r"([A-Za-z_][\w ]*?) ((?:\*?\w+(?:\[\w*\])*\s*,\s*)+\*?\w+(?:\[\w*\])*);", expand, body)


def data_normal(symbol: str, declaration: str) -> str:
    text = short_scalars(re.sub(r"\[[^\]]*\]", "[]", declaration.replace("const ", "").replace("volatile ", "")))
    aliases = {"int": "s32", "short": "s16", "unsigned": "u32", "float": "f32", "double": "f64"}
    return " ".join(aliases.get(t, t) for t in text.replace("*", " * ").split())


def field_off_call(text: str, symbol: str) -> bool:
    """Whether the text reads a field straight off a call of symbol: `f(...)->field`,
    `f(...)[i].field`."""
    for match in re.finditer(r"\b%s\s*\(" % re.escape(symbol), text):
        depth, i = 1, match.end()
        while i < len(text) and depth:
            depth += {"(": 1, ")": -1}.get(text[i], 0)
            i += 1
        if re.match(r"\s*(->|\[)", text[i:i + 8]):
            return True
    return False


def static_data_re(symbol: str):
    """A function's static definition of a data symbol: a scalar, record or array, or a
    table of function pointers (`static void (*lbl_X[16])(void) = {`)."""
    return re.compile(r"static\b[^;=(){}]*?(?:\b(?P<name>%s)\b(?:\s*\[[^\]]*\])*\s*|\(\s*\*\s*(?P<table>%s)\b(?:\s*\[[^\]]*\])*\s*\)\s*\([^;={}]*\)\s*)=" % (symbol, symbol))


def outside_comments(text: str, pattern: str, replacement) -> tuple[str, int]:
    out, last, count = [], 0, 0
    for match in COMMENT_RE.finditer(text):
        piece, n = re.subn(pattern, replacement, text[last:match.start()])
        out += [piece, match.group(0)]
        count += n
        last = match.end()
    piece, n = re.subn(pattern, replacement, text[last:])
    return "".join(out + [piece]), count + n


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path)
    parser.add_argument("--rename", action="append", default=[], metavar="Old=New")
    args = parser.parse_args()
    text = args.source.read_text(encoding="utf-8")
    # one extern statement to a line: a terse source writes several on one
    text = re.sub(r";[ \t]+(?=extern\b)", ";\n", text)
    # CodeWarrior's section attribute means nothing to the host (the prelude defines it away)
    text = re.sub(r"__declspec\(section \"[^\"]*\"\)\s+(?=extern\b)", "", text)
    # a C++ guard round a function's file (`#ifdef __cplusplus extern "C" { #endif`) says nothing in C
    text = re.sub(r'^#ifdef __cplusplus\n(?:extern "C" \{|\})\n#endif\n', "", text, flags=re.MULTILINE)
    first = MARKER_RE.search(text)
    if not first:
        sys.exit("unify: no function markers; run consolidate.py first")
    head, rest = text[:first.start()], text[first.start():]
    pieces = MARKER_RE.split(rest)
    sections = [Section(pieces[i + 1], pieces[i], pieces[i + 2]) for i in range(1, len(pieces), 3)]
    own = {s.address for s in sections}
    report: list[str] = []

    comment_end = head.index("*/") + 2 if head.lstrip().startswith("/*") else 0
    head_comment, head_rest = head[:comment_end], head[comment_end:]
    includes: "OrderedDict[str, None]" = OrderedDict()
    basics: "OrderedDict[str, None]" = OrderedDict()
    # what an earlier run put above the first function is read like a function's own
    # declarations, so a source can be unified again after more functions join it
    above = Section("above", "", head_rest)

    types: "OrderedDict[str, str]" = OrderedDict()  # name -> text
    by_body: dict[str, str] = {}
    # the shared headers the source includes already declare some of it: their types
    # and declarations are kept as they are and not repeated
    shared = Section("header", "", "")
    include_dir = Path(__file__).resolve().parents[2] / "src" / "game" / "include"
    pending, read = re.findall(r'^#include\s+"([^"]+)"', text, re.MULTILINE), set()
    while pending:
        name = pending.pop()
        if name in read or not (include_dir / name).is_file():
            continue
        read.add(name)
        header_text = (include_dir / name).read_text(encoding="utf-8")
        pending += re.findall(r'^#include\s+"([^"]+)"', header_text, re.MULTILINE)
        shared.text += header_text + "\n"
    shared_types: set[str] = set()
    helpers: dict[str, str] = {}
    definitions: dict[str, tuple[str, tuple]] = {}

    # A macro lasts to the end of the file, so one a function's file defined would
    # replace, for every function after it, the one a shared header or another
    # function gave that name: such a macro gets the function's address in its name.
    macro_bodies: dict[str, set] = {}
    for section in [shared, above] + sections:
        section.text, section.macros = take_macros(section.text)
        for name, block in section.macros.items():
            macro_bodies.setdefault(name, set()).add(squash(block.replace("\\\n", " ")))
    moved_definitions: list[str] = []
    static_copies: dict[str, dict] = {}
    defined_data: dict[str, Section] = {}  # a data symbol -> the function whose file defines it
    placed_macros: dict[str, tuple] = {}  # a macro's name -> where its one copy is
    # A macro written in terms of one that differs between functions differs with it.
    own = {name for name, bodies in macro_bodies.items() if len(bodies) > 1}
    # ... and so is one whose name another function uses for something else (a field,
    # a local): `#define payload (object->payload_24)` would rewrite it there.
    for name in macro_bodies:
        if name in own or name in shared.macros or name in above.macros:
            continue
        if any(name not in s.macros and re.search(r"\b%s\b" % re.escape(name), COMMENT_RE.sub("", s.text)) for s in sections):
            own.add(name)
    grew = True
    while grew:
        grew = False
        for section in sections:
            for name, block in section.macros.items():
                if name not in own and any(re.search(r"\b%s\b" % re.escape(o), block.split("\n", 1)[0].split(None, 2)[-1]
                                                     + block[len(block.split("\n", 1)[0]):]) for o in own if o != name):
                    own.add(name)
                    grew = True
    for section in sections:
        blocks = []
        renamed = [name for name in section.macros if name in own]
        for name, block in section.macros.items():
            for other in renamed:  # its own name, and the others it is written in
                block = re.sub(r"\b%s\b" % re.escape(other), f"{other}_{section.address}", block)
            if name in own:
                new = f"{name}_{section.address}"
                section.text = re.sub(r"\b%s\b" % re.escape(name), new, section.text)
                report.append(f"macro: 0x{section.address} has its own {name}, kept as {new}")
            elif any(name in other.macros for other in [shared, above] + sections[:sections.index(section)]):
                continue  # the same macro again
            blocks.append(block)
            if name not in own:
                placed_macros[name] = (section, block)
        if blocks:
            section.text = "\n\n" + "\n\n".join(blocks) + "\n" + section.text
        # A function's own static copy of a data symbol stays its own. It keeps the
        # symbol's name when no other function of the source names that symbol, or when
        # the others carry the same constant copy (one copy then serves them all).
        for statement in take_statements(section, static_data_re(r"[A-Za-z_]\w*"), whole=True):
            found = static_data_re(r"[A-Za-z_]\w*").match(statement)
            symbol = found.group("name") or found.group("table")
            flat = squash(COMMENT_RE.sub("", statement))
            others = [s for s in [above] + sections if s is not section
                      and re.search(r"\b%s\b" % symbol, COMMENT_RE.sub("", s.text))]
            copies = static_copies.setdefault(symbol, {})
            same_everywhere = flat.startswith("static const") and all(
                flat in [squash(COMMENT_RE.sub("", st)) for st in take_statements(
                    Section(s.address, s.marker, s.text),
                    static_data_re(symbol), whole=True)] or s.address in copies.get(flat, ())
                for s in others)
            if not others or same_everywhere:
                if flat not in copies:
                    section.text = "\n\n" + statement + "\n" + section.text
                copies.setdefault(flat, []).append(section.address)
                continue
            new = f"{symbol}_{section.address}"
            section.text = re.sub(r"\b%s\b" % symbol, new, section.text)
            section.text = "\n\n" + statement.replace(symbol, new) + "\n" + section.text
            report.append(f"static: 0x{section.address} has its own copy of {symbol}, kept as {new}")
        # A definition of a data symbol turns every later function's read of it into
        # a read of its initialiser. It goes below the last function instead.
        for statement in take_statements(section, re.compile(
                r"(?!extern\b|static\b|typedef\b)[A-Za-z_][^;=]*\b%s\b[^;=(]*=" % DATA), whole=True):
            symbol = re.search(r"\b%s\b" % DATA, statement).group(0)
            # Its own function reads it through a declaration, as the others do; a constant
            # would be read as its value before and as storage after. The declaration also
            # tells the others' (`extern const ...`) what the definition is.
            head = squash(re.sub(r"__declspec\(section \"[^\"]*\"\)", "", COMMENT_RE.sub("", statement.split("=", 1)[0])))
            if re.search(r"\bconst\b", head) and re.search(r"\b%s\b" % symbol, COMMENT_RE.sub("", section.text)):
                report.append(f"definition: 0x{section.address} reads the constant {symbol} it defines; check its code is the same")
            section.text = "\nextern " + head + ";\n" + section.text
            defined_data[symbol] = section
            moved_definitions.append((section, statement))
            report.append(f"definition: 0x{section.address} defines {symbol}; moved below the last function")
    above_macros = list(above.macros.values())

    for section in [shared, above] + sections:
        # an include is its line (it has no `;` to end at)
        include_lines = [l for l in section.text.split("\n") if re.match(r'#include\s', l)]
        section.text = "\n".join(l for l in section.text.split("\n") if not re.match(r'#include\s', l))
        for line in include_lines:
            if section is shared:
                continue
            includes[line.strip()] = None
        # a bare `struct X;` (a type only named, for a pointer) is kept once, with the basics
        for statement in take_statements(section, re.compile(r"(struct|union)\s+\w+\s*;")):
            if section is not shared:
                basics.setdefault(squash(statement), None)
        # `typedef struct X X;` with `struct X {...};` is one block
        forwards = OrderedDict()
        for statement in take_statements(section, re.compile(r"typedef\s+(struct|union)\s+(\w+)\s+\2\s*;")):
            forwards[squash(statement).split()[2]] = squash(statement)
        blocks = []  # in the order the function's file had them: a later one may use an earlier
        for statement in take_statements(section, re.compile(r"(struct|union)\s+\w+\s*\{|typedef\s")):
            flat = squash(statement)
            if statement.startswith("typedef") and "{" in statement:
                blocks.append((re.search(r"(\w+)\s*;\s*$", flat).group(1), statement))
                continue
            if statement.startswith("typedef"):
                if re.fullmatch(r"typedef (?:(?:unsigned|signed|int|char|short|long|float|double) )+\w+;", flat):
                    if section is not shared:
                        basics.setdefault(flat, None)
                else:  # a function pointer, an array or another type's alias: a type like the records
                    named = re.search(r"\(\s*\*\s*(\w+)\s*\)", flat) or re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*;$", flat)
                    blocks.append((named.group(1), statement))
                continue
            kind, name = squash(statement).split()[:2]
            if name not in forwards:  # used by its tag (`struct X *`): kept as written
                blocks.append((name, statement))
                continue
            blocks.append((name, statement.rstrip().rstrip(";").replace(f"{kind} {name}", f"typedef {kind} {name}", 1)
                           + f" {name};"))
        # a type named and never laid out (only pointed to) stays that
        blocks = [(name, forward) for name, forward in forwards.items() if name not in [b[0] for b in blocks]] + blocks
        section.asserts = take_statements(section, re.compile(r"_Static_assert\s*\(")) if section is not shared else []
        registered = []
        matched = []  # records taken to be one an earlier function laid out
        for name, block in blocks:
            block = section.rename(block)
            inner = squash(block[block.index("{"):block.rindex("}") + 1]) if "{" in block else squash(block)
            body = one_member_each(short_scalars(re.sub(r"\b%s\b" % re.escape(name), "@", inner)))
            if re.fullmatch(r"typedef (struct|union) (\w+) \2;", inner):
                body = inner  # opaque: the same type only under the same name
            if section is shared:
                shared_types.add(name)
                by_body.setdefault(body, name)
            elif body in by_body:
                if by_body[body] != name:
                    section.renames[name] = by_body[body]
                matched.append((name, block))
            elif name in types or name in shared_types:
                new = f"{name}_{section.address}"
                section.renames[name] = new
                types[new] = re.sub(r"\b%s\b" % re.escape(name), new, block)
                by_body[body] = new
                registered.append(new)
                report.append(f"type: 0x{section.address} has its own {name}, kept as {new}")
            else:
                types[name] = block
                by_body[body] = name
                registered.append(name)
        # The same members can still be another record: one that points to a record this
        # function lays out differently (and so has under its own name) is its own too.
        def members(text: str) -> str:
            return one_member_each(short_scalars(squash(text[text.index("{"):text.rindex("}") + 1]))) if "{" in text else squash(text)
        again = section is not shared
        while again:
            again = False
            for name, block in list(matched):
                target = section.renames.get(name, name)
                if target not in types or "{" not in block:
                    continue
                mine = re.sub(r"\b%s\b" % re.escape(name), target, block) if name not in section.renames else block
                if members(section.rename(mine)) == members(types[target]):
                    continue
                new = f"{name}_{section.address}"
                section.renames[name] = new
                types[new] = re.sub(r"\b%s\b" % re.escape(name), new, block)
                registered.append(new)
                matched.remove((name, block))
                report.append(f"type: 0x{section.address} has its own {name} (it points to a record of its own), kept as {new}")
                again = True
        # a record laid out before the one it points to was renamed takes the new name too
        for name in registered:
            types[name] = section.rename(types[name])
        section.asserts = [section.rename(a) for a in section.asserts]
        declarations = take_statements(section, re.compile(r"extern\s"))
        declarations += ["extern " + s for s in take_statements(
            section, re.compile(r"(?!static|typedef|return)[A-Za-z_][\w \*]*\bfn_[0-9A-F]{8}\s*\([^{]*$"))
            if squash(s).endswith(";")]
        for declaration in declarations:
            declaration = section.rename(re.sub(r"^extern\s+", "", declaration.strip()))
            try:
                section.externs += declared_symbols(declaration)
            except RecursionError:
                sys.exit(f"unify: 0x{section.address}: cannot read the declaration `{squash(declaration)[:200]}`")
        if section in (shared, above):
            continue
        section.text = section.rename(section.text)
        # A macro kept once that names a record (`#define OWNER(s) ((Owner *)...)`) means
        # another record in a function that lays that record out its own way.
        for name, (placed, block) in placed_macros.items():
            if placed is section or name not in section.macros or section.rename(block) == placed.rename(block):
                continue
            new = f"{name}_{section.address}"
            section.text = re.sub(r"\b%s\b" % re.escape(name), new, section.text)
            section.text = "\n\n" + re.sub(r"\b%s\b" % re.escape(name), new, section.rename(block)) + "\n" + section.text
            report.append(f"macro: 0x{section.address} has its own {name} (it names a record of its own), kept as {new}")
        # A static copy of a function this source also defines (retail inlined it) keeps
        # its own name.
        for match in list(re.finditer(r"^static\s+(?:inline\s+)?[\w \*]+?\b(fn_[0-9A-F]{8})\s*\(", section.text, re.MULTILINE)):
            name = match.group(1)
            if name[3:] != section.address and any(other.address == name[3:] for other in sections):
                section.text = re.sub(r"\b%s\b" % name, name + "_inline", section.text)
                report.append(f"helper: 0x{section.address} has a static copy of {name}, kept as {name}_inline")
        # static helpers
        # (the second form returns a function pointer: `static void (*find(const char *name))(void)`)
        # One at a time, found again after each: renaming a helper changes the ones below
        # that call it, and those are then not the helper of that name another function has.
        helper_re = re.compile(r"^static\s+(?:inline\s+)?(?:[\w \*]+?\b(\w+)\s*\((?:[^(){}]|\([^()]*\))*\)"
                               r"|[\w \*]+?\(\s*\*\s*(\w+)\s*\([^()]*\)\s*\)\s*\([^()]*\))\s*\{(?:[^\n{}]*\}\n|[^\n]*\n(?:.*\n)*?\}\n)",
                               re.MULTILINE)  # (a body on one line, or down to the brace that closes it)
        seen_helpers, position = set(), 0
        while True:
            match = helper_re.search(section.text, position)
            if not match:
                break
            name, body = match.group(1) or match.group(2), squash(match.group(0))
            position = match.end()
            if name in seen_helpers:
                continue
            if name not in helpers:
                helpers[name] = body
                seen_helpers.add(name)
            elif helpers[name] == body:
                section.text = section.text[:match.start()] + section.text[match.end():]
                position = match.start()
            else:
                new = f"{name}_{section.address}"
                section.text = re.sub(r"\b%s\b" % re.escape(name), new, section.text)
                helpers[new] = squash(re.sub(r"\b%s\b" % re.escape(name), new, match.group(0)))
                seen_helpers.add(new)
                position = match.start()
                report.append(f"helper: 0x{section.address} has its own {name}, kept as {new}")
        section.defined = []  # its own function, and any other its file held
        for match in re.finditer(r"^(?!static\b)([A-Za-z_][\w \*]*?)\b(fn_[0-9A-F]{8})\s*\(((?:[^(){}]|\([^()]*\))*)\)\s*\{",
                                 section.text, re.MULTILINE):
            section.defined.append(match.group(2))
            definitions[match.group(2)] = (
                squash(match.group(0)).rstrip("{").strip() + ";", signature(match.group(1), match.group(3)))
        if "fn_" + section.address not in section.defined:
            sys.exit(f"unify: 0x{section.address}: cannot find the definition")

    # one declaration per outside symbol
    seen: "OrderedDict[str, list]" = OrderedDict()
    for section in [shared, above] + sections:
        for symbol, declaration in section.externs:
            seen.setdefault(symbol, []).append((section, declaration))
    data_lines, function_lines = [], []
    for symbol, uses in seen.items():
        function = function_parts(symbol, uses[0][1]) is not None and not re.search(r"\(\s*\*", uses[0][1].split(symbol)[0])
        if function:
            kept_results = set()
            if symbol in definitions:
                kept = definitions[symbol][1]
                kept_results.add(squash(function_parts(symbol, squash(definitions[symbol][0]).rstrip(";"))[0])
                                 if function_parts(symbol, squash(definitions[symbol][0]).rstrip(";")) else "")
            else:
                forms = [signature(*function_parts(symbol, d)) for _, d in uses]
                if uses[0][0] in (shared, above):  # already settled
                    kept = forms[0]
                else:
                    kept = Counter(forms).most_common(1)[0][0]
                    if kept[0] == "void":  # a caller that reads the result knows more
                        kept = next((f for f in forms if f[1] == kept[1] and f[0] != "void"), kept)
                kept_results.add(squash(function_parts(symbol, next(d for (_, d), f in zip(uses, forms) if f == kept))[0]))
                if uses[0][0] is not shared:
                    function_lines.append((symbol, next(d for (_, d), f in zip(uses, forms) if f == kept)))
            for section, declaration in uses:
                result, params = function_parts(symbol, declaration)
                if same_call(signature(result, params), kept):
                    # the callee's result is the same pointer either way, but a caller that
                    # reads a field straight off the call (`f(x)->field`, or through a macro)
                    # needs the type it declared
                    reads = field_off_call(section.text, symbol) \
                        or re.search(r"\b[A-Z][A-Z0-9_]*\(\s*%s\s*\(" % symbol, section.text)
                    if not (reads and "*" in result and squash(result) not in kept_results):
                        continue
                cast = "((%s (*)(%s))%s)(" % (result, ", ".join(param_type(p) for p in split_commas(params)), symbol)
                section.text, count = outside_comments(section.text, r"(?<![\w.>])%s\s*\(" % symbol, lambda _: cast)
                # the definition itself is not a call
                report.append(f"call: 0x{section.address} calls {symbol} as {squash(declaration)} ({count} call(s) cast)")
        else:
            forms = [data_normal(symbol, d) for _, d in uses]
            if uses[0][0] in (shared, above):
                kept = forms[0]
            elif symbol in defined_data and any(s is defined_data[symbol] for s, _ in uses):
                # the definition's own type
                kept = next(f for (s, _), f in zip(uses, forms) if s is defined_data[symbol])
            else:
                # the commonest view, but a view as bytes loses to one that names the scalars:
                # the kept declaration is the one the data layout (and so the loader's swaps) reads
                counts = Counter(forms)
                as_bytes = {f: bool(re.match(r"\s*(?:extern\s+)?(?:const\s+)?(?:(?:un)?signed\s+)?(?:char|u8|s8|void)\b(?!\s*\*)", d))
                            for (_, d), f in zip(uses, forms)}
                # ... and a pointer wins over both: the host gives a symbol declared a pointer
                # eight bytes, and a function that stores a pointer there needs all eight
                as_pointer = {f: "*" in re.sub(r"\[[^\]]*\]", "", d.replace(symbol, ""))
                              for (_, d), f in zip(uses, forms)}
                kept = max(counts, key=lambda f: (as_pointer[f], not as_bytes[f], counts[f], -forms.index(f)))
            candidates = [d for (_, d), f in zip(uses, forms) if f == kept]
            choice = next((d for d in candidates if "const " not in d and not re.search(r"\[\s*\]", d)),
                          next((d for d in candidates if "const " not in d), candidates[0]))
            if any("const " not in d for d in candidates):
                choice = choice.replace("const ", "")
            if uses[0][0] is not shared:
                data_lines.append((symbol, choice))
            for (section, declaration), form in zip(uses, forms):
                if form == kept:
                    continue
                view = declaration.replace(symbol, "").strip()
                array = re.search(r"((?:\[[^\]]*\])+)\s*$", view)
                if array:
                    inner = re.sub(r"^\[[^\]]*\]", "", array.group(1))  # an array of rows decays to a pointer to a row
                    access = "((%s %s)&%s)" % (view[:array.start()].strip(), "(*)" + inner if inner else "*", symbol)
                    # sizeof the array is not sizeof its decayed view: keep the size this function declared
                    whole = "sizeof(%s%s)" % (view[:array.start()].strip(), array.group(1))
                    section.text, _ = outside_comments(section.text, r"sizeof\s*\(\s*%s\s*\)" % symbol, lambda _: whole)
                    # the address of the array is the array's address: the view, with no `&`
                    section.text, _ = outside_comments(section.text, r"&\s*%s\b(?!\s*\[)" % symbol, lambda _: symbol)
                elif re.search(r"\(\s*\*\s*\)\s*\(", view):  # a function pointer: `void (*)(u32)` through `void (**)(u32)`
                    access = "(*(%s)&%s)" % (re.sub(r"\(\s*\*\s*\)", "(**)", view, count=1), symbol)
                elif "(" in view:
                    sys.exit(f"unify: 0x{section.address}: {declaration} disagrees with {choice}; settle it by hand")
                else:
                    access = "(*(%s *)&%s)" % (view, symbol)
                section.text, count = outside_comments(section.text, r"(?<!\w)%s\b" % symbol, lambda _: access)
                report.append(f"data: 0x{section.address} sees {squash(declaration)}, kept {squash(choice)} ({count} use(s) cast)")

    def rename_all(text: str) -> str:
        for pair in args.rename:
            old, new = pair.split("=")
            text = re.sub(r"\b%s\b" % re.escape(old), new, text)
        return text

    out = [head_comment.rstrip(), ""]
    ordered = sorted(includes, key=lambda line: (0 if "<" in line else 1))
    out += ordered + [""] if ordered else []
    names = set()
    for line in basics:
        name = line.rstrip(";").split()[-1]
        if name in names:
            report.append(f"typedef: a second `{line}` was dropped")
            continue
        names.add(name)
        out.append(line)
    out.append("")
    # a constant a record is laid out with (`s32 words[KEY_MAX * KEY_WORDS]`) goes above the records
    wanted, grew = [], True
    while grew:
        grew = False
        users = " ".join(COMMENT_RE.sub("", block) for block in types.values()) + " " + " ".join(
            a for s in [above] + sections for a in s.asserts) + " " + " ".join(
            placed_macros[name][1].split(None, 2)[-1] for name in wanted)
        for name, (section, block) in placed_macros.items():
            if name not in wanted and "\n" not in block.strip() and not re.match(r"#define\s+\w+\(", block) \
                    and re.search(r"\b%s\b" % re.escape(name), users) and block in section.text:
                wanted.append(name)
                grew = True
    for name in [n for n in placed_macros if n in wanted]:
        section, block = placed_macros[name]
        section.text = section.text.replace(block, "", 1)
        out.append(block.strip())
        report.append(f"macro: {name} sizes a record; moved above the records")
    if wanted:
        out.append("")
    # a record that points to one laid out further down names it first
    # (`typedef struct X X;`, as the function's own file did)
    order = list(types)
    for index, name in enumerate(order):
        later = [n for n in order[index + 1:]
                 if re.search(r"\b%s\b" % re.escape(n), COMMENT_RE.sub("", types[name]))
                 and re.search(r"^typedef (struct|union) %s\b\s*\{" % re.escape(n), types[n], re.MULTILINE)]
        for n in later:
            kind = re.search(r"^typedef (struct|union) %s\b\s*\{" % re.escape(n), types[n], re.MULTILINE).group(1)
            forward = f"typedef {kind} {n} {n};"
            if forward not in types[name]:
                types[name] = forward + "\n" + types[name]
    # and one that points to itself by its typedef name
    for name in order:
        own = re.search(r"^typedef (struct|union) %s\b\s*\{" % re.escape(name), types[name], re.MULTILINE)
        if own:
            body = COMMENT_RE.sub("", types[name][own.end():types[name].rindex("}")])
            forward = f"typedef {own.group(1)} {name} {name};"
            if re.search(r"(?<!struct )(?<!union )\b%s\b" % re.escape(name), body) and forward not in types[name]:
                types[name] = forward + "\n" + types[name]
    for block in types.values():
        out += [block, ""]
    asserts = OrderedDict((a, None) for s in [above] + sections for a in s.asserts)
    out += list(asserts) + [""] if asserts else []
    out += above_macros + [""] if above_macros else []
    out += [f"extern {d};" for _, d in sorted(data_lines)] + [""]
    out += [f"extern {d};" for _, d in sorted(function_lines)] + [""]
    declared = {symbol for symbol, _ in shared.externs}
    out += [definitions[name][0] for s in sections for name in s.defined if name not in declared] + [""]
    body = "".join(f"{s.marker}{s.text}" for s in sections)
    if moved_definitions:
        body = body.rstrip("\n") + "\n\n" + "\n\n".join(s.rename(d) for s, d in moved_definitions) + "\n"
    result = rename_all(re.sub(r"\n{3,}", "\n\n", "\n".join(out) + "\n" + body))
    args.source.write_text(result if result.endswith("\n") else result + "\n", encoding="utf-8")
    for line in report:
        print(line)
    print(f"unify: {len(sections)} functions, {len(types)} types, {len(data_lines)} data symbols, "
          f"{len(function_lines)} outside functions; {len(report)} note(s). Now compile and run samecode.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
