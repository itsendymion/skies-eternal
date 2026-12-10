# Title assets

`eternal-logo-master.png` is the Skies of Arcadia Eternal logo (the sapphire version),
Endymion's own art for the port, made with Codex on 2026-10-09. It is not from the disc.
This is the untouched master, 1875x839 RGBA, and the logo's permanent home; the dev
blog's logo is a downscale of it.

`eternal-logo-4k.png` (3750x1678) is the master at twice the size, made by
`tools/title/upscale_logo.py`: Codex's 2x redraws of six tiles of the master, used only
as fine detail over a 2x upscale of it, so the shapes and colours are the master's
(docs/title-logo.md, "The 4K logo").

`eternal-logo.png` is what the port draws. `tools/title/prepare_logo.py` makes it from
the 4K logo (trimmed, centred on the title logo frame's 618:263 aspect, scaled to the
frame's width in a 4K window, 2784 pixels, with colour bled into transparent pixels).
The intro's textures in `intro/` come from it too (`tools/title/prepare_intro.py`). The build compiles it into the port (`cmake/EmbedFile.cmake`).
