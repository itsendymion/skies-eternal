# How the game works

What we have learned about how Skies of Arcadia Legends works, written as we find it
by running the port and reading the decomp. One file per topic.

This is the "how does it do that?" companion to two other records:

- the decomp's per-function decompiled source (`md` and
  skiesrebuilt-direct), which describe functions one at a time;
- [lessons-learned.md](../lessons-learned.md), which records what went wrong on our
  side and how we found it.

These pages describe the game itself, and should be a good read for anyone curious
about it. Each claim says where it comes from: a run of the port, a disc file, or the
decomp (with the function). Technical reference for the port's own code stays next to
that code (for example [docs/audio.md](../audio.md)).

| Topic | What's in it |
|---|---|
| [Audio](audio.md) | How the music is stored and played, how boss battles change their music with the fight, and how the GameCube music relates to the Dreamcast original. |
| [Tasks and actors](tasks-and-actors.md) | The task scheduler nearly everything runs on, and the actor record behind every object in a scene. |
| [Ladders, ropes, the diving suit and doors](moving-around.md) | The player's action states and which handler plays each part of a climb, how a ladder rung moves Vyse by its motion, ropes, why the diving suit is slow (its variant row halves his speed and steps), and where the time goes at a door or an exit. |
| [Field collision](field-collision.md) | Where Vyse can walk: floors without walls, the footprint test, meshes and their neighbours (how a bridge stays a bridge), and object volumes. |
| [Shops](shops.md) | How a shop is entered, what the Buy and Sell screens show, and where their layouts live. |
| [Ship battles](ship-battles.md) | How a ship battle starts, where the hulls, presets and spirit live, what a turn does, and the rules under the grid: cards, the four cannon timings, the bars on each round, damage and the clock. |
| [Lighting](lighting.md) | How a model is lit: the Ninja library's colour-channel presets, the light bank, what the cel-shading option changes, and how the game paints its glows. |
| [Skies](skies.md) | How the sky is drawn: a few big models round the camera, the frame's first quad, and the field's replayed display lists. |
| [The world map](world-map.md) | How big the world is (92 seconds across), what stops the ship, the cloud walls (storm objects on a grid that travels with the ship) and how they fade, how the sky, fog, clouds and light are blended from seven regional skies, the Z menu's shared texture, how a discovery is found and presented, and the ships that hunt the player (territory, turn limit, warning blip, contact). |
| [Random encounters](random-encounters.md) | When a battle can start (only while moving, on zoned floor), how the chance climbs, how the enemies are picked, the world map's extra rules, and the first strikes and ambushes rolled from the lead character's level. |
| [Battles](battles.md) | What a round is made of: the ten phases, the seven commands and their handlers (a failed Run is a Guard), how Quick sorts the turn order, the hidden 9 by 9 board, the steps of a sword swing, hit and damage rules, where Spirit comes from and how enemies can see it, why weapon colours at victory train the whole party, the targeting codes, how a spell is staged as a list of timed commands, and enemy scripts. |
| [Mt. Kazai](mt-kazai.md) | The Yafutoma dungeon: its route and encounter zones (none under water), the Damyun spell's magenta screen, how its boss is reached, the boss's moves and what Steelskin and Sacrulen look like, and why two runs of the same fight show it from different sides. |
| [Yafutoma and the Armada](yafutoma-armada.md) | Session 37's stretch: the route numbers, the six scripted battles with their events and stages, what the Tenkou, Red Guards and Muraji do, the Draco and Bluheim ship battles (Blue Winds), and what tripped the tests here. |
| [Crescent Isle, Alania and Glacia](glacia.md) | Sessions 38 and 39: the route numbers, Glacia's encounter table and spells, what Quake's flashing room is (and why two pictures of it disagree), Zivilyn Bane, the Alania ship battle, and how to compare Glacia's battles with Dolphin from a save. |
| [Veltarn, the Dark Rift and the fortress](dark-rift-fortress.md) | Session 40: the route numbers, Veltarn's moves, the cave's deck battles and Veligar, the Giant Looper that flees, the fortress's Elite Guards, why the upper sky has no random battles, and what tripped the tests here. |
| [The Deep Sky, De Loco, the Raja and the Shadows](deep-sky.md) | Session 41: the route numbers, the Deep Sky's sonar grid and why it has no random battles, the Chameleon (two parts), the Raja that flees and comes back, the Blackbeard, the Shadows on burning Crescent Isle, and how to follow this session in Dolphin (the random chain, the save). |
| [Valua, the Hydra, Soltis and the end](soltis-and-the-end.md) | Sessions 43 and 44, the last of the first playthrough: the route numbers to the credits, Vigoro, the guardian machine, the Hydra Elites (and why Electrulen goes black), Galcian, the armada and Gadianos ship battles, the Banes, Ramirez, Zelos, why one floor of Soltis has no battles, and how to compare a late boss with Dolphin from a save. |
| [Faces](faces.md) | Why nobody's mouth moves: each face is one painted texture, how a scene swaps expressions once per line, the party's face names, and the battle faces. |
| [Loading a save](loading-a-save.md) | Where Vyse stands after a load (the scene's load branch, not the saved pose), the floor slot retail's saves never fill, and why a spot's camera, colour and lights come from the way there. |

Add a topic file (graphics, battle system, field, menus, ...) the first time there is
something to say about it, and list it here.
