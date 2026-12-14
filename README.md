<p align="center">
  <img src="docs/logo.svg" alt="Keepsake" width="160">
</p>

<p align="center">
  <a href="https://github.com/ewanc26/keepsake/actions/workflows/ci.yml"><img src="https://github.com/ewanc26/keepsake/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/ewanc26/keepsake?label=licence" alt="Licence"></a>
  <a href="https://github.com/sponsors/ewanc26"><img src="https://img.shields.io/github/sponsors/ewanc26?logo=githubsponsors&logoColor=white&label=sponsors" alt="Sponsor"></a>
</p>

# Keepsake

A text-based RPG in C++ where your AT Protocol DID is the save file.

> Independent project; see the [trademark notice](TRADEMARKS.md).

## Status

The local game (eighteen rooms across the keep, including its watchtower
and a vestry hidden behind the chapel altar, the crypt beneath it with its
Wall of Names, a side-passage spider den, and a final descent into the
Abyss; two NPCs; four enemies plus three bosses; three linked quests, one
side quest and one secret side quest) is fully playable offline.
The last boss, the Nameless Thing, can be talked down instead of fought:
its dialogue tree resolves that quest and hands over its reward peacefully,
or (declining, or attacking outright) the same quest resolves through
combat instead, with the same reward as loot either way. Both paths set the
quest's flag, and each also records how it ended, which the Abyss and the
Watcher remember. Signed in, the same
character sheet and quest progress live as `click.croft.rpg.*` records in
your own PDS, and each quest's completion — however it resolved — broadcasts
a verifiable achievement plus a world event other players' clients could
someday react to. See [Roadmap](#roadmap) for exactly what's built, what's
verified against live infrastructure, and what's designed but not yet wired
up.

## Concept

You came because of the letter — everyone does. It's waiting under a stone
in the gatehouse, and it explains the game in one page: the keep's
"keepsake" is a locket of the old make, the kind that *remembers names*. It
wasn't stolen for its silver; it was carried off by something that lost its
own name before your grandparents were born and has decided it is finished
with being the only thing the world doesn't remember. And a line of
characters has been cut over the gate — your characters, whether you
arrived signed-in or nameless, there before you were. That mark is your
claim on this place, the name of your save file made narrative — and
teaching it to the locket is your protection and, the letter warns, your
whole danger: *do not let the thing below learn it first. It will begin
politely.*

So: a `wf`-flavoured text adventure through a small, ruined keep — and,
once you clear it, the crypt buried beneath it, and beneath that, whatever
the crypt's own guardian was itself guarding — rooms, NPCs, three bosses, a
three-part descent chasing the locket to the thing that wants it, an
optional side quest in the watchtower (a crow has folded itself over the
keep's bell and won't be argued off; the Watcher will tell you about it if
you ask what else needs looking at). The ending isn't fixed: the last boss
can be reasoned with as easily as fought, and the game reacts to whichever
the player chooses rather than funneling both toward one outcome. Signed
in, your character sheet and quest progress are ordinary records in your
own PDS repo — the game follows your DID to any machine you sign into, and
no Keepsake server ever needs to exist. Defeating (or, for the last one,
talking down) a boss writes a `click.croft.rpg.achievement` record
(verifiable by anyone, directly from your repo) and an event record
broadcasting it over the firehose — the beginning of a shared world where
other players' actions could someday ripple into yours.

## Identity

Every persistent thing in Keepsake — the save file's location, the
character's `worldSeed`, and (once signed in) the AT Protocol repo a save
syncs to — is keyed off one value: `identity::key()`. Nothing downstream
chooses its own naming scheme independently of it. Signed out, that value is
a locally generated stand-in (`local:<16 hex chars>`, persisted at
`.../keepsake/identity`) — clearly not a DID, and never sent anywhere.
Signed in, `key()` reads the DID straight out of the persisted OAuth session
(no network call needed) — every module that already keyed off it needed no
further change. See `src/identity/identity.hpp`.

The character's `worldSeed` is not an ad-hoc hash. It is the documented,
versioned derivation

```
seed(version, key, aspect) = SHA-256( be64(version) || UTF-8(key) || UTF-8(aspect) )
```

written as lowercase hex, with the version integer first so a changed rule
can only fork a world, never silently reinterpret an existing one. Version 1
is current and derives the `world` aspect at character creation; characters
created before it carry `derivationVersion` 0, the legacy FNV-1a identity
hash, and keep their stored seed. `keepsake seeds [did]` prints the version,
the identity and the seeds for the documented aspects, so a bug report can
name the exact values. Bumping the derivation version is a deliberate world
fork: existing characters keep their seed, new ones grow a different world.

## Requirements

- A C++23 compiler (Apple Clang, GCC ≥ 13, or Clang ≥ 16)
- CMake ≥ 3.20
- Nothing else to install by hand: with `KEEPSAKE_WITH_WOLFRAM=ON` (the
  default), configure fetches wolfram pinned to the `v0.45.0` release tag via
  CMake's FetchContent.

## Build

```bash
cmake -S . -B build
cmake --build build
```

Pass `-DKEEPSAKE_WITH_WOLFRAM=OFF` for a dependency-free, local-only build.

Every build is stamped at configure time (see
[CHANGELOG.md](CHANGELOG.md)) with the project version and a 6-character
short-SHA build id — `keepsake version` prints what any given binary is.

## Play

```bash
./build/keepsake                        # play — synced if signed in, local otherwise
./build/keepsake play --offline          # play from this device's local save only
./build/keepsake offline                 # the same, as a single command
./build/keepsake export <path>           # write a portable character bundle
./build/keepsake import <path>           # load a bundle into this account (--force replaces)
./build/keepsake login <handle-or-did>   # sign in with your AT Protocol handle
./build/keepsake whoami                  # show the signed-in DID, if any
./build/keepsake logout                  # forget the saved session
./build/keepsake events                  # watch the firehose for other players' world events
./build/keepsake npcs on                 # show accounts you follow as in-world mentions
./build/keepsake npcs off
./build/keepsake version             # print the version and build id
```

`login` prints an authorization URL, opens your browser at it, and waits for
the redirect — approve it there, the same as signing into any AT Protocol
app.

In-game commands:

| Command | Effect |
|---|---|
| `look` | Describe the current location |
| `examine <thing>` / `x` | Look closely at a detail of the room, an item, an NPC or an enemy |
| `search` | Search the room for something hidden; some rooms hide a find, and each turns up once |
| `go <direction>` | Move through an exit (e.g. `go north`) |
| `take <item>` | Pick up an item from the current location |
| `use <item>` | Consume or apply an item from your inventory |
| `combine <item> with <item>` | Join two items that belong together |
| `talk <npc>` | Start a dialogue with an NPC present |
| `attack` | Fight the enemy present at the current location |
| `inventory` / `i` | List carried items |
| `stats` | Show level, HP, XP, attack, defense |
| `quests` | List known quest flags and their state |
| `save` | Write the current character and progress to disk (or your PDS, if signed in) |
| `help` | List commands |
| `quit` | Save and exit |

Rooms read differently as the story moves on and as you spend time in them.
That state is ordinary progress flags (`seen.`, `again.` and `known.` per
room, `found.` for search finds, `ending.` for how the last boss ended), so
older saves load unchanged and need no migration.

(Some items are readable — journal pages, inscriptions, the sorts of thing
the seed decides whether your world contains; `use` reads one aloud, and
it stays with you to re-read.)

Signed out, progress saves to
`$XDG_DATA_HOME/keepsake/saves/<identity-hash>.json` (falling back to
`$HOME/.local/share/keepsake/...`). Signed in, it saves to
`click.croft.rpg.character`/`.progress` in your own PDS instead — see
[Identity](#identity).

Saves carry a `schemaVersion`. Older saves migrate forward on load through
one ordered table (`src/save/schema.hpp`), and a save written by a newer
Keepsake is refused with a message rather than being overwritten.

## Moving a character

`keepsake export <path>` writes a portable JSON bundle: the character and
progress records at their schema version, the `worldSeed`, and the quest
flags that make up the local world state. `keepsake import <path>` loads it
into the current account; an existing character is replaced only with
`--force`. A bundle or embedded save written by a newer Keepsake is reported
and left untouched.

The split that makes an imported character recognisably itself:

- **Pinned to the character.** `worldSeed`, the seeded caches and
description flourishes, inventory, stats and quest flags travel in the
bundle unchanged.
- **Follows the importing identity.** The mark over the gate, the practiced
echoes, the fresh-account gate flavour and followed-account mentions derive
from the current DID (or local anchor), so they belong to the account the
character now lives under.

Both commands accept `--offline`, and `keepsake offline` plays from the
local store even when a session exists. Import is an explicit last-write-wins
replacement until the cross-device conflict rules land (#8).

## Project layout

```
src/
  world/     Location graph — rooms, exits, items, NPC/enemy placement
  entity/    Character and item definitions
  combat/    Turn-based combat resolution
  dialogue/  Branching NPC dialogue trees
  quest/     Quest-flag state helpers
  save/      Minimal JSON value type + local save (de)serialization
  identity/  identity::key()/hash() — see "Identity" above
  oauth/     OAuth login flow: handle/DID/PDS resolution, the loopback
             redirect, PKCE/DPoP via wolfram, session persistence;
             profile_lookup.* for the public, unauthenticated reads behind
             identity-seeded flavor and social-graph NPCs
  sync/      RecordStore interface; LocalRecordStore (local file) and
             WolframRecordStore (your PDS) both implement it; firehose_watch
             backs the `events` command and EventBridge, the background
             subscription signed-in play polls for "(Elsewhere) ..." text
  ui/        Terminal command loop
  main.cpp   Subcommands + backend selection
lexicons/
  click/croft/rpg/   The click.croft.rpg.* record schemas WolframRecordStore
                     reads and writes
```

## Roadmap

1. **Local core** — done. The whole game, playable with a local save, zero
   network dependency.
2. **Identity** — done, verified up to the point requiring your own
   browser approval. OAuth login via [wolfram](https://github.com/ewanc26/wolfram)
   (resolution, discovery, and the authorization request confirmed against
   live Bluesky infrastructure during development), `click.croft.rpg.character`/
   `.progress` records, cross-device resume. The token exchange and
   PDS reads/writes are implemented and reasoned through, but exercising
   them end to end needs an actual `keepsake login` run by a human — an
   agent can't click "Authorize" on someone's behalf.
3. **Dynamic tuning** — done, modestly. The DID-seeded `worldSeed`
   drives real world-generation variance in every session, signed in or
   not: `World::applyWorldSeed()` deterministically tucks two hidden
   caches into seeded rooms and a seeded description flourish into one of
   five locations, so the world you explore is keyed to your identity
   without anything beyond it needing to be saved (cache contents ride
   the same `item.taken.*` flags hand-placed items already use, so taken
   caches don't respawn). The same seams carry the readable lore notes —
   journal pages and inscriptions whose presence and placement are seed
   luck, so each identity's world tells its own fragment of the keep's
   story. Plus the verifiable
   `click.croft.rpg.achievement` records, and a brand-new account seeing
   a freshly-forced gate instead of the default worn one
   (`fetchAccountCreatedAt`, verified live against a real account).
4. **Shared world** — mostly done. Quest completion broadcasts a
   `click.croft.rpg.event` record. `keepsake events` watches the firehose
   for them (connect/retry/stop lifecycle confirmed against the real
   firehose) — but the record-decode path hasn't been verified against live
   data (see `AGENTS.md`). Opt-in social-graph NPCs from your follows are
   in — `keepsake npcs on`, verified live with a real account's real
   follows appearing in the Courtyard — but purely as flavor mentions, not
   interactive NPCs. *Remote* events are now folded into your own running
   game, signed in: a background subscription (`sync::EventBridge`) feeds
   `ui::run` lines to print between turns, deliberately display-only —
   nothing off the firehose ever touches `World`/`Progress`, so this
   doesn't need (and doesn't have) full thread-safe game-state sharing.

See `AGENTS.md`'s "Current reality and risks" for the unabridged, honest
version of exactly what's tested versus reasoned-through versus aspirational.

## Support

If you find this project useful, consider supporting its development:

[![Ko-fi](https://img.shields.io/badge/Ko--fi-F16061?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/ewancroft)
[![GitHub Sponsors](https://img.shields.io/badge/GitHub%20Sponsors-30363D?style=for-the-badge&logo=github&logoColor=white)](https://github.com/sponsors/ewanc26)
[![Liberapay](https://img.shields.io/badge/Liberapay-A60000?style=for-the-badge&logo=liberapay&logoColor=white)](https://liberapay.com/ewanc26/)

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for the workflow and the checks required before opening a pull request.

## Licence

AGPL-3.0

Copyright (C) 2026 Ewan Croft (ewanc26).
