# 0043: Integer division by zero gives the GameCube's result on x86-64

Status: accepted (Endymion, 2026-12-11)

The Gekko's `divw` and `divwu` never trap. Divided by zero, or `INT_MIN` by -1, `divw`
leaves -1 when the dividend is negative and 0 otherwise, and `divwu` leaves 0 (Dolphin's
interpreter, `Interpreter::divwx` and `divwux`). CodeWarrior computes a remainder as
`a - (a / b) * b`, so a remainder by zero comes out as the dividend. Retail relies on
this without knowing it: it divides by counts and durations from its data that can be 0.
porting rules lists several (fn_80088E4C, fn_801298E8, fn_8014ED5C, fn_80156588,
fn_801DDAB0, the PickAnySlot fallbacks), and the Antonio boss's rising particles
(`battle_command_rising_particles_task`, `opacity / config->fade_out`) take one with a
fade_out of 0, which crashed the Windows build at frame 28,907 of a new game
(0xC0000094) on Endymion's Plex PC.

arm64 (the Mac, Android) does not trap either: its `sdiv` and `udiv` give 0, so the Mac
build carried on, differing from the console only for a negative dividend. x86-64 raises
a divide error, which kills the game on Windows and on Linux (SIGFPE), the Steam Deck
included.

**Decision:** on x86-64 the port catches the divide error and gives the Gekko's result.
`src/host/divide.c` (a vectored exception handler on Windows, limited to the executable's
own code; a SIGFPE handler on Linux) decodes the faulting `div` or `idiv` (8, 16, 32 or 64 bits,
register or memory divisor), reads the divisor to tell a zero from the `MIN / -1`
overflow, writes the quotient and remainder the Gekko sequence would leave into the
registers the instruction writes (AL and AH, AX and DX, or EAX/RAX and EDX/RDX), steps over
the instruction and logs the address once. clang divides two `s16` or `u8` values with
the narrow forms (the Antonio crash was a 16-bit `idiv`; the Windows build has 41 of
them); the Gekko divides those as 32-bit values, so a narrow overflow such as
`-32768 / -1` gives the low bits of the 32-bit result. Anything else, or a form it
does not decode, crashes as before.

**Why not guard each division:** about 315 integer divisions in the game's code have a
divisor that is not a constant, and nothing tells which can be 0 short of running every
path. A guard written into the source changes what the source says retail does, and
needs a porting rules citation at each site; the handler defines the one behaviour once,
for every site, at the cost of a fault and a few hundred cycles when it happens.
Divisions the port reaches often with a zero divisor can still get a guard in the source,
which also makes the Mac agree with the console for a negative dividend.

**Consequences:** the Windows and Linux builds no longer die on a retail division by
zero; each one logs `skies::divide` with its address once, which the crash report's
symbol file names. log.c leaves SIGFPE to the handler.
