# The world map's encounter table: a retail format string missing its argument

**Rule:** a variadic call that leaves out an argument reads a register on the console.
Find out what that register held at the call in Dolphin, and pass that value
explicitly.

## Symptom

The port crashed as the world map opened (port frame 34520) in fn_800C1A50, reading the
encounter table at address 0x79C: lbl_80346D24 was NULL.

## Cause

fn_800C24CC loads a field map's encounter files: the .ect (encounter rates,
lbl_80346D24) and the .enp (enemy records and formations, lbl_80346D20). Off the world
map it builds the paths from the map's route number and letter ("%sa%03d%c.ect"). On
the world map (route 0x63) retail formats the path as "%sa%03da.ect" and passes only
the `%s` argument. On the console `%03d` takes r6, which holds the route, left there by
the code before the call, so retail loads a099a.ect. On the host the format read
garbage, no file matched, nothing was loaded, and fn_800C1A50 read the missing table.

This is undefined behaviour in retail that happens to work.

## How it was found

The crash named fn_800C1A50 and a null lbl_80346D24. In Dolphin, a breakpoint on
fn_8025CB24 (the formatter) with LR 0x800C2564 (the call in fn_800C24CC) showed
r6 = 0x00000063, and the file loaded was a099a.ect (at 0x80EB79E0, frame 34541).

## Fix

The override passes the route explicitly, so on the world map it loads the containers
a099a.ect and a099a_ep.enp, as retail does. It cites porting rules "Retail bugs the
port must handle".

## Related

[variadic-arguments-arm64.md](variadic-arguments-arm64.md): the other way a variadic
call breaks on the host.
