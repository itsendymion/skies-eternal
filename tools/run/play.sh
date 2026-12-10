#!/bin/zsh
# Plays the newest port build with the play-session flags, so a session never runs a
# stale build from an old worktree.
#
#     tools/run/play.sh [--cheat FILE]... [--launcher] [extra skies-eternal arguments...]
#
# --launcher opens the launcher (docs/launcher.md) over these flags: the ones play.sh
# passes show locked, the rest come from the launcher's saved settings, and the flags it
# chose are added to the session's argsN.txt so the session replays the same way.
#
# The build is the most recently built skies-eternal under ~/projects/skies-eternal
# (the main checkout and every .claude/worktrees/*), leaving out ASan, coverage and
# debug builds (names with asan, cov, debug or dbg). It prints which build and branch it picked.
#
# The play folder (SKIES_PLAY, default ~/projects/skies-play) holds the memory card
# (card/) and the recordings. Each session records to the next free padN.txt and
# posN.txt there, what happened in the game to eventsN.txt (--trace-events, so the
# session turns into a route with tools/routes/extract.py: docs/routes.md), with a
# copy of the card as the session started (cardN), so a relaunch never overwrites an
# earlier session, and a copy after every save (cardN-saves).

ROOT=${SKIES_ROOT:-$HOME/projects/skies-eternal}
PLAY=${SKIES_PLAY:-$HOME/projects/skies-play}
DISC=${SKIES_DISC:-$HOME/projects/skiesrebuilt-direct/Skies of Arcadia Legends (USA).rvz}
FONT=${SKIES_FONT:-$ROOT/font_western.bin}
DCMUSIC=${SKIES_DCMUSIC:-$HOME/projects/skies-dreamcast/dcmusic}

newest=""
newest_time=0
for binary in $ROOT/build/*/skies-eternal(N) $ROOT/.claude/worktrees/*/build/*/skies-eternal(N); do
    case ${binary:h:t} in
        *asan*|*cov*|*trace*|*debug*|*dbg*) continue ;;
    esac
    time=$(stat -f %m "$binary")
    if (( time > newest_time )); then
        newest=$binary
        newest_time=$time
    fi
done
if [[ -z $newest ]]; then
    print -u2 "play.sh: no skies-eternal build under $ROOT"
    exit 1
fi
if [[ ! -d $PLAY/card ]]; then
    print -u2 "play.sh: no memory card folder at $PLAY/card (set SKIES_PLAY)"
    exit 1
fi

checkout=${newest:h:h:h}
branch=$(git -C "$checkout" branch --show-current 2>/dev/null)
n=2 # the first session's recording is pad.txt
for recording in $PLAY/pad<->.txt(N); do
    number=${${recording:t}//[^0-9]/}
    (( number >= n )) && n=$(( number + 1 ))
done
print "play.sh: $newest"
print "play.sh: branch ${branch:-?}, built $(date -r $newest_time '+%Y-%m-%d %H:%M')"
print "play.sh: recording to $PLAY/pad$n.txt, pos$n.txt, seeds$n.txt and events$n.txt"

# The card as the session found it, so the session replays from the same saves even
# after it saves over them (--replay-pad padN.txt --cheat cheatN.txt --card-dir a copy).
rm -rf "$PLAY/card$n" && cp -R "$PLAY/card" "$PLAY/card$n" || exit 1

cd "$checkout" || exit 1

# The port takes one --cheat file: the infinite-gold cheat and any --cheat files given
# here go into one, saved with the session's recordings (replay with it). Random
# battles start off (--no-encounters); the cheats menu (L + R + Start) turns them on.
cheats=(tools/routes/infinite-gold.cheat)
rest=()
launcher=()
while (( $# > 0 )); do
    if [[ $1 == --cheat && $# -ge 2 ]]; then
        cheats+=("$2")
        shift 2
    elif [[ $1 == --launcher ]]; then
        launcher=(--launcher --launcher-record "$PLAY/args$n.txt")
        shift
    else
        rest+=("$1")
        shift
    fi
done
cat "${cheats[@]}" > "$PLAY/cheat$n.txt" || exit 1
print "play.sh: cheats ${cheats[*]}"
# The flags that change how the session plays, for replaying it the same way
# (--replay-pad padN.txt --cheat cheatN.txt $(cat argsN.txt) --card-dir a copy of cardN).
print -- "--easy-battles --no-encounters --retail-disc-polls ${rest[*]}" > "$PLAY/args$n.txt" || exit 1

# Every save also goes to card$n-saves/<frame>-<time>/, a copy of the whole card taken
# once its files stop changing, so any save made during the session can be loaded
# again later. <frame> is the last input the recording holds by then: about where the
# session was when it saved.
saves="$PLAY/card$n-saves"
backup_saves() {
    local last="" settled=""
    while sleep 3; do
        local now=$(stat -f '%N %m %z' "$PLAY/card"/*/*/*.gci(N) 2>/dev/null)
        if [[ $now != $last ]]; then
            last=$now
            settled=""
        elif [[ -z $settled ]]; then
            settled=1
            [[ -n $first ]] && { first=""; continue; }
            local frame=$(tail -1 "$PLAY/pad$n.txt" 2>/dev/null | cut -d' ' -f1)
            local dir="$saves/${frame:-0}-$(date +%H%M%S)"
            mkdir -p "$saves" && cp -R "$PLAY/card" "$dir" && print "play.sh: card saved to $dir"
        fi
    done
}
first=1 backup_saves &
watcher=$!
trap 'kill $watcher 2>/dev/null' EXIT INT TERM

"$newest" --disc "$DISC" --font "$FONT" --fast --pace --save-anywhere --easy-battles --no-encounters \
    --retail-disc-polls \
    --dreamcast-music "$DCMUSIC" --card-dir "$PLAY/card" \
    --record-pad "$PLAY/pad$n.txt" --trace-pos "$PLAY/pos$n.txt" --trace-seeds "$PLAY/seeds$n.txt" \
    --trace-events "$PLAY/events$n.txt" \
    --cheat "$PLAY/cheat$n.txt" "${rest[@]}" "${launcher[@]}"
