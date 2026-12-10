#!/usr/bin/env python3
"""Work out which face belongs to which speaker, for --lip-sync (docs/lip-sync.md).

The dialog box names its speaker in text and nothing links that name to a character on
screen. But scenes set the speaker's expression as a line begins (script command 3,
fn_8015DACC): Vyse's face changed one frame after his line started, in the survey. Run the
port with SKIES_LIP_SYNC=learn=<file> over recorded sessions, and the file holds a "line"
row for each line a named speaker starts and an "expression" row for each expression set,
with that character's whole list of expressions. This pairs them: for each speaker, the
expression lists set just before their lines, voted on.

  report learn.tsv [...] [--before 20] [--after 3] [--min-votes 2] [--share 0.6]
         [--extra speakers-extra.txt] [-o speakers-learned.txt] [--faces npc-faces.txt]
      Print each speaker's votes. Write a speakers.txt (the party, then "<name> <prefix>"
      for each speaker it is sure of; -o <art dir>/speakers.txt puts it in place), and the list of their faces for mouths.py select --names
      ("<texture name> <speaker>"). The party is checked against its known prefixes (tk
      and ht) as a measure of how far to trust the rest. A face set voted for by more than
      one speaker goes to the one with most votes (Alfonso reacts while others speak).
      --extra adds lines checked by hand, in speakers.txt's form: another spelling of a
      name, a speaker with one vote or too small a share ("King Ixa'taka tc05261"); a space
      in a name is written as the box's 0x7F, and their faces are listed too. An NPC's tc
      and ht copies of one face set (Alfonso's tc9001 and ht9001) share their votes.

Scenes set the face about 12 to 15 frames before the line starts typing, as the box
opens, so the window reaches 20 frames back and 3 forward.

Nothing here reads the disc; the learn files come from the user's own runs.
"""

import argparse
import collections
import os

PARTY = {"Vyse": "000", "Aika": "001", "Fina": "002", "Drachma": "003", "Enrique": "004", "Gilder": "005"}


def read(paths):
    lines, expressions = [], []
    for path in paths:
        with open(path, errors="replace") as f:
            for row in f:
                parts = row.rstrip("\n").split("\t")
                if parts[0] == "line" and len(parts) >= 3:
                    lines.append((path, int(parts[1]), parts[2]))
                elif parts[0] == "expression" and len(parts) >= 4:
                    names = tuple(n for n in parts[3].split(",") if n)
                    expressions.append((path, int(parts[1]), parts[2], names))
    return lines, expressions


def set_prefix(shown, names):
    """The start of a character's face names: what the names that share the shown face's
    character part have in common. The character part is tkCCC / htCCC for the party and
    tcNNNN for others (Alfonso's faces are tc900120 to tc900134); an expression list can
    mix characters (Vigoro's has other tc90 faces), so only the shown face's own are
    counted. None when it can't be told."""
    k = 5 if shown[:2] in ("tk", "ht") else 6
    if len(shown) < k:
        return None
    own = [n for n in names if n[:k] == shown[:k]] or [shown]
    prefix = os.path.commonprefix(own)
    return prefix if len(prefix) >= k else None


def vote_key(prefix):
    """NPCs' event models can carry an htNNNN copy of their tcNNNN faces (Alfonso's
    ht9001 and tc9001), and a speaker's votes split between the two. The copies share a
    vote key, the character part NNNN; the party's tk and ht sets (htCCC with CCC 000 to 005) stay apart."""
    if prefix[:2] in ("tc", "ht") and not party_set(prefix):
        return "*" + prefix[2:6]  # the character part, as set_prefix takes it
    return prefix


def party_set(prefix):
    return prefix[:2] in ("tk", "ht") and prefix[2:5] in PARTY.values()


def box_name(name):
    """The dialog box writes a space inside a name as byte 0x7F ("De\x7fLoco")."""
    return name.replace(" ", "\x7f")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("report")
    p.add_argument("learn", nargs="+")
    p.add_argument("--before", type=int, default=20, help="frames before a line's start")
    p.add_argument("--after", type=int, default=3, help="frames after a line's start")
    p.add_argument("--extra", help="hand-checked speakers.txt lines to add")
    p.add_argument("--min-votes", type=float, default=2)
    p.add_argument("--share", type=float, default=0.6, help="the winning prefix's share of a speaker's votes")
    p.add_argument("-o", "--output", default="speakers-learned.txt")
    p.add_argument("--faces", default="npc-faces.txt")
    args = parser.parse_args()

    lines, expressions = read(args.learn)
    by_file = collections.defaultdict(list)
    for e in expressions:
        by_file[e[0]].append(e)
    votes = collections.defaultdict(collections.Counter)
    forms = collections.defaultdict(set)  # vote key -> the prefixes it stands for
    for path, frame, speaker in lines:
        near = [e for e in by_file[path] if -args.before <= e[1] - frame <= args.after]
        prefixes = {set_prefix(e[2], e[3]) for e in near} - {None}
        keys = {vote_key(p) for p in prefixes}
        for p in prefixes:
            forms[vote_key(p)].add(p)
        for key in keys:
            votes[speaker][key] += 1 / len(keys)
    all_names = set()
    for _, _, shown, names in expressions:
        all_names.add(shown)
        all_names.update(names)

    def prefixes_of(key):
        found = forms.get(key, {key})
        return ",".join(sorted(p for p in found if not any(p != q and p.startswith(q) for q in found)))

    candidates, party_right, party_total = {}, 0, 0
    print(f"{len(lines)} lines, {len(expressions)} expressions, {len(votes)} speakers with a vote")
    for speaker, counter in votes.items():
        total = sum(counter.values())
        prefix, top = counter.most_common(1)[0]
        if speaker in PARTY:
            party_total += 1
            party_right += party_set(prefix) and prefix[2:5] == PARTY[speaker]
        elif top >= args.min_votes and top / total >= args.share and not party_set(prefix):
            candidates[speaker] = (prefix, top)
    # One owner per face set: the speaker with the most votes for it.
    owner = {}
    for speaker, (prefix, top) in candidates.items():
        if prefix not in owner or top > candidates[owner[prefix]][1]:
            owner[prefix] = speaker
    sure = {speaker: prefix for prefix, speaker in owner.items()}
    for speaker, counter in sorted(votes.items(), key=lambda item: -sum(item[1].values())):
        mark = "*" if speaker in sure else ("-" if speaker in candidates else " ")
        shown = ", ".join(f"{prefixes_of(p)} {v:.1f}" for p, v in counter.most_common(4))
        print(f"  {mark} {speaker}: {shown}")
    print("  (* kept; - lost its face set to a speaker with more votes for it)")
    if party_total:
        print(f"party check: {party_right} of {party_total} party speakers got their own face set")
    extra = []
    if args.extra:
        with open(args.extra) as f:
            for line in f:
                line = line.split("#")[0].strip()
                if line and " " in line:
                    name, prefix = line.rsplit(None, 1)
                    extra.append((box_name(name), prefix))
    with open(args.output, "w") as f:
        f.write("# The name the dialog box shows, then the start of that character's face texture names.\n")
        for speaker, member in PARTY.items():
            f.write(f"{speaker} tk{member},ht{member}\n")
        f.write("# Learned by tools/textures/speakers.py from --lip-sync learn runs.\n")
        for speaker, key in sorted(sure.items()):
            f.write(f"{speaker} {prefixes_of(key)}\n")
        if extra:
            f.write("# Added by hand (--extra).\n")
            for speaker, prefix in extra:
                f.write(f"{speaker} {prefix}\n")
    faces = {}
    # Every texture name the learn files saw that starts with one of a speaker's prefixes;
    # the names go to Codex's prompt, with their spaces back.
    for speaker, prefix in [(s, prefixes_of(k)) for s, k in sorted(sure.items())] + extra:
        for p in prefix.split(","):
            for name in sorted(n for n in all_names if n.startswith(p)):
                faces.setdefault(name, speaker.replace("\x7f", " "))  # painted once
    with open(args.faces, "w") as f:
        for name, speaker in sorted(faces.items()):
            f.write(f"{name} {speaker}\n")
    print(f"{len(sure)} learned and {len(extra)} added speakers -> {args.output}; "
          f"{len(faces)} faces -> {args.faces}")

if __name__ == "__main__":
    main()
