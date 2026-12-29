# Milestone 1 · Ocarina of Tesseract

[Current release and downloads](../README.md) · [All 138 gameplay clips](tesseract-stage6/) · [First milestone results](tesseract-plan.md#first-windows-release--december-27)

This page preserves the first milestone’s Windows overview and build instructions. The current release also supports Linux.

<p align="center">
  <img src="tesseract-readme.svg" width="960" alt="Ocarina of Tesseract. An action RPG total conversion built on Ship of Harkinian.">
</p>

Ocarina of Tesseract converts Nintendo 64 Ocarina of Time v1.2 into an action RPG. Play as Link or Linkle and lead a party through Hyrule. Recruit allies, set their tactics for real-time combat, and hunt named enemies for new gear. Carry your recruits into a seeded New Game+.

[Gameplay](#gameplay) · [Milestone 2 gallery](tesseract-plan-2.md#gameplay-preview) · [Playing on Windows](#playing-on-windows) · [Credits](#credits)

## Gameplay

### A named Wolfos in the Forest Temple

Saria and Darunia join the fight against Cindering Bramble, a named Wolfos with fire-enhanced claws, and its pack.

<p align="center">
  <a href="tesseract-stage6/forest-wolfos/cindering-party-party-contact.webp">
    <img src="tesseract-stage6/forest-wolfos/cindering-party-party-contact.webp" width="780" alt="Stage 6 gameplay. The party fights Cindering Bramble and its Wolfos pack in the Forest Temple.">
  </a>
</p>

### Child and adult Linkle

| Child Linkle | Adult Linkle |
| --- | --- |
| [![Child Linkle practices a sword swing in the Temple of Time.](tesseract-stage6/forest-linkle/child-near-sword.webp)](tesseract-stage6/forest-linkle/child-near-sword.webp) | [![Adult Linkle draws and swings her sword in a close camera view.](tesseract-stage6/forest-linkle/adult-near-sword.webp)](tesseract-stage6/forest-linkle/adult-near-sword.webp) |

### Party tactics in combat

| Impa and Nabooru close in | Sheik and Rauru attack at range |
| --- | --- |
| [![Impa and Nabooru close in on the enemy alongside the player.](tesseract-stage6/forest-party/nabooru-impa-pair-live-review.webp)](tesseract-stage6/forest-party/nabooru-impa-pair-live-review.webp) | [![Sheik and Rauru engage the Forest Temple pack from behind the player.](tesseract-stage6/forest-party/sheik-rauru-ranged-live.webp)](tesseract-stage6/forest-party/sheik-rauru-ranged-live.webp) |

| Darunia with a hammer and kite shield | Navi's humanoid form |
| --- | --- |
| [![Darunia fights beside Link with a hammer and kite shield in the Temple of Time.](tesseract-stage6/canopy-and-hammers/darunia-guard-kite.webp)](tesseract-stage6/canopy-and-hammers/darunia-guard-kite.webp) | [![Humanoid Navi joins the party in close combat against a Wolfos pack.](tesseract-stage6/forest-party/navi-humanoid-humanoid-contact-review.webp)](tesseract-stage6/forest-party/navi-humanoid-humanoid-contact-review.webp) |

### Named enemies in Fire Temple and Jabu-Jabu

| Frostbitten Cinderwing | Stinger of the Patient |
| --- | --- |
| [![An icy halo marks the Frostbitten Keese as it flies past Link in Fire Temple.](tesseract-stage6/named-bow-followup/fire-frostbitten-continuous-wall.webp)](tesseract-stage6/named-bow-followup/fire-frostbitten-continuous-wall.webp) | [![Link locks onto a named Stinger as it dives inside Jabu-Jabu.](tesseract-stage6/named-bow-followup/jabu-patient-continuous-lock.webp)](tesseract-stage6/named-bow-followup/jabu-patient-continuous-lock.webp) |

These silent clips show gameplay from the Windows development build. Select any clip to open it at full size, or [browse the full Stage 6 gallery](tesseract-stage6/).

## What changes in Ocarina of Tesseract

- **Party combat.** Bring up to two active recruits and unlock Navi as a fourth fighter. Set tactics for when allies attack, guard, heal, or use abilities.
- **Stats and progression.** Each fighter has their own attributes and resistances. Level them from 1 to 100 and find gear that suits their role.
- **Encounters and gear.** Discover 400 prefixes and suffixes across named enemies and equipment. A Towering enemy gains size and reach, while gear affixes can boost stats or change how you fight.
- **Seeded runs.** Enter your own seed in Observed Tesseract (OTESS), or let Unobserved Tesseract (UTESS) generate one. The first campaign follows the story route. In New Game+, carry over recruits from your completed file and use Ship of Harkinian's randomizer to shuffle dungeon finds and other progression items.

## Playing on Windows

Ocarina of Tesseract targets Windows and is in development.

1. Follow the [Windows build instructions](BUILDING.md#windows) from this checkout, including the Git submodules.
2. Launch the built game and supply a legally acquired, supported dump of *Ocarina of Time* for asset extraction. You can check compatibility with [Ship Equipment](https://ship.equipment/).
3. Create a new save in Tesseract mode. Choose Link or Linkle and whether to enter or generate your seed.

## Credits

Ocarina of Tesseract is built on [Ship of Harkinian](https://github.com/HarbourMasters/Shipwright), [libultraship](https://github.com/kenix3/libultraship), and the [Ocarina of Time decompilation project](https://github.com/zeldaret/oot). See the [upstream credits](CREDITS.md) for the people and projects behind the port.

## Original Linkle model

This early in-game view predates the Forest model shown in the clips above. It is one of the starting references for the Milestone 3 model review.

[![The original Linkle model with a raised shield and Navi in the foreground.](tesseract-linkle-runtime-reference.png)](tesseract-linkle-runtime-reference.png)
