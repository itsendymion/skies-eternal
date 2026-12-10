#!/usr/bin/env python3
"""Paint open-mouth faces for --lip-sync (docs/lip-sync.md).

The game draws every face as one painted texture and never moves a mouth. Lip sync swaps a
speaking face for an open-mouth painting of the same face while the text types, so each
face needs one: the same expression, caught mid-word. This paints them with Codex, as
repaint.py paints the HD textures, and keeps only the mouth of what Codex paints: the
result is the base face with Codex's mouth blended in, so the eyes and everything else
are the base's own pixels and can't flicker.

  select --index index.json --dir <run dir> [--sizes 128x128] [--names npc-faces.txt]
      Pick the party's faces (tkCCCVVV and htCCCVVV) from a pack.py index into <dir>/selection.json,
      and write <dir>/art/speakers.txt. --names adds other characters' faces, one
      "<texture name> <speaker>" per line, as tools/textures/speakers.py writes them (every
      size the index has); their mouth is found from where the painting changed, since
      there is no reference pair. With --pack, a face's base is the pack's image
      (so the open mouth matches what the player sees); otherwise a 4x upscale.
  run    --dir <run dir> [--pack <hd pack>] [--workers 3] [--quota-stop 80] [--limit N]
         [--only tk000192,...] [--model gpt-6.2-sol --effort low]
      Paint what's left of the selection into <dir>/art/<name>_<w>x<h>.png, the folder
      --lip-sync reads. Resumable (<dir>/state.json); stops at the weekly Codex quota limit
      or under --disk-min GB free; <dir>/status.txt summarises the run.
  sheet  --dir <run dir> [-o sheet.webp] [--only ...] [--limit N]
      A contact sheet for review: each face, its open-mouth version and the two mouths
      enlarged.

For each face, Codex gets the base face and, where the disc has one, the game's own
open-mouth painting of that character's neutral face (Vyse tk000115, Aika tk001114, Fina
tk002115, Enrique tk004112) as the style reference. A painting passes when, away from the
mouth, it still lines up with the base (repaint.py's drift check on the rest of the face)
and the mouth changed; a failure is retried once, then left out: that face stays still.

The paintings follow the base faces. Codex's raw painting is kept in <dir>/raw, and each
face records which base it was blended over (the pack image's hash); when a pack face is
repainted later, the next run blends the kept painting over the new base without Codex,
and paints again only if it no longer lines up. So the open frame never shows the old
pack's eyes next to the new pack's closed frame.

Everything this reads or writes comes from the user's disc and stays on the user's machine.
"""

import argparse
import concurrent.futures
import hashlib
import json
import os
import re
import shutil
import signal
import threading
import time

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

import repaint

PARTY = {"000": "Vyse", "001": "Aika", "002": "Fina", "003": "Drachma", "004": "Enrique", "005": "Gilder"}
# The disc's own open-mouth paintings of each member's neutral face (docs/game/faces.md).
OPEN_NEUTRAL = {"000": "115", "001": "114", "002": "115", "004": "112"}
# tk is the field set; event models carry an ht set too (the opening's deck scenes).
FACE = re.compile(r"^(?:tk|ht)(00[0-5])(\d{3})$")
# Where the mouth is, as fractions of a face texture, when the member has no reference pair
# (the survey found the lips at x 40-87, y 70-105 of 128 for Vyse; x 48-79, y 70-110 for
# Aika and Fina). Grown from the pair's difference otherwise.
DEFAULT_BOX = (0.25, 0.45, 0.75, 0.95)

PROMPT = """Lip-sync frame for a character's face texture in a GameCube game ({name}: {member}, a {w}x{h} face texture wrapped onto a 3D head by fixed UV coordinates).

Attached, in order:
1. face.png: the face as the game shows it in this scene. Your output must match it exactly everywhere except the mouth.
{reference_line}
Use image generation to paint the talking frame of this face: the same face and expression, caught mid-word with the mouth open, as if saying "ah".
- Change only the mouth and lips (and the skin just around them if the open jaw needs it). The eyes, brows, nose, cheeks, hair, outlines, skin shading and every other pixel stay exactly as in face.png: same positions, same shapes, same colours.
- Keep the expression: a smile becomes an open smile, a frown an open-mouthed frown, clenched teeth come apart.
- If the mouth in face.png is already open (a shout, an "O"), paint it nearly closed instead (lips almost meeting, the same shape), so that the two frames alternate like speech.
- Open it by about as much as {open_amount}: speech, not a gasp. The mouth stays inside the face's existing mouth area.
- Paint it in the same style as the rest of the face: soft painted gradients and the same palette for lips, teeth and the inside of the mouth{style_hint}. No hard outlines, no cartoon restyling, nothing added that face.png doesn't have.
- Leave the eyes completely alone: they are soft, glassy gradients with a highlight, and must not be outlined, reshaped, given whites or redrawn in any way.
- Same size and framing as face.png, a flat albedo texture: no added lighting, no border, no text.
Save the final image as result.png in this workspace (square PNG, the same size as face.png). Do not write any other files except scratch files under scratch/. If the first generation moved or changed anything other than the mouth, generate again (at most twice) and keep the most faithful one.
"""
REFERENCE_LINE = ("2. reference.png: the game artists' own painting of this character talking: on the left the "
                  "neutral face, on the right the same face with the mouth open. Use it for how this character's "
                  "open mouth looks (shape, teeth, colours); the expression to keep is face.png's.\n")
RETRY_NOTE = ("\nRETRY NOTE: the previous attempt failed a check ({fails}). Keep everything but the mouth exactly as "
              "in face.png (no shifted, redrawn or recoloured eyes, hair or outline), and make the mouth visibly "
              "open.")


# --- Faces --------------------------------------------------------------------------------


def who(face):
    """The character a face belongs to, for prompts and sheets."""
    return face.get("speaker") or PARTY[face["member"]]


def face_size(row):
    return f"{row['width']}x{row['height']}"


def art_name(face):
    return f"{face['texture']}_{face['width']}x{face['height']}.png"


def command_select(args):
    with open(args.index) as f:
        rows = json.load(f)
    sizes = set(args.sizes.split(","))
    found = {}
    for row in rows:
        m = FACE.match(row["texture"])
        if not m or face_size(row) not in sizes:
            continue
        key = (row["texture"], row["width"], row["height"])
        found.setdefault(key, {}).setdefault(row["lookup"], []).append(row["file"])
    faces = []
    differing = 0
    for (name, width, height), lookups in sorted(found.items()):
        # The same name and size with other texels in another file: keep the commonest.
        lookup, files = max(lookups.items(), key=lambda item: len(item[1]))
        differing += len(lookups) > 1
        member = FACE.match(name).group(1)
        faces.append({"texture": name, "width": width, "height": height, "member": member, "lookup": lookup,
                      "file": files[0], "other_lookups": sorted(set(lookups) - {lookup})})
    if args.names:
        # Other characters' faces: every size the index has for each name.
        wanted = {}
        with open(args.names) as f:
            for line in f:
                line = line.split("#")[0].strip()
                if line:
                    texture, _, speaker = line.partition(" ")
                    wanted[texture] = speaker.strip() or "someone"
        npc = {}
        for row in rows:
            if row["texture"] in wanted and not FACE.match(row["texture"]):
                key = (row["texture"], row["width"], row["height"])
                npc.setdefault(key, {}).setdefault(row["lookup"], []).append(row["file"])
        for (name, width, height), lookups in sorted(npc.items()):
            lookup, files = max(lookups.items(), key=lambda item: len(item[1]))
            differing += len(lookups) > 1
            faces.append({"texture": name, "width": width, "height": height, "member": None,
                          "speaker": wanted[name], "lookup": lookup, "file": files[0],
                          "other_lookups": sorted(set(lookups) - {lookup})})
        missing = sorted(set(wanted) - {name for name, _, _ in npc})
        if missing:
            print(f"{len(missing)} named faces are not in the index: {', '.join(missing[:20])}")
    by_key = {(f["texture"], f["width"], f["height"]): f for f in faces}
    references = {}
    for member, open_code in OPEN_NEUTRAL.items():
        for size in sizes:
            width, height = (int(v) for v in size.split("x"))
            neutral = by_key.get((f"tk{member}000", width, height))
            opened = by_key.get((f"tk{member}{open_code}", width, height))
            if neutral and opened:
                references[f"{member}_{size}"] = {"neutral": neutral, "open": opened}
    os.makedirs(os.path.join(args.dir, "art"), exist_ok=True)
    with open(os.path.join(args.dir, "selection.json"), "w") as f:
        json.dump({"faces": faces, "references": references}, f, indent=1)
    speakers = os.path.join(args.dir, "art", "speakers.txt")
    if not os.path.exists(speakers):  # NPC lines are added by hand or by a later step: keep them
        with open(speakers, "w") as f:
            f.write("# The name the dialog box shows, then the start of that character's face texture names.\n")
            for member, name in PARTY.items():
                f.write(f"{name} tk{member},ht{member}\n")
    per_member = {}
    for face in faces:
        per_member[who(face)] = per_member.get(who(face), 0) + 1
    print(f"{len(faces)} faces ({per_member}); {differing} names have other texels in other files; "
          f"references for {sorted(references)} -> {args.dir}/selection.json")


def base_image(face, pack, esrgan, extracted):
    """(base RGBA at the size the player sees, the original at native size)."""
    orig = repaint.original(face["file"], face["texture"], extracted)
    if pack and os.path.exists(os.path.join(pack, face["lookup"])):
        return Image.open(os.path.join(pack, face["lookup"])).convert("RGBA"), orig
    if not esrgan:
        raise RuntimeError("no pack image and no --esrgan to upscale with")
    return repaint.upscale(orig, esrgan), orig


def base_identity(face, pack):
    """Which base a face is blended over: the pack image's hash, or the upscale."""
    path = os.path.join(pack, face["lookup"]) if pack else None
    if path and os.path.exists(path):
        with open(path, "rb") as f:
            return "pack:" + hashlib.sha1(f.read()).hexdigest()[:16]
    return "upscale"


def largest_region(changed):
    """The largest 8-connected region of a boolean mask. The disc's neutral and open
    paintings were compressed apart (CMPR), so besides the mouth they differ in scattered
    texels around the eyes; taking every changed texel would make the box the whole face."""
    h, w = changed.shape
    seen = np.zeros_like(changed)
    best = []
    for y0, x0 in zip(*np.nonzero(changed)):
        if seen[y0, x0]:
            continue
        seen[y0, x0] = True
        stack, region = [(y0, x0)], []
        while stack:
            y, x = stack.pop()
            region.append((y, x))
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    ny, nx = y + dy, x + dx
                    if 0 <= ny < h and 0 <= nx < w and changed[ny, nx] and not seen[ny, nx]:
                        seen[ny, nx] = True
                        stack.append((ny, nx))
        if len(region) > len(best):
            best = region
    out = np.zeros_like(changed)
    for y, x in best:
        out[y, x] = True
    return out


def mouth_box(reference, extracted):
    """The mouth's box as fractions of the face: where the member's neutral and open
    paintings differ, grown, or DEFAULT_BOX."""
    if not reference:
        return DEFAULT_BOX
    a = np.asarray(repaint.original(reference["neutral"]["file"], reference["neutral"]["texture"], extracted),
                   np.int16)
    b = np.asarray(repaint.original(reference["open"]["file"], reference["open"]["texture"], extracted), np.int16)
    changed = largest_region(np.abs(a[..., :3] - b[..., :3]).max(-1) > 24)
    ys, xs = np.nonzero(changed)
    if len(xs) < 8:
        return DEFAULT_BOX
    h, w = changed.shape
    x0, x1, y0, y1 = xs.min() / w, (xs.max() + 1) / w, ys.min() / h, (ys.max() + 1) / h
    gx, gy = (x1 - x0) * 0.35 + 0.04, (y1 - y0) * 0.35 + 0.04  # room for other expressions' mouths
    return (max(0.0, x0 - gx), max(0.0, y0 - gy), min(1.0, x1 + gx), min(1.0, y1 + gy))


def painted_box(base, orig, painted):
    """For a face with no reference pair (other characters): the mouth's box from where the
    painting changed the base, grown, or None when the change is nowhere near a mouth
    (too little, too much, or in the top of the face)."""
    native = orig.size
    a = np.asarray(base.convert("RGB").resize(native, Image.BOX), np.int16)
    b = np.asarray(painted.convert("RGB").resize(native, Image.BOX), np.int16)
    changed = largest_region(np.abs(a - b).max(-1) > 24)
    ys, xs = np.nonzero(changed)
    if len(xs) < 8:
        return None
    h, w = changed.shape
    x0, x1, y0, y1 = xs.min() / w, (xs.max() + 1) / w, ys.min() / h, (ys.max() + 1) / h
    if (x1 - x0) * (y1 - y0) > 0.25 or (y0 + y1) / 2 < 0.35:
        return None
    gx, gy = (x1 - x0) * 0.35 + 0.04, (y1 - y0) * 0.35 + 0.04
    return (max(0.0, x0 - gx), max(0.0, y0 - gy), min(1.0, x1 + gx), min(1.0, y1 + gy))


def box_mask(size, box):
    w, h = size
    mask = np.zeros((h, w), bool)
    mask[int(box[1] * h):int(np.ceil(box[3] * h)), int(box[0] * w):int(np.ceil(box[2] * w))] = True
    return mask


def check(base, orig, candidate, box):
    """Whether a painting lines up with the base away from the mouth and changed the mouth;
    returns (numbers, failures)."""
    native = orig.size
    base_native = base.resize(native, Image.BOX)
    cand_native = candidate.convert("RGB").resize(native, Image.BOX)
    inside = box_mask(native, box)
    masked = np.asarray(base_native).copy()
    masked[..., 3] = np.where(inside, 0, masked[..., 3])  # the drift check ignores alpha-0 texels
    numbers = repaint.drift(Image.fromarray(masked, "RGBA"), cand_native)
    fails = repaint.failures(numbers)
    diff = np.abs(np.asarray(base_native.convert("RGB"), np.int16) - np.asarray(cand_native, np.int16)).max(-1)
    numbers["mouth_texels"] = int(((diff > 24) & inside).sum())
    if numbers["mouth_texels"] < max(8, native[0] * native[1] // 1024):
        fails.append("mouth unchanged")
    return numbers, fails


def gaussian(values, sigma):
    """A Gaussian blur of a float array (separable, edges extended)."""
    r = max(1, int(3 * sigma))
    k = np.exp(-0.5 * (np.arange(-r, r + 1) / sigma) ** 2)
    k /= k.sum()
    p = np.pad(values, r, mode="edge")
    p = np.apply_along_axis(lambda v: np.convolve(v, k, "valid"), 0, p)
    return np.apply_along_axis(lambda v: np.convolve(v, k, "valid"), 1, p)


def composite(base, candidate, box, scale):
    """The base with the candidate's mouth: where they differ inside the mouth box, grown
    and feathered, so nothing outside the mouth comes from the candidate. scale is the
    base's size over the game texture's."""
    b = np.asarray(base.convert("RGB"), np.float64)
    c = np.asarray(candidate.convert("RGB").resize(base.size, Image.LANCZOS), np.float64)
    # Codex often pastes its mouth on a rectangle of skin a few levels off the base's tone
    # (up to +18 in blue, varying across it): take that offset, measured on the touched
    # skin and smoothed (a normalised blur), out of every texel it touched, or the wide
    # blend below shows the rectangle's edge.
    diff = np.abs(b - c).max(-1)
    touched = diff > 1
    skin = touched & (diff <= 20)
    if skin.sum() > 64:
        # Smoothed in floating point: through 8-bit images, the division by the weight
        # turned each rounding step into a visible contour ring around a closed mouth.
        radius = 8 * scale
        weight = gaussian(skin.astype(np.float64), radius)
        offset = np.zeros_like(c)
        for k in range(3):
            o = np.clip(c[..., k] - b[..., k], -100, 100)
            offset[..., k] = gaussian(np.where(skin, o, 0.0), radius) / np.maximum(weight, 1e-6)
        fallback = np.median((c - b)[skin], axis=0)
        offset = np.where((weight > 8 / 255)[..., None], offset, fallback)
        c = np.where(touched[..., None], c - offset, c)
    changed = (np.abs(b - c).max(-1) > 20) & box_mask(base.size, box)
    mask = Image.fromarray((changed * 255).astype(np.uint8), "L")
    mask = mask.filter(ImageFilter.MinFilter(3)).filter(ImageFilter.MaxFilter(3))  # drop specks
    # Grow by the blur's reach as well, so the feather falls outside the changed texels:
    # grown only a texel, the blur left a quarter of the base's old mouth outline, a ghost
    # ring where an open mouth was painted nearly shut.
    sigma = 1.5 * scale
    grow = 2 * (int(round(scale)) + int(np.ceil(2 * sigma))) + 1
    mask = mask.filter(ImageFilter.MaxFilter(grow)).filter(ImageFilter.GaussianBlur(sigma))
    # Feather the box's own edge too, so a blend never ends in a straight line.
    edge = Image.fromarray((box_mask(base.size, box) * 255).astype(np.uint8), "L").filter(
        ImageFilter.GaussianBlur(2 * scale))
    m = (np.asarray(mask, np.float64) / 255) * (np.asarray(edge, np.float64) / 255)
    out = b * (1 - m[..., None]) + c * m[..., None]
    result = Image.fromarray(np.clip(out + 0.5, 0, 255).astype(np.uint8), "RGB")
    result.putalpha(base.getchannel("A"))
    return result


# --- Run ----------------------------------------------------------------------------------


class Run:
    def __init__(self, args):
        self.args = args
        self.dir = os.path.abspath(args.dir)
        self.art = os.path.join(self.dir, "art")
        self.lock = threading.Lock()
        self.stop = threading.Event()
        self.state_path = os.path.join(self.dir, "state.json")
        self.state = {"faces": {}, "quota": None, "paused": False}
        if os.path.exists(self.state_path):
            with open(self.state_path) as f:
                self.state = json.load(f)
        with open(os.path.join(self.dir, "selection.json")) as f:
            selection = json.load(f)
        self.faces = selection["faces"]
        self.references = selection["references"]
        self.boxes = {}

    def log(self, message):
        line = time.strftime("%Y-%m-%d %H:%M:%S ") + message
        with self.lock, open(os.path.join(self.dir, "log.txt"), "a") as f:
            f.write(line + "\n")
        print(line, flush=True)

    def save(self):
        tmp = self.state_path + ".tmp"
        with open(tmp, "w") as f:
            json.dump(self.state, f, indent=1)
        os.replace(tmp, self.state_path)

    def reference(self, face):
        return self.references.get(f"{face['member']}_{face['width']}x{face['height']}")

    def box(self, face, base=None, orig=None, painted=None):
        if face.get("member") is None:  # another character: from where the painting changed
            return painted_box(base, orig, painted)
        key = (face["member"], face["width"], face["height"])
        if key not in self.boxes:
            self.boxes[key] = mouth_box(self.reference(face), self.args.extracted)
        return self.boxes[key]

    def face(self, face):
        args = self.args
        if self.stop.is_set():
            return None
        name = art_name(face)
        work = os.path.join(self.dir, "work", name.rsplit(".", 1)[0])
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        record = {"texture": face["texture"], "attempts": []}
        raw = os.path.join(self.dir, "raw", name)
        try:
            base, orig = base_image(face, args.pack, args.esrgan, args.extracted)
            record["base_identity"] = base_identity(face, args.pack)
            if os.path.exists(os.path.join(self.art, name)):
                os.remove(os.path.join(self.art, name))  # made over another base: never show it
            if os.path.exists(raw):
                # Painted before over another base (the pack face was repainted): blend the
                # kept painting over the new base if it still lines up.
                painted = Image.open(raw).convert("RGB").resize(base.size, Image.LANCZOS)
                box = self.box(face, base, orig, painted)
                numbers, fails = check(base, orig, painted, box) if box else ({}, ["no mouth found"])
                record["attempts"].append({"attempt": 0, "check": numbers, "fails": fails, "seconds": 0})
                if not fails:
                    composite(base, painted, box, base.width / orig.width).save(
                        os.path.join(self.art, name))
                    record["method"] = "blended over a new base"
                    record["status"] = "done"
                    return record
            record["base"] = "pack" if args.pack and os.path.exists(os.path.join(args.pack, face["lookup"])) \
                else "upscale"
            base.save(os.path.join(work, "face.png"))
            images = ["face.png"]
            reference = self.reference(face)
            if reference:
                left, _ = base_image(reference["neutral"], args.pack, args.esrgan, args.extracted)
                right, _ = base_image(reference["open"], args.pack, args.esrgan, args.extracted)
                sheet = Image.new("RGBA", (left.width + right.width, max(left.height, right.height)))
                sheet.paste(left, (0, 0))
                sheet.paste(right, (left.width, 0))
                sheet.save(os.path.join(work, "reference.png"))
                images.append("reference.png")
            def prompt(member):
                return PROMPT.format(
                    name=face["texture"], member=member, w=face["width"], h=face["height"],
                    reference_line=REFERENCE_LINE if reference else "",
                    open_amount="the reference's open mouth" if reference else "a lightly open mouth in conversation",
                    style_hint="; match the reference's open mouth" if reference else "")
            for attempt in (1, 2):
                if self.stop.is_set() and attempt == 1:
                    return None
                if attempt == 1:
                    text = prompt(who(face))
                elif record["attempts"][-1]["fails"] == ["filtered"]:
                    # The image tool's safety filter refused Mao's face while his twin Jao's,
                    # nearly the same picture, passed: the name was the trigger. Retry
                    # without it (docs/lessons-learned.md).
                    text = prompt("this character")
                else:
                    text = prompt(who(face)) + RETRY_NOTE.format(
                        fails=", ".join(record["attempts"][-1]["fails"]))
                candidate = os.path.join(work, "result.png")
                if os.path.exists(candidate):
                    os.remove(candidate)
                seconds, quota, usage, message = repaint.codex(work, text, args.model, args.effort,
                                                               args.delete_threads, images)
                info = {"attempt": attempt, "seconds": round(seconds), "quota": quota and quota[0]}
                if quota is not None:
                    self.state["quota"] = quota[0]
                if not os.path.exists(candidate):
                    filtered = bool(message and repaint.FILTERED.search(message))
                    info["fails"] = ["filtered" if filtered else "no output"]
                    info["codex"] = message
                    record["attempts"].append(info)
                    if filtered and attempt == 2:
                        break
                    continue
                painted = Image.open(candidate).convert("RGB").resize(base.size, Image.LANCZOS)
                box = self.box(face, base, orig, painted)
                if box is None:
                    info["check"], info["fails"] = {}, ["no mouth found"]
                else:
                    info["check"], info["fails"] = check(base, orig, painted, box)
                record["attempts"].append(info)
                if not info["fails"]:
                    composite(base, painted, box, base.width / orig.width).save(os.path.join(self.art, name))
                    os.makedirs(os.path.dirname(raw), exist_ok=True)
                    shutil.copy(candidate, raw)
                    record["method"] = "painted" if attempt == 1 else "painted (retry)"
                    break
            if "method" not in record:
                if all(a["fails"] == ["no output"] for a in record["attempts"]):
                    raise RuntimeError("Codex produced no image in any attempt")  # try again next run
                record["method"] = "left out"  # this face stays still
                if args.keep_failures:
                    os.makedirs(os.path.join(self.dir, "failed"), exist_ok=True)
                    shutil.copy(os.path.join(work, "result.png") if os.path.exists(
                        os.path.join(work, "result.png")) else os.path.join(work, "face.png"),
                        os.path.join(self.dir, "failed", name))
            record["status"] = "done"
        except Exception as e:  # one bad face must not stop the run
            record["status"] = "error"
            record["error"] = repr(e)[:300]
        finally:
            shutil.rmtree(work, ignore_errors=True)
        return record

    def run(self):
        args = self.args
        signal.signal(signal.SIGTERM, lambda *_: self.stop.set())
        def current(f):
            record = self.state["faces"].get(art_name(f), {})
            if record.get("status") != "done":
                return False
            if record.get("method") == "left out":
                return True
            # Painted over this base, and its art is in place (a copied state.json may
            # say done for art that isn't): otherwise blend the kept painting again.
            return (record.get("base_identity") == base_identity(f, args.pack) and
                    os.path.exists(os.path.join(self.art, art_name(f))))

        todo = [f for f in self.faces if not current(f)]
        if args.only:
            only = set(args.only.split(","))
            todo = [f for f in todo if f["texture"] in only or art_name(f) in only]
        if args.limit:
            todo = todo[:args.limit]
        probe = repaint.quota_probe()
        if probe is not None:
            self.state["quota"] = probe[0]
            if probe[0] >= args.quota_stop:
                self.log(f"not started: the weekly Codex quota is at {probe[0]}% (stop at {args.quota_stop}%)")
                return
        os.makedirs(self.art, exist_ok=True)
        self.state["paused"] = False
        self.log(f"run: {len(todo)} faces; {args.workers} workers; {args.model} {args.effort}; "
                 f"stop at {args.quota_stop}% of the weekly quota")
        count = 0
        with concurrent.futures.ThreadPoolExecutor(args.workers) as pool:
            futures = {pool.submit(self.face, f): f for f in todo}
            for future in concurrent.futures.as_completed(futures):
                face, record = futures[future], future.result()
                if record is None:
                    continue
                count += 1
                with self.lock:
                    self.state["faces"][art_name(face)] = record
                    self.save()
                last = record["attempts"][-1] if record["attempts"] else {}
                self.log(f"{count}/{len(todo)} {face['texture']} {record['status']} {record.get('method', '')} "
                         f"fails={','.join(last.get('fails', [])) or '-'} quota={self.state['quota']}% "
                         f"{record.get('error', '')}")
                free = shutil.disk_usage(self.dir).free / (1 << 30)
                reason = None
                if self.state["quota"] is not None and self.state["quota"] >= args.quota_stop:
                    reason = f"the weekly Codex quota is at {self.state['quota']}% (stop at {args.quota_stop}%)"
                elif free < args.disk_min:
                    reason = f"{free:.1f} GB free (stop under {args.disk_min} GB)"
                if reason and not self.stop.is_set():
                    self.stop.set()
                    self.state["paused"] = reason
                    self.log(f"PAUSED: {reason}")
                self.write_status()
        self.save()
        self.write_status()

    def write_status(self):
        methods = {}
        for record in self.state["faces"].values():
            key = record.get("method", record["status"]) if record["status"] == "done" else record["status"]
            methods[key] = methods.get(key, 0) + 1
        done = sum(1 for f in self.faces if self.state["faces"].get(art_name(f), {}).get("status") == "done")
        lines = [f"updated {time.strftime('%Y-%m-%d %H:%M:%S')}; paused: {self.state.get('paused') or 'no'}",
                 f"done {done} of {len(self.faces)}; {methods}",
                 f"weekly Codex quota {self.state['quota']}%, stop at {self.args.quota_stop}%"]
        tmp = os.path.join(self.dir, "status.txt.tmp")
        with open(tmp, "w") as f:
            f.write("\n".join(lines) + "\n")
        os.replace(tmp, os.path.join(self.dir, "status.txt"))


# --- Review -------------------------------------------------------------------------------


def command_sheet(args):
    with open(os.path.join(args.dir, "selection.json")) as f:
        selection = json.load(f)
    faces = [f for f in selection["faces"] if os.path.exists(os.path.join(args.dir, "art", art_name(f)))]
    if args.only:
        only = set(args.only.split(","))
        faces = [f for f in faces if f["texture"] in only]
    faces = faces[:args.limit] if args.limit else faces
    if not faces:
        print("no painted faces yet")
        return
    tile = 256
    rows = []
    for face in faces:
        base, _ = base_image(face, args.pack, args.esrgan, args.extracted)
        painted = Image.open(os.path.join(args.dir, "art", art_name(face))).convert("RGBA")
        base = base.resize((tile, tile), Image.LANCZOS)
        painted = painted.resize((tile, tile), Image.LANCZOS)
        box = mouth_box(selection["references"].get(f"{face['member']}_{face['width']}x{face['height']}"),
                        args.extracted)
        crop = (int(box[0] * tile), int(box[1] * tile), int(box[2] * tile), int(box[3] * tile))
        zoom = (tile, int(tile * (crop[3] - crop[1]) / max(1, crop[2] - crop[0])))
        row = Image.new("RGB", (tile * 4, max(tile, zoom[1]) + 20), (24, 24, 28))
        for k, image in enumerate((base, painted, base.crop(crop).resize(zoom, Image.LANCZOS),
                                   painted.crop(crop).resize(zoom, Image.LANCZOS))):
            row.paste(image.convert("RGB"), (k * tile, 20))
        ImageDraw.Draw(row).text((4, 4), f"{face['texture']} ({who(face)}): face, open, "
                                         f"mouth, open mouth", fill=(230, 230, 230))
        rows.append(row)
    sheet = Image.new("RGB", (tile * 4, sum(r.height for r in rows)), (24, 24, 28))
    y = 0
    for row in rows:
        sheet.paste(row, (0, y))
        y += row.height
    sheet.save(args.output, quality=90)
    print(f"{len(rows)} faces -> {args.output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("select")
    p.add_argument("--index", required=True)
    p.add_argument("--dir", required=True)
    p.add_argument("--sizes", default="128x128", help="face sizes to paint, comma-separated (field faces are 128x128)")
    p.add_argument("--names", help="other characters' faces: '<texture name> <speaker>' per line (speakers.py)")
    for name in ("run", "sheet"):
        p = sub.add_parser(name)
        p.add_argument("--dir", required=True)
        p.add_argument("--pack", help="the HD texture pack the faces are painted over (its images by lookup name)")
        p.add_argument("--extracted", default=repaint.EXTRACTED)
        p.add_argument("--esrgan", default=shutil.which("realesrgan-ncnn-vulkan"))
        p.add_argument("--only", help="texture names, comma-separated")
        p.add_argument("--limit", type=int)
        if name == "run":
            p.add_argument("--workers", type=int, default=3)
            p.add_argument("--quota-stop", type=float, default=80)
            p.add_argument("--disk-min", type=float, default=10)
            p.add_argument("--model", default="gpt-6.2-sol")
            p.add_argument("--effort", default="low")
            p.add_argument("--delete-threads", action="store_true", help="delete each run's Codex thread")
            p.add_argument("--keep-failures", action="store_true", help="keep failed paintings in <dir>/failed")
        else:
            p.add_argument("-o", "--output", default="mouths-sheet.webp")
    args = parser.parse_args()
    if args.command == "select":
        command_select(args)
    elif args.command == "run":
        Run(args).run()
    else:
        command_sheet(args)


if __name__ == "__main__":
    main()
