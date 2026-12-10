# 0024: Field scripts in Lua compile to the game's bytecode

Status: accepted (2026-11-18)

The field scripts (`.sct`: cutscenes, conversations, ship-battle turns) are to be
converted to Lua like the enemy scripts (decision [0023](0023-scripting-language.md)).
[docs/design/field-scripts.md](../design/field-scripts.md) weighs two ways to run them:
compiling the Lua to the game's own instruction words at load, or running the Lua live as
coroutines that drive the retail command handlers. Endymion chose the first on
2026-11-18.

**Decision:**

1. **A converted field script is Lua in a subset the port compiles to the game's
   bytecode** when `field_script_load` reads the script, before the byte-order
   conversion. The retail interpreter (`field_script_runtime_tick`, `script_command_parse`
   and the handlers) runs it unchanged, so the tick timing, chaining, delayed commands,
   waits and saves stay the game's.
2. **Exactness is proven at extraction, for every file**: the decompiled Lua is compiled
   back and compared with the disc's script in a normal form (the instructions every entry
   reaches, in flow order, with operands, expressions, targets and messages by name).
   `--verify-scripts` repeats it; unit tests on made-up scripts run in `tools/checks.sh`.
3. **The rules of decision 0023 hold**: the player's own disc is converted on their
   machine, no retail byte in git, named constants (flags, objects, files, songs, sounds,
   messages) and never quoted-string references; message text lives in per-script text
   tables, the one place strings belong.
4. **Full Lua only through one port-added command** (`lua(fn, ...)`), run in the enemy
   scripts' sandbox, for what the bytecode cannot express.
