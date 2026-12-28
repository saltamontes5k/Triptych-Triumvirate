# Triptych Triumvirate — LAN server release

> # ⚠ BREAKING HOUSING CHANGE — READ `Release-NMS-Server/docs/housing-upgrade.md` BEFORE UPDATING
>
> This release replaces the old NMS housing system with the upstream housing stack. **Old houses,
> plots, free-realtor homes, deeds/keys, placed furniture, services, pets, trophies and vault/crate
> data are NOT migrated and will be left behind.** Start from scratch or stay on the previous
> release. Back up first and tell players before you upgrade.

> # ⚠ BREAKING EVOLVING-ITEM CHANGE — READ `Release-NMS-Server/docs/evolving-item-upgrade.md` BEFORE UPDATING
>
> This release gives **every physical copy of an evolving item its own tracking row**. Characters
> with legacy duplicate copies (the same evolving item in more than one slot or augment socket)
> are split into per-copy rows at their first zone-in after upgrading; legacy sets with fewer
> identity rows than copies are adopted automatically instead of being returned to character
> select. **Back up your database before upgrading and do not downgrade after players have logged
> in.** Housing-held rows or identity counts larger than the physical copies still fail closed and
> need manual reconciliation.

A complete, working **multiclass EverQuest server** (EQEmu-based, RoF2 client, the steam one), released as a
LAN-oriented community server. Everything in this repo is tuned for play on a local network.

> **LAN only.** This release is intended for private/local-network play, of course it can be tweaked for network at discretion.

---
### This update's changes (12/27)

- **⚠ BREAKING HOUSING CHANGE — READ `Release-NMS-Server/docs/housing-upgrade.md` BEFORE UPDATING.** Housing has been replaced by the upstream RoF2 housing stack. Old NMS housing is not migrated — houses, plots, free-realtor homes, deeds/keys, placed furniture, services, pets, trophies and vault/crate data are left behind. The old tables remain only as an archive. Back up the database and quests, stop world and all zones, then follow `housing-upgrade.md`.
- **⚠ BREAKING EVOLVING-ITEM CHANGE — READ `Release-NMS-Server/docs/evolving-item-upgrade.md` BEFORE UPDATING.** Evolving items now track every physical copy separately. Legacy duplicate copies split into per-copy rows on first zone-in; partial legacy sets are adopted automatically. Back up first, and do not downgrade after players have logged in. Housing-held, over-count or mismatched identity rows still fail closed and send the character back to character select; follow `evolving-item-upgrade.md`.
- **Underfoot is now the live frontier.** All 11 Tier 6–9 group missions are in, including Fire in the Hole and Kill the Hatchlings, with group missions requestable solo. The Brell raid chain is also enabled — Coin, Emblem and Amulet through Audience and Convorteum — with 1–54 player admission. Caveat: full Tier 8/9 and Brell clears, cache opening and key redemption still have open QA items, so don't treat them as end-to-end verified.
- **RoF2 Collections are playable.** 45 collection achievements across the nine RoF2 zones, with ground-spawn and corpse-loot pieces, completion rewards, and credit for pieces claimed through `/nmsloot`.
- **Epics opened up.** Class restrictions are removed from Epic 1.0/1.5/2.0 turn-ins, 49 base epic ornaments are all-class/no-drop, and the new An Epic Request questline adds 16 class trials from Lady Carolline in Northern Felwithe. The Bazaar's Epic Creature guide covers 1.0–3.0.
- **Loot system upgrade.** Modes 3–4 now offer through `/nmsloot` when the client has the loot window, fishing/forage/disarm gains go through the window too, offers show their source, and claimed offers now credit Loot tasks and achievements.
- **Class and combat QoL.** Class changes are free again through the Class tab, which now credits the tutorial; removing the last class is refused. Multiclass melee skills get independent timers, Slam is separate from Bash, the Actions picker shows racial Slam, and cooldown bars stop resetting on sync. The latter needs the rebuilt `dinput8.dll` and updated ClientFiles.
- **Bazaar/economy changes.** Rotating stock for Heroic Armory, Wardrobe, Weapon Rack and weekly Relics plus LoN packs; Caerulea's Waystone group-summon clicky for 50 Triune; offline traders got visibility, reclaim and last-sale durability fixes.
- **Progression and quest repairs.** SoD Kithicor→Void F/G is reachable again via the EQS chain, Lord Brekt/Korafax are in, and GoD/TSS/PoR/SoD quest and raid scripts got a large repair pass. Blessing Rank III+ now costs 100,000 platinum or 20 Triune of Fate per rank; the sixth OMM monster mission, Old Man McKenzie's Brains!, is in.

### This update's changes (11/30)
- more stability fixes esp regarding shroud and evolve code
- arcade games don't look great but they work, the slot machine is live at Crow's Pub & Casino in North Qeynos; Shadow Haven, Highpass Hold and Atiiki arcade machines are still future plans
- added handy class tab, handles both multiclass (free, same as a big bird) and unshrouding
- various progression fixes up to DoN, mostly regarding GoD
- various quest fixes, blessing of gods rk 2 should be attainable for agnostics now, rk3-10 should be buyable for everyone (for now)
- Moved Xeb to his void matching the NMS client loading art/monologue
- scaffolding fixes Por/SoD/TSS mainly
- npcs can now proc pet weapons among others, toggleable in rules, potentially very painful in raids but nice for pets
- added tome tab and craft tab to store your ascendancy tomes and hoard your crafting items
- bard song group items work in clickies
- added battleclicky tab to nautilus vault, hold hostile-only clickies that will fire once on engage with hostile hit/nuke on a new target
- made box of abu kar actually nice
- 8 races without robes now use heroic armor robes, color isn't always 100pct, toggleable in rules
- simplstic marriage system in at docks in oasis, req lvl 65 and 2 silver rings and 2 bottles of kalish, needs extensive testing

### This update's changes (11/23)

- Big one: Evolution tab works and now takes over what used to be the duty of the power source slot, you can evolve up to 3 worn items or socketed augs at once, see progress in your evolution tab
by default evolving items from bags is off but that's an option too and you can use more than 3 by adjusting server rules
- Some server stability fixes
- Trophies, mounts on yards, service npcs and pets in, merchants in neighborhood (not for trophies yet)
- Shrouds significantly less dependent on dll
- Nautilus vault icon fix
- Pets now con amiable, mutual friends also con amiable
- Bards and enchanters can double charm, don't die
- Retro races, post Kunark races without a no luclin option now have one
- Another big one; Personal Loot offer system, default 0, has six modes (0–5)
#rules setdb Custom:LootSystem 5

## Loot distribution modes (`Custom:LootSystem`)

One setting controls how group loot works — six modes, 0–5. Quest items and scripted drops always
stay on the corpse in every mode and are looted normally.

**0 — Classic (off):** No changes. Loot drops on the corpse exactly like stock EverQuest —
open the corpse and take what you want.

**1 — Personal offers (/nmsloot):** Loot goes to your /nmsloot window instead of the corpse.
Everyone in the group or raid in the zone is offered a copy of the same drops — first accept
wins — and the corpse is emptied of dropped items (quest items stay). Coin is split
automatically.

**2 — Roll-off:** Each dropped item is rolled 1-100 among eligible players. The winner is
offered the item through their loot window. Coin is split automatically.

**3 — Random:** Each dropped item goes to a random eligible player. That player sees it as a
/nmsloot offer when their client has the loot window (Keep / Sell / Bank / Vault / Craft /
Destroy / Pass all work); without the window it goes straight to their bags. Coin is split
automatically.

**4 — One looter:** All loot goes to one person (raid/party leader by default, with a
fallback chain). With the loot window that person gets every item as an offer, so they can
Pass pieces down; without it the items go straight to their bags. Coin is split automatically.

**5 — Personal replay rolls:** Every group member gets their **own independent roll**
of the monster's loot table, as if each of you had killed it — delivered to your /nmsloot
window. The corpse keeps only quest items and the coin (loot the coin normally). Raids always
use classic looting. This is the best mode for seeing rares in groups, since nobody competes
for the same physical drop.

In the window modes (1-5), unclaimed offers expire after a few minutes (then they are delivered
to your bags), and stackable drops that folded together show their total count in the item name
(e.g. "Bone Chips (x12)"). Offers show their source, and claimed offers credit Loot tasks and
achievements.

While any window mode is on, **fishing, forage and disarm gains** also arrive in the /nmsloot
window instead of on your cursor. `Custom:LootSystemSkillGains` lists which skills do this
(default `fishing,forage,disarm`; empty turns it off). Task credit, discovery, quest events
and skill-ups are unaffected, and a client without the loot window always gets the old cursor
behaviour.



### This update's changes (11/14)

- Some server stability fixes
- Moved housing bags  so they're out of sight and leaving your house doesn't get you stuck inside of it in neighborhood zone (Kree)
- fixed old housing instructions, replaced with new ones
- more various housing fixes 
- Gated Xeb dial encounter behind quarm flag so he doesn't yank and faceroll new to time players

### This update's changes (11/13)

- Housing and furniture placement works at a basic level still has some kinks, follow the menu guide, lot rent isn't in so hold on to Georgist High Fantasy Monopoly dreams
- Mercs charge what they are worth
- Various fixes to potimeA, if you killed quarm should be able to click on one of the dials on the gem monster side of potimeA for a special battle
- Starvation/thirst code, off by default, customizable
- LoN cards save progress and free starter kits in the bazaar, also an npc that sells them
- Personal loot is in with 0 (off) and (soon 3 others) for now 1 where you and your group mate(s) each get a copy has been tested extensively, also loot theft halted with 1-4 on
- No more grief kills of the vault merchant
- Various quest fixes, powater/poearth issues
- MacroQuest coexistence hardened: the old gCXStrAccess "drain" retired for read-only observation, plus a breadcrumb on the client's out-of-memory trap so crash dumps finally explain themselves.
- LoN soundtrack stops with the card game
- A little bird rebrand due to player bias against elementals
- Rule-gated bazaar exile — unauthed-client handling is now a rule; disabled means one polite note per zone-in instead of the countdown
- Keying is back for pre Pop zones to slow the rush
- Added a rule to gate gaining tradeskills from raidboss kills

### This update's changes (11/10)
- Build from source (see Building); the client add-on builds from Release-NMS-Client too
- lon card data (client-derived) removed from history too - one command puts it back from your own client: recreate-lon-data.bat <client-folder> (see Release-NMS-Server/docs/lon-card-data.md)
- history scrubbed so the old binary blobs are gone for real, fresh clones are much lighter
- the database zip and the maps are still included, nothing else moved

### This update's changes (11/1)
- various server side stability fixes/fixes in general cherrypicked from downstream (Russianranger, GreyMouser69)
- Achievements has pretty buttons up to UF and offers some rewards now, a bit op and a bit underwhelming, needs to be populated more
- Populated some of TSS, ROF Achievements by https://github.com/nightstalker6669/eqemu-rof2-achievements
- Added high inquistor xeru after death of LIS as custom battle
- fixed eternal spawning vz in tactics, rallos zek pit event
- populated powar some more, still scaffold
- Glamour dupe clean up
- Fellowships in and working, xp-aa needs more testing (https://github.com/nightstalker6669/eqemu-rof2-achievements), camps work in instances, need 2 to create a fellowship 1 to make a camp
- did a pass of opcodes, various other housing/shroud code from https://github.com/nightstalker6669/EQEmu/tree/rof2-integration, will need a lot more passes etc to get up to par #housing if you want to play with it
- fixed a bunch of blessings quests, Halloween quests, npc locations (Kree)
- made the contested rumor about druids and stop rain true
- added tradeskill knowledge on death on many raid mobs up to about GoD to make them worth farming/killing
- added scaffold to OMM for silly shroud quests, have not been tested, have not been locked to 85 yet
- added librarian npc in pok next to seer to work as a specific guide to help with progression pop and beyond, so you don't need 12 tabs open while you play, needs work
- added legendary and master mercs, gave them bot brains to make them worthy of the title
- more quest scaffolding esp TBS-SOF-SOD-UF
- fixed philanthropy duping bug


### This update's changes (10/16)
- various server side stability fixes
- fixed shrouds + aggressive dedupe leading to hidden universal AAs (Kree)
- thezerodivide's Spellbook 720 → 1440 spells, this makes the client req https://ntcore.com/4gb-patch/ to be applied first, been using it about a decade np on other programs
- Lon card game, requires rof2 steam client version to access, cards/boosters rare drop off mobs and every account gets 5 packs a month as a reward for survival
- Mercs and they charge
- Achievements and rewards window, its in, needs work (like more of them for example)
- fix Sayrn flagging issue, GoD progression confirmed accessible by testers
- Ornament v glamour divide started, glamors are cosmetic, while ornaments have stats/procs/clickies, eventually will add them in
- Finally fixed origin and a few AAs
- Opened up and lowered the level of a ton of AAs, bunch of weird AAs still visible
- various corpse-mobs actually look dead now

### This update's changes (10/9)
- Focus locker is in under procs in your nautilus vault, pick 4 items you want skill/foci/instrumentation bonus of and it'll fire from it, UI is still sketch but its in, also UI now displays corruption resist
- Deduped and consolidated some AAs, yes there's a bunch of weird AAs now visible
- Shrouds 80% done, put in a baking skill training quest in bazaar, you must become one with the dough
- added rank 2 of the god quests, not tested, agnostics have it loccked at pop now and must choose a cause
- put in halloween quests, again not tested
- Rog/RNG innate crit and 2hs AA melee boosting
- Behemoth activates now, keep the spiders away

### This update's changes (10/4)
- Nautilus Vault is in, UI is sketch but its in, proc locker has rule choice to proc locked weapons procs and their augs in addition to procs in held weaps
- fixed doors to guild lobby for real this time
- readded tomes to global drops (oops)
- Tome AA cap raised to 300 again and guards in place, waiting on AA consolidation-dedupe patch
- boosted augs to match lost soul system
- extended pet and swarm pet focus and abilities to 85 (some swarm spells still don't work right)
- more scaffolding up to UF
- fixed Pojustice mark flagging
- fixed various glitchy maps (hopefully for real this time)
- added ascendant shard upgrade and small chance on named raid npcs
- powersources in and functional, UI is sketch as is method of gaining them. obviously can't level a powersource by having it in your powersource slot

### This update's changes (9/25)
- Fabled in (Rockin-Vik)
- more scaffolding, put in expansion tracker npcs, again completion dubious
- Deity procs in (details far below), inspired by Imperium's aug line descriptions
- housing and shrouds working a touch better, still sketchy
- fixed doors to guild lobby
- boosted everyone's charm spells
- damage aa for spells stack better
- drakkin breaths stack with malo/tash
- aa gem ability to spend down aas
- have powar in place, more scaffolding up to tbs, npcs have glitchy faction, bad hps, missing abilities, etc needs profound testing and tuning
- moved some silly death looping char choices to shar vahl, cats don't care
- #petition system wired in
- pet negative damage bug
- bard spmg clicky spellgem UI lockup bug
- 

### This update's changes (9/14)

- **Prophecy of Ro** — Theater of Blood / Deathknell / Razorthorn access chains, ToB armor
  drops + raid lockouts, phase 2/3/5 side quests, raids (Burning Prince, Sullon Zek, Suchun,
  Daosheen, Freeport Arena, Corruption of Ro), Spirit Mark Armor, Arcstone, Tunare's Shrine,
  Black Orb of the Scrykin (rough, not quite completable, more scaffolding)
- **GoD** — Qinimi events solo-requestable; Nalasrine stocks Muramite armor solvents
- **Heroic stats** — reworked to better represent actual classes, dinput8 also reflects this
- **New rule** — `Custom:AllowAllClassesClickItems` (default **false**): let all classes click
  items regardless of class restrictions on click effects
- **Cartographer title fix** — the TSS Charm of Lore title no longer shows up on every
  character; only the quest grants it now
- Began very sketchy frail and buggy framework for shrouds and housing (very WIP based on zeklabs/Imperium)
- Added a truckload of recipes, items for recipes up through HoT, lazily wired in and expansion gated
- Spell research actually exists now
- Fixed wizard crit damage now its 1.5x instead of 0, fitting of wizards
- Added more waypoints to GoD, OoW
- Added some holiday quest scaffolding
- Added TBS/TSS quest placeholders, scaffolds

### Earlier (9/9)

- **Melee while casting/moving** — balance patch; toggleable via `Custom:AllowAttackWhileCasting` (default **false**)
- **Bow AA ↔ thrown AA** — bow AA now affects thrown AA and vice-versa
- **Brother Hayn** spawns in Karana (Kree)
- **Test of Think** fix
- **Epic 1.0 title** fix
- **Tome AA** reflects reality with multiclass consideration; untrain / untrain all / recycle / downgrade
- **Scaffold progression** up to SoF; blueprint for DoN / LDoN / GoD
- **Inventory overflow fix** (chadw)
- **Mail-key bug** (chadw)
- **Kick math calcs include base skill** (chadw)
- **Allow beneficial spells vs slow/snare immunity** (chadw)
- **Summon timer override per NPC** (chadw)
- **Loot message shows quantity** (chadw)
- **Hero forge on char select fixes** (chadw)
- **Movement delta fixes** (chadw)
- **dinput8 MQ2 crash fixes** (riker)
- **dinput8 crash patch + NMS_WaypointsWnd.xml fix** (Rockin-Vik)

### Earlier (8/30)

- **spell_effects** fixes (chadw)
- **Leap** movement fix (chadw)
- **#illusion** storage (new `character_illusions` table) (chadw)
- **Target restriction** 99 → 95 (chadw)
- **XTarget** fixes (partial, chadw's EQEmu repo)
- **Offline bazaar** (valorith/nekkola, chadw's EQEmu repo)
- **Mount glamour merchant** and **languages**
- **Tome trainers** moved to bazaar backrooms
- **Bestial alignment AA racial fix** (idunknown)
- **Godmode rune bug** fix, particularly on pets (Doraj & Kree)
- **2H damage / #attack** fix and the **permanent glowing hand** bug (hawk & animal)
- Item **discoverability on summon** (not entirely working yet)

## What is in here

| Folder | What it is |
| --- | --- |
| [`Release-NMS-Server/`](Release-NMS-Server/) | The server (EQEmu-based) source; the database snapshot ships as a release asset |
| [`Release-NMS-Client/`](Release-NMS-Client/) | `dinput8.dll` client add-on + the modified UI files |
| [`Release-NMS-Quests/`](Release-NMS-Quests/) | Quest scripts (Perl / Lua) |
| [`Release-NMS-Plugins/`](Release-NMS-Plugins/) | Perl plugins the quests depend on |

Each folder has its own README with detailed instructions. Start with the server.

## Repository history & releases

This repo mirrors the project's real development history: each commit is a development commit
(area prefix, with a body saying why), not a periodic whole-tree snapshot. That makes single
features reviewable and portable — search for what you want and pull just that change:

```
git log --oneline --all --grep="housing"
git show <sha>                 # inspect one change
git cherry-pick <sha>          # pull it into your own fork
git format-patch -1 <sha>      # or share it as a patch
```

Three things follow from that:

- **The database snapshot is a release asset**, not a tracked file — download `release-peq.zip`
  from the [latest release](https://github.com/saltamontes5k/Triptych-Triumvirate/releases) (see
  Quick start below). Binaries were never tracked; build them from source.
- **History was re-rooted once, on 2026-11-30.** Before that date the repo carried periodic
  "content: refresh" snapshot commits in a separate lineage. That old lineage is preserved on the
  `legacy/release-snapshots` branch (and its `release-2026-11-13` tag) if you need to compare.
  Because of the re-root, GitHub cannot compute a diff against `tunaria/NMS-Release` even though
  the code and credits trace there — upstream exchange here is patch-level, not shared ancestry.
- Pull requests and issues are welcome, but merges happen in the development repo and land here
  on the next release publish.

## What makes it different

- **Multiclassing** — a character can take up to three classes at once
- **Multiple pets** — pet classes control several pets, with a custom pet window
- **Triune of Fate** — an alternate currency that drops from kills and buys unlocks
- **Item upgrade tiers** — drops can roll as Enchanted or Legendary versions
- **Offline bazaar** — offline trader/buyer/barter support
- **Glamour & languages** — mount glamour merchant, armour glamour, and a languages trainer Also #illusion to store/use illusions from
- **Personal Power** — Personal procs via blessing of the gods questline, not from AAs, clickies, and not from augs. It follows the PC around
- **Tome trainers** — located in the bazaar backrooms
- **Legends of Norrath Card Game** - Trading Card game, for nostalgia, has rewards, free 5 packs a month for existing, packs rare world drop**
- **Achievements ** - Achievements to keep track of what you've done in Norrath
- **Fellowship** - Fellowships to call friends to adventure and keep adventuring together easy 
- **Mercenaries** - Mercs you can hire to help in your higher level adventures
- **Shrouds** - Shrouds, transform into a different monster-singular class, currently includes one monster quest
- **Tradeskill by Quest and Raiding** - Tradeskill via Monster quest (well inanimate object quest) and soon raise tradeskills directly via killing of select raid bosses
- Assorted client-side quality-of-life fixes, shipped as `dinput8.dll`
- **Housing and Lots** - Houses you can live in and furnish
- **85 Level Cap and Goal of UF Reachable Progression** - Lvl 85 player cap and a goal of making up to UF reachable progression wise
---

## Quick start (LAN)

**1. Get a client.** EverQuest client files are Daybreak's — not included and cannot be. You
will need the RoF2-era client this server was built against. See
[the client README](Release-NMS-Client/README.md) for what to do with it.

**2. Map files.** The server maps **are** included at `Release-NMS-Server/maps/`:
- `.map` files live under `maps/base/` and `maps/legacy/base/`
- `.nav` files live under `maps/nav/` and `maps/legacy/nav/`
- `.wtr` water mesh files live under `maps/water/`

They are already in place for a fresh checkout — no separate download needed.

**3. Set up the database.** Download `release-peq.zip` from the
[latest release](https://github.com/saltamontes5k/Triptych-Triumvirate/releases) (the snapshot is
no longer tracked in the repo) and import it with a MariaDB client (tested with 12.3; the dump
uses MariaDB-only collations, so MySQL cannot import it). The dump creates its own schema,
**`release_peq`**, so there is no schema name to pass:

```
tar -xf release-peq.zip
mariadb -u root < release-peq.sql
```

It contains **no player data** — it is a fresh world. The dump also carries the housing runtime
activation row for the `release_peq` schema and the `Housing:*` rules enabled; if you import it
under a different schema name, update `housing_runtime_activation.database_name` to match (see
[the housing upgrade doc](Release-NMS-Server/docs/housing-upgrade.md)).

**4. Build and run the server.** Binaries are **not shipped** — build from source (see
**Building** below); they land in `Build\bin\Release\`. Copy
`eqemu_config.json.example` and `login.json.example` to their real names and set your DB
credentials (both already point at `release_peq`), then start `world.exe` (or use the included
`start-servers.bat`). The release database has **no accounts** — the loginserver creates yours
on first login. To go GM after that:

```
UPDATE account SET status = 250 WHERE name = '<your login>';
```

**5. Install quests and plugins.** Copy `Release-NMS-Quests/` into your server's `quests/` folder
and `Release-NMS-Plugins/` into `quests/plugins/`.

**6. Client data files.** `spells_us.txt`, `dbstr_us.txt`, `SkillCaps.txt` and `BaseData.txt`
are generated from the server DB and are **not shipped** in this repo. With the database
imported and `eqemu_config.json` in place, run:

```
export-client-files.bat <your-EQ-client-folder>
```

It runs the exporter and copies all four files into your client folder and its `Resources\`
folder. Re-run any time you change spells, skills or item text in the database.

**7. Install the client add-on.** Build `dinput8.dll` from `Release-NMS-Client/eqgame_dll`
(VS 2022, **Win32/x86** — it is not shipped) and copy `Release-NMS-Client/ClientFiles/`
over your client. See [the client README](Release-NMS-Client/README.md) — it also covers
the known art gaps.

**8. Optional — Legends of Norrath card game.** The card data is Daybreak-copyright, so it is
not shipped either — recreate it from your own client:

```
recreate-lon-data.bat <your-EQ-client-folder>
```

Until you run it the card game simply stays off (one log line per world boot) and everything
else is unaffected. Details: [the LoN card data doc](Release-NMS-Server/docs/lon-card-data.md).

---

## Building

The build produces the usual EQEmu binaries: `world`, `zone`, `ucs`, `queryserv`,
`loginserver` and `eqlaunch`.

Verified to compile clean with **MSVC 2022**, **clang 14**, and **GCC 12**.

### Windows

You need **Visual Studio 2022** with the *Desktop development with C++* workload. That
workload includes CMake, so there is usually nothing else to install.

Run:

```
build_server.bat
```

It generates `Build\EQEmu.sln` for your machine — then open that solution, pick
**Release / x64**, and Build. Binaries land in `Build\bin\Release\`.

Prefer to do it by hand?

Run these from `Release-NMS-Server\`:

```
cd Release-NMS-Server
cmake -S . -B Build -G "Visual Studio 17 2022" -A x64 -DEQEMU_BUILD_LOGIN=ON
cmake --build Build --config Release
```

The **first** configure needs an internet connection: CMake downloads the prebuilt Windows
dependencies into `vcpkg\` on its own.

### Linux

Install the dependencies (Debian/Ubuntu):

```
sudo apt install build-essential cmake ninja-build git \
     libmysqlclient-dev libperl-dev libboost-dev liblua5.1-0-dev \
     zlib1g-dev uuid-dev libssl-dev
```

---

## Known gaps / work in progress

Honest state of the world, so you know what you are getting into:

- **Expansion content depth varies a lot.** Underfoot's Tier 6–9 group missions and the Brell raid chain are in (with open QA on full Tier 8/9 and Brell clears, cache opening and key redemption), and GoD/TSS/PoR/SoD got a large repair pass. The earlier OoW–DoN range is still uneven — playable in spots, thin in others.
- **Factions are incomplete and sometimes flat-out wrong.** Missing or erroneous faction
  hooks are one of the biggest gaps in the content along with bad hps.
- **DoN alternate currency** (radiant/ebon crystals) is not implemented yet.
- **Housing** now runs on the upstream RoF2 housing stack (see [housing-upgrade.md](Release-NMS-Server/docs/housing-upgrade.md)); new-system tuning continues, and the old NMS housing is an archive only.
- **Shrouds** are still being tuned.
- Blessings: Ranks III–X are purchasable; the individual deity quests for Rank IV and above aren't written yet.
- Many OoW+ AAs don't do anything, there are broken swarm pet spells and broken spells in general
- merchants LDoN-UF ranges have no or missing stock
- you have to do everything again for travel achievements
- **Guild banners** passed build/port checks but have no real-client plant/portal test yet; **guild trophies** have the selection window/state but their stat benefits are not applied yet.
- legendary/master mercs in and have bot brains in merc bodies, future availability for multiclassing possible though currently EQbot AI chokes on it
- the OMM monster missions are in — six of them, including Old Man McKenzie's Brains!
- avatar of wing ring in poair is glitchy but completable
- the Librarian of Lost Ages (Plane of Knowledge) is the offline flagging guide; the guide birds — Spoiled Creature (Classic→Luclin), Blessed Creature (deity blessings) and Epic Creature (epics 1.0–3.0) — all stand on the Bazaar's upper terrace.
- tzvz can be cheesed for tradeskill grinding,
- various npcs facing the wrong way, wrong appearance etc
- curio traps in veeshan/poair (don't click the loot) has not been heavily tested
- npcs in baz too close to walls
- 8 robeless races robes aren't always the right color

---

## Deity Quest

## Deity Blessings — Proc Effect Chart

Source of truth: `deity_blessings.pl` (`%BLESS_PROC`). The "Blessing of the God" system grants each deity a set of proc effects keyed by trigger type:

- `melee` — landed melee OR ranged hit (`BlessingOnDamageGiven`, spell_id 0, no DS/DoT ticks)
- `cast` — completed hostile **damage** spell cast (`BlessingOnCast`)
- `cast_heal` — beneficial buff/heal cast (no combat requirement)
- `taken` — incoming melee damage (reflect) (`BlessingOnDamageTaken`)
- `passive` — applied on zone-in

## Per-deity procs

Proc chart by trigger
Triggers: melee = landed melee/ranged hit · hostile cast = completed damage spell · reflect = incoming melee hit · beneficial = any heal/buff/utility cast · passive = applied on zone-in. All procs share one roll (Rank I = 1%, Rank II = 3%) with a 2-second internal cooldown; hostile triggers require combat; CC casts never proc; "heal if hurt" only fires below 50% HP.

| God | Melee hit | Hostile cast | Reflect | Beneficial cast | Passive |
| --- | --- | --- | --- | --- | --- |
| Bertoxxulous | Disease/Poison nuke (random) | same | Disease | generic self-heal | — |
| Brell Serilis | Dyn's Dizzying Draught | Dyn's | — | group heal + 10% if hurt | — |
| Cazic-Thule | Fear/Root/Poison (random) | same | Fear + Root + Poison | generic self-heal | — |
| Erollisi Marr | lifetap | mana tap | — | 10% if hurt | — |
| Bristlebane | mischief¹ | mischief¹ | — | mischief¹ | — |
| Innoruuk | lifetap | lifetap + mana tap + 200 hate | — | generic self-heal | — |
| Karana | weapon twinproc | twincast | — | twincast | — |
| Mithaniel Marr | Dyn's | Dyn's | — | group heal + 10% if hurt | — |
| Prexus | cold nuke | twincast-cold + cold nuke | — | group heal + 10% if hurt | — |
| Quellious | −200 hate + mana tap + rare Dyn's (10% sub-roll) | −200 hate + mana tap + twincast | — | 10% self-heal | — |
| Rallos Zek | lifetap + 150 hate + flurry | lifetap + twinproc + 150 hate | — | 10% if hurt | — |
| Rodcet Nife | group heal | group heal | — | group heal | — |
| Solusek Ro | fire nuke | twincast-fire + fire nuke | — | twincast | — |
| the Tribunal | lifetap-if-hurt-else-nuke | same | — | 10% if hurt | — |
| Tunare | snare + 4% heal | — (heals only) | — | 8% heal | damage shield on zone-in (only passive) |
| Veeshan | Fire/Cold/Magic (random) | same | — | 10% if hurt | — |
| Agnostic (unbound) | mischief¹ | mischief¹ | — | mischief¹ | — |
¹ Mischief = 40% pickpocket + steal victim's appearance, 60% mimicry (copy a random other god's bundle for that trigger; never copies itself or another mimic tree).

### Agnostic causes (bind at the PoT Keeper, before Rank I)
Choosing a cause routes all procs through that god's row above from Rank I onward; the god is never named in game, only the label. Changing cause later severs everything.

| Cause label | Hidden god | Cause label | Hidden god |
| --- | --- | --- | --- |
| Legacy | Bertoxxulous | Adventure | Karana |
| Wealth | Brell Serilis | Valor | Mithaniel Marr |
| Myself | Cazic-Thule | Glory | Prexus |
| Love | Erollisi Marr | Peace | Quellious |
| Fun and Games | Bristlebane | Battle | Rallos Zek |
| Revenge | Innoruuk | People | Rodcet Nife |
| Power | Solusek Ro | Justice | the Tribunal |
| Nature | Tunare | Knowledge and Reason | Veeshan |
### Rank 2 — the Deity Favors
Rank I = idol hand-in as before (god-followers at the Bazaar keeper; agnostics: cause + blank idol at the PoT keeper only). Rank II = that god's favor quest (agnostics must do all 16 — no royal road; progress shows in the devotion window). Reward per favor: that god's Fireworks Focus; Rank II also grants a Potion of Adventure II.

On the Bazaar's upper terrace, beside Epic Creature, the **Blessed Creature** ("Keeper of the Blessings") answers questions about both quested ranks for all 16 gods and Agnostics. It is a read-only guide: it gives step-by-step instructions, /loc anchors, wander and click notes, and marks [done]/[next] while a task is active; it never assigns tasks or hands out items.

| God | Favor quest | Giver — zone |
| --- | --- | --- |
| Bertoxxulous | Culling Fever | Avatar — East Karana gnoll reaver camp |
| Brell Serilis | Crafting a Party | Roderik — Butcherblock |
| Cazic-Thule | A Taste of Fear | Avatar — Feerrott |
| Erollisi Marr | Love, Norrathian Style | Aspect — South Ro coast |
| Bristlebane | Party Favor | the Image — Plane of Knowledge |
| Innoruuk | The Power of Hatred | evil little imp — Innothule |
| Karana | Tears of a God | Avatar — South Karana (Tober in North Karana) |
| Mithaniel Marr | Deliver Us from Evil | Avatar — Plane of Tranquility |
| Prexus | Fishing for Blessings | Primate — Erud's Crossing |
| Quellious | Peace and Understanding | Avatar — Plane of Tranquility |
| Rallos Zek | Warrior's Rest | Avatar — Plane of Tranquility (Togg in Lavastorm) |
| Rodcet Nife | Healing Touch | Helera Garet — North Qeynos |
| Solusek Ro | Bonfires of Vanity | Avatar — North Ro |
| the Tribunal | Justice of the Tribunal | Herald — Plane of Tranquility |
| Tunare | The Gift of Life | Avatar — Greater Faydark |
| Veeshan | Memory in Crystal | crystalline avatar — Plane of Knowledge (5-question trivia) |

## Epic guide — the Epic Creature

On the Bazaar's upper terrace, the **Epic Creature** is a read-only crib-sheet for all 16 classes:
the 1.0 → 1.5 → 2.0 chain — start NPC, drops, hand-ins, key fights, final turn-in — plus the
shared **An Epic Request** questline (the technical 3.0) and epic-updates pages. It is a map, not
a hand-in: it never grants, sets or checks a flag, never hands out an item and never spawns
anything; where this server's quest scripts differ, the in-game quest text wins.

## Classic to Luclin guide — the Spoiled Creature

On the Bazaar's upper terrace, the **Spoiled Creature** ("Keeper of the Lost Ages", an Aviak, DB 10,-679,25 = client /loc -679, 10, 25) is a read-only progression guide for the four ages before the planes. Hail it for **Classic** (Nagafen/Vox routes and prep, the Ruins of Kunark unlock), **Kunark** (the Sebilis, Howling Stone and Veeshan's Peak keys, hunting), **Velious** (Sleeper's Key, the dragon-vs-giant faction war, giant/dragon/Dain gear) and **Luclin** (the Scepter of Shadows chain, the Arx/Seru key, the Ssra keys). **Keys at a glance** lists every gate and **my path** reads your account's era-stage marks and your key ring. It never assigns tasks or hands out items; the Librarian of Lost Ages continues the same road from the Planes of Power onward. The **Blessed Creature** now stands beside it at -653, 29, 25.

## Future Plans
- More modernization to match more current versions of EQEMU
- Various changes that catch eye
- more scaffolding, hope to have progression up to uf, then after that start filling with custom
- force lvl 60+ to v1 shards for better compatibility with ldon+ zones
- future plans for future xpansions/newbie quests at pok level - revamp these to pop-tier or better, especially zones that get looked over due to server's progression-style (crescent reach, eastern wastes, etc)
- explorer path scaffold for ldon+ scaffold, only hero available right now
- more quests for the Blessing of the gods line
- make use of all those dials and jail area in potimeb/a
- more 'monster' quests to grind tradeskills, also kill select raidbosses to raise skills ala the old non-graphical MUDs that inspired EQ
- nimbus and more illusion prizes
- unique utility spells/aas
- more arcade machines for the Shadow Haven, Highpass Hold and Atiiki basement casinos (the slot machine is already live at Crow's Pub & Casino in North Qeynos)
- add ability to change religion at religious quest npc by giving them water of their religion
- server rule opt in land rent and escrow with possible events like Georgist monopoly game 
- way to attain trophies outside of gm summoning items
- PoWar content and custom content, also a lvl 85 version of the zone if you are above 65
- live like chapel marriage with custom marriage code

## Credits

  Tunaria Team — OG NMS / Project Triune
  Straps — Ascendant tome system plugins and trainers
  Devs of Quarm server — Cazic-Thule revamp
  chadw — spell_effects fixes, Leap movement fix, #illusion storage, Target restriction 99→95, XTarget fixes, offline bazaar, inventory overflow, mail-key bug, kick math calcs, beneficial spells vs slow/snare immunity, summon timer override per NPC, loot message quantity, hero forge char select, movement delta fixes
  huggy / sploose — Hazel buff bot
  zerohex — Purveyor of Armour Glamour
  dritjoda — Lost Soul Diablo-style augmentation system
  Palpinator87 — gambling script for the halfling
  valorith / nekkola — offline bazaar
  idunknown — bestial alignment AA racial fix
  Doraj / Kree — godmode rune bug fix, Brother Hayn Karana spawn
  hawk & animal — 2H damage / #attack fix, permanent glowing hand bug
  riker — dinput8 MQ2 crash fixes
  Rockin-Vik — dinput8 crash patch + NMS_WaypointsWnd.xml fix
  thezerodivide - 1440 spell expansion
  Russianranger - various server and quest fixes; December 2026 server and quest fixes ported from the fork (Release-NMS-Server/docs/fork-server-fixes-2026-12.md, Release-NMS-Server/docs/fork-quest-fixes-2026-12.md, Release-NMS-Server/docs/fork-prepop-shroud-fixes-2026-12.md)
  GreyMouser69 - various server fixes
  nightstalker6669 - expanded housing, shroud, fellowship, TSS non raid zone achievement code and complete quests
  
  

## Requirements

- **Server:** CMake 3.12+ (4.x works), a C++17 compiler, MariaDB 10.6+ (tested with 12.3; the release dump uses MariaDB-only collations, so MySQL cannot import it), Perl
- **Client add-on:** Visual Studio 2022 with the *Desktop development with C++* workload
  (build as **Win32/x86** — the client is 32-bit), 4gb patch

## Licensing

The server is derived from the [EQEmu project](https://github.com/EQEmu/Server) and carries its
GPL licensing. The client add-on and the quest scripts are MIT, with their original copyright
notices intact — see the `LICENSE` file in each folder.

EverQuest is a registered trademark of Daybreak Game Company. This project is not affiliated with
or endorsed by Daybreak, and contains no EverQuest client files.
