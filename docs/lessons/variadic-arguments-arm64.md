# Variadic arguments on Apple arm64: fn_802182F4 and fn_80157530

**Rule:** a function its callers declare variadic must be defined variadic, with every
argument the callers pass as variadic read through `va_arg`. On PowerPC a named and a
variadic argument travel in the same registers, so the decomp's mismatches never
mattered. Apple's arm64 ABI passes every variadic argument on the stack, so a definition
that names an argument its callers pass variadically reads a register nobody set.

## Why Apple arm64 differs

The PowerPC EABI puts the first integer arguments in r3..r10 whether they are named or
variadic. The standard arm64 procedure call standard does the same with x0..x7, but
Apple's arm64 ABI departs from it: every argument after the last named one goes on the
stack. A callee that declares a parameter where its callers
pass a variadic argument reads that parameter from a register, while the value sits on
the stack.

## fn_802182F4: the music request

**Symptom.** A crash after Antonio's scene (PR #41): fn_80218678 dereferenced a null
table.

**Cause.** fn_802182F4's variadic arguments are (kind, mode) pairs, passed as int, the
first pair included. The decomp names the first pair (`s8 kind, s8 mode, ...`), but
every caller (fn_80009874, fn_8007D42C, fn_80097720) declares
`fn_802182F4(s32, s32, ...)`. The definition read the first pair from registers the
callers never set: a kind of 0x20 from x2, which indexed past the 13-entry track table.

**Fix.** The override takes the callers' prototype and reads the first pair with
`va_arg` too, narrowing each to s8 as the PowerPC callee did (decision 0013). CodeWarrior's
varargs (`__builtin_va_info`, `__va_arg`) are replaced by `<stdarg.h>`.

## fn_80157530: the ship-battle diagnostic

**Cause.** The decomp took the format as an `int` and declared the formatter fn_8025CB24
as `(char *format, ...)`. Its callers (fn_8014BD90, fn_80155DB4) pass a `char *` format,
which an `int` cuts to 32 bits on the host. And the formatter is sprintf,
`(char *destination, const char *format, ...)` in the bridge: with the format among the
variadic arguments, Apple's arm64 ABI passes it on the stack while sprintf reads it from
a register.

**Fix.** The override takes the callers' prototype and calls sprintf as its sibling
fn_8015757C does. The first time (while lbl_80347008 is null) it points lbl_80347008 at
the 0x100-byte buffer lbl_80306C98 and formats the two values into it.

## Related

- The same ABI packs stack-passed arguments (after the eighth integer one) at their
  natural size, so changing a callee's parameter types moves the arguments its callers
  put on the stack. `tools/port/prototypes.py` checks stack-passed parameters.
- A variadic call that leaves out an argument reads whatever the console's register
  held: [retail-format-missing-argument.md](retail-format-missing-argument.md).
