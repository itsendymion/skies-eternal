#!/usr/bin/env python3
"""A memory card's files to the Vita and back.

  card.py send FOLDER NAME     FOLDER/USA/Card A/*.gci to ux0:/data/skies-game/NAME (--card-dir there)
  card.py fetch NAME FOLDER    back
"""
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "vita-gles"))
import vita  # noqa: E402

INNER = "USA/Card A"
what, a, b = sys.argv[1:]
if what == "send":
    place = f"ux0:/data/skies-game/{b}"
    ftp = vita.files()
    for path in (place, f"{place}/USA", f"{place}/{INNER}"):
        try:
            ftp.mkd(path)
        except vita.ftplib.Error:
            pass
    ftp.close()
    for file in sorted((pathlib.Path(a) / INNER).glob("*.gci")):
        vita.put(file, f"{place}/{INNER}/{file.name}")
        print("sent", file.name)
else:
    place, out = f"ux0:/data/skies-game/{a}/{INNER}", pathlib.Path(b) / INNER
    out.mkdir(parents=True, exist_ok=True)
    ftp = vita.files()
    ftp.cwd(place)
    names = [line.split(None, 8)[8] for line in (lambda l: (ftp.retrlines("LIST", l.append), l)[1])([]) if line.endswith(".gci")]
    ftp.close()
    for name in names:
        (out / name).write_bytes(vita.get(f"{place}/{name}") or b"")
        print("fetched", name)
