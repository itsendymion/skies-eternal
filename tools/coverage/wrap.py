#!/usr/bin/env python3
"""Give every function in a game source a trace wrapper (docs/coverage.md, the function trace build).

A build configured with -DSKIES_FUNCTION_TRACE=ON compiles each game source through
this script. Every function definition `T name(params) { body }` becomes

    T name(params);                                   (so the body can still call it)
    static T skies_traced__name(params) { body }      (the original body, renamed)
    static SkiesFnSite skies_fn_site_N = {...};
    T name(params) { ...count, trace or knock out, then call skies_traced__name... }

so every call of `name`, from any source or through a function pointer, goes through
the wrapper, and src/devtools/coverage.c records it. Nothing is added on a new line:
the line numbers of the copy are the original's, and a `#line` names the original, so
compiler messages and debug info point at the real source.

The scan is textual (comments, strings and preprocessor lines skipped; braces counted).
A definition it cannot read with certainty (a variadic one, a K&R one, a declarator
that returns a function pointer, a parameter it cannot name) is left alone and listed
with --report. The whole game compiles through it on every build of the option, so a
mistake shows as a compile error, not as a quiet difference.

    tools/coverage/wrap.py SOURCE OUTPUT [--root DIR]
    tools/coverage/wrap.py --report SOURCE...        (what would be wrapped or skipped)
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

PREFIX = "skies_traced__"
MARKER = re.compile(r"/\* --- 0x([0-9A-Fa-f]{8}):")
IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
NOT_NAMES = {
    "if", "while", "for", "switch", "return", "sizeof", "__attribute__", "__declspec", "__typeof__", "typeof",
    "_Alignas", "__asm__", "asm",
}
TYPE_WORDS = {
    "void", "char", "short", "int", "long", "float", "double", "signed", "unsigned", "_Bool", "const", "volatile",
    "struct", "union", "enum", "register", "restrict", "__restrict",
}


@dataclass
class Function:
    name: str
    header_start: int      # first character of the declaration
    name_start: int        # the name token in the declarator
    brace: int             # the body's opening brace
    end: int = -1          # just past the body's closing brace
    params: list[str] = field(default_factory=list)
    void: bool = False
    address: int = 0
    skip: str = ""         # why it is left alone


def blank_out(text: str) -> str:
    """The source with comments, strings, character literals and preprocessor lines
    replaced by spaces (newlines kept), so offsets still match the original."""
    out = list(text)
    i, n = 0, len(text)
    line_start = True
    while i < n:
        c = text[i]
        if line_start and c in " \t":
            i += 1
            continue
        if line_start and c == "#":
            # A directive, with its continuation lines (and comments inside it).
            j = i
            while j < n and text[j] != "\n":
                if text[j] == "\\" and j + 1 < n and text[j + 1] == "\n":
                    j += 2
                    continue
                if text.startswith("/*", j):
                    k = text.find("*/", j + 2)
                    j = n if k < 0 else k + 2
                    continue
                j += 1
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
            continue
        line_start = False
        if c == "\n":
            line_start = True
            i += 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        else:
            i += 1
    return "".join(out)


def split_top(text: str, sep: str = ",") -> list[str]:
    parts, depth, start = [], 0, 0
    for i, c in enumerate(text):
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        elif c == sep and depth == 0:
            parts.append(text[start:i])
            start = i + 1
    parts.append(text[start:])
    return parts


def param_name(param: str) -> str | None:
    """The name a parameter declares, or None when it has none we can find."""
    pointer = re.search(r"\(\s*\*\s*([A-Za-z_]\w*)\s*\)", param)  # void (*name)(...)
    if pointer:
        return pointer.group(1)
    bare = re.sub(r"\[[^\]]*\]", " ", param)
    bare = re.sub(r"__attribute__\s*\(\(.*?\)\)", " ", bare)
    words = IDENT.findall(bare)
    if len(words) < 2:
        return None
    if words[-1] in TYPE_WORDS or words[-1] in NOT_NAMES:
        return None
    return words[-1]


def scan(text: str) -> list[Function]:
    """Every top-level function definition in the source, in order."""
    code = blank_out(text)
    functions: list[Function] = []
    depth = 0
    decl_start = 0
    current: Function | None = None
    for i, c in enumerate(code):
        if c == "{":
            if depth == 0:
                current = definition(text, code, decl_start, i)
                if current is not None:
                    functions.append(current)
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                if current is not None:
                    current.end = i + 1
                    current = None
                decl_start = i + 1
            elif depth < 0:
                raise SystemExit(f"unbalanced braces at offset {i}")
        elif c == ";" and depth == 0:
            decl_start = i + 1
    # A preprocessor line between the last terminator and a definition was blanked,
    # so header_start is the first real character after it.
    return functions


def definition(text: str, code: str, start: int, brace: int) -> Function | None:
    """The function whose body opens at `brace`, if the declaration before it is one."""
    segment = code[start:brace]
    stripped = segment.rstrip()
    if not stripped.endswith(")"):
        return None
    # The parameter list: the last top-level parenthesised group.
    close = start + len(stripped) - 1
    depth = 0
    open_ = -1
    for j in range(close, start - 1, -1):
        if code[j] == ")":
            depth += 1
        elif code[j] == "(":
            depth -= 1
            if depth == 0:
                open_ = j
                break
    if open_ < 0:
        return None
    before = code[start:open_].rstrip()
    match = re.search(r"([A-Za-z_]\w*)$", before)
    if not match:
        return None  # a declarator like `(*f(int))(void)`, or none at all
    name = match.group(1)
    if name in NOT_NAMES or name in TYPE_WORDS:
        return None
    name_start = start + len(before) - len(name)
    head = code[start:name_start]
    # Top-level macro invocations without a semicolon (`DEFINE_X(a, b)` lines that expand
    # to definitions of their own) run into the declaration; it starts after them.
    close_paren = head.rfind(")")
    if close_paren >= 0 and "\n" in head[close_paren + 1:]:
        rest = head[close_paren + 1:]
        start += close_paren + 1 + (len(rest) - len(rest.lstrip()))
        head = code[start:name_start]
        segment = code[start:brace]
    if "=" in re.sub(r"\(.*?\)", "", head) or re.search(r"\btypedef\b", head):
        return None
    if re.search(r"\b(struct|union|enum)\s*$", head):
        return None
    header_start = start + (len(segment) - len(segment.lstrip()))
    function = Function(name=name, header_start=header_start, name_start=name_start, brace=brace)
    if not re.search(r"[A-Za-z_]", head):
        function.skip = "no return type (K&R or macro)"
        return function
    params = code[open_ + 1:close].strip()
    if params in ("", "void"):
        function.params = []
    else:
        for param in split_top(params):
            if param.strip() == "...":
                function.skip = "variadic"
                return function
            pname = param_name(param)
            if pname is None:
                function.skip = f"cannot name parameter `{param.strip()}`"
                return function
            function.params.append(pname)
    words = [w for w in IDENT.findall(re.sub(r"__attribute__\s*\(\(.*?\)\)", " ", head))
             if w not in ("static", "inline", "__inline", "__inline__", "extern", "const", "volatile")]
    # The last word before the name, so an attribute macro in front (HEAP_UNSANITIZED
    # void f) still reads as void.
    function.void = bool(words) and words[-1] == "void" and "*" not in head
    if "(" in re.sub(r"__attribute__\s*\(\(.*?\)\)|__declspec\s*\(.*?\)", "", head):
        function.skip = "declarator with parentheses"
    return function


def retail_names() -> dict[int, str]:
    """config/names.json: retail address -> the port's name (decision 0022)."""
    path = Path(__file__).resolve().parents[2] / "config/names.json"
    if not path.exists():
        return {}
    return {int(address, 16): name for address, name in json.loads(path.read_text())["names"].items()}


def assign_addresses(text: str, functions: list[Function], names: dict[int, str] | None = None) -> None:
    """Each `/* --- 0x...: --- */` marker gives its address to the definition below it
    (before the next marker) that config/names.json names for that address, or to the
    first one when none is; a definition no marker gives one takes the address in an
    fn_ name."""
    if names is None:
        names = retail_names()
    markers = [(m.start(), int(m.group(1), 16)) for m in MARKER.finditer(text)]
    bounds = [offset for offset, _ in markers] + [len(text) + 1]
    for k, (offset, address) in enumerate(markers):
        under = [f for f in functions if offset < f.header_start < bounds[k + 1]]
        if not under:
            continue
        wanted = {names.get(address), f"fn_{address:08X}"}
        chosen = next((f for f in under if f.name in wanted), under[0])
        if chosen.address == 0:
            chosen.address = address
    for function in functions:
        if function.address == 0:
            match = re.fullmatch(r"fn_([0-9A-Fa-f]{8})(?:_.*)?", function.name)
            if match:
                function.address = int(match.group(1), 16)


def c_string(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def wrapper(function: Function, header: str, index: int, source: str) -> str:
    """The site record and the wrapper, on one line."""
    site = f"skies_fn_site_{index}"
    args = ", ".join(function.params)
    call = f"{PREFIX}{function.name}({args})"
    names = ", ".join(c_string(p) for p in function.params) or "0"
    record = (f" static const char *const {site}_params[] = {{{names}}};"
              f" static SkiesFnSite {site} = {{{c_string(function.name)}, {c_string(source)}, 0x{function.address:08X}u,"
              f" {len(function.params)}, {site}_params}};")
    def put(index: int, value: str, after: int) -> str:
        return (f" skies_fn_put(&{site}, {index}, __builtin_classify_type({value}), sizeof({value}),"
                f" &({value}), {after});")

    before = "".join(put(k, p, 0) for k, p in enumerate(function.params))
    after = "".join(put(k, p, 1) for k, p in enumerate(function.params))
    traced_args = f" if (skies_fn_flags & SKIES_FN_TRACE) {{ skies_fn_args_begin(&{site});{before} skies_fn_args_end(&{site}); }}"
    if function.void:
        body = (f"{{ unsigned int skies_fn_flags = skies_fn_enter(&{site});"
                f" if (__builtin_expect(skies_fn_flags == 0, 1)) {{ {call}; skies_fn_leave(&{site}); return; }}"
                f"{traced_args}"
                f" if (!(skies_fn_flags & SKIES_FN_KNOCK)) {{ {call}; }}"
                f" if (skies_fn_flags & SKIES_FN_TRACE) {{ skies_fn_return_void(&{site}, skies_fn_flags);{after} }}"
                f" skies_fn_leave(&{site}); }}")
    else:
        body = (f"{{ unsigned int skies_fn_flags = skies_fn_enter(&{site});"
                f" if (__builtin_expect(skies_fn_flags == 0, 1)) {{ __typeof__({call}) skies_fn_result = {call};"
                f" skies_fn_leave(&{site}); return skies_fn_result; }}"
                f" {{ __typeof__({call}) skies_fn_result;"
                f"{traced_args}"
                f" if (skies_fn_flags & SKIES_FN_KNOCK) {{ skies_fn_knock_value(&{site}, &skies_fn_result, sizeof skies_fn_result); }}"
                f" else {{ skies_fn_result = {call}; }}"
                f" if (skies_fn_flags & SKIES_FN_TRACE) {{ skies_fn_return_begin(&{site}, skies_fn_flags);"
                f"{put(-1, 'skies_fn_result', 0)} skies_fn_return_end(&{site});{after} }}"
                f" skies_fn_leave(&{site}); return skies_fn_result; }} }}")
    return record + " " + header + " " + body


def transform(text: str, source: str) -> tuple[str, list[Function]]:
    code = blank_out(text)
    functions = scan(text)
    assign_addresses(text, functions)
    pieces = []
    last = 0
    for index, function in enumerate(functions):
        if function.skip or function.end < 0:
            continue
        header = text[function.header_start:function.brace]
        if "\n#" in header or header.lstrip().startswith("#"):
            function.skip = "preprocessor line inside the declaration"
            continue
        # The copies go on one line, so they come from the source without its comments.
        one_line_header = re.sub(r"\s+", " ", code[function.header_start:function.brace]).strip()
        prototype = one_line_header + ";"
        rename = function.name_start - function.header_start
        storage = "" if re.match(r"\s*static\b", header) else "static "
        if re.match(r"\s*extern\b", header):
            function.skip = "declared extern in its definition"
            continue
        pieces.append(text[last:function.header_start])
        pieces.append(prototype + " " + storage + header[:rename] + PREFIX + header[rename:])
        pieces.append(text[function.brace:function.end])
        pieces.append(wrapper(function, one_line_header, index, source))
        last = function.end
    pieces.append(text[last:])
    return "".join(pieces), functions


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path, nargs="?")
    parser.add_argument("output", type=Path, nargs="?")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2],
                        help="the checkout; sites name their source relative to it")
    parser.add_argument("--report", type=Path, nargs="+", help="print what each source would wrap or skip")
    args = parser.parse_args()

    if args.report:
        wrapped = skipped = 0
        for path in args.report:
            _, functions = transform(path.read_text(encoding="latin-1"), str(path))
            for function in functions:
                if function.skip:
                    skipped += 1
                    print(f"{path}: {function.name}: skipped ({function.skip})")
                else:
                    wrapped += 1
        print(f"{wrapped} wrapped, {skipped} skipped")
        return 0

    if args.source is None or args.output is None:
        parser.error("SOURCE and OUTPUT are needed")
    source = args.source.resolve()
    try:
        relative = source.relative_to(args.root.resolve()).as_posix()
    except ValueError:
        relative = source.name
    text = source.read_text(encoding="latin-1")
    result, _ = transform(text, relative)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    content = f'#line 1 "{source.as_posix()}"\n' + result
    # Latin-1 maps bytes one to one, so a source in any encoding comes through intact.
    if not args.output.exists() or args.output.read_text(encoding="latin-1") != content:
        args.output.write_text(content, encoding="latin-1")
    return 0


if __name__ == "__main__":
    sys.exit(main())
