<p align="center">
  <img src="docs/tesseract-readme.svg" width="960" alt="Tesseract. An Ocarina of Time campaign built on Ship of Harkinian.">
</p>

Play as Link or Linkle and recruit a party to explore Hyrule. Give allies standing orders for real-time combat, hunt named enemies for gear with new effects, and bring your recruits into a seeded New Game+.

[Gameplay](#gameplay) · [Playing on Windows](#playing-on-windows) · [Credits](#credits)

## Gameplay

### A named Wolfos in the Forest Temple

Saria and Darunia join the fight against Cindering Bramble, a named Wolfos with fire-enhanced claws, and its pack.

<p align="center">
  <a href="docs/tesseract-stage6/forest-wolfos/cindering-party-party-contact.webp">
    <img src="docs/tesseract-stage6/forest-wolfos/cindering-party-party-contact.webp" width="780" alt="Stage 6 gameplay. The party fights Cindering Bramble and its Wolfos pack in the Forest Temple.">
  </a>
</p>

<details>
<summary>More Stage 6 clips</summary>

| Linkle's sword handling | Impa and Nabooru in the Forest Temple |
| --- | --- |
| [![Adult Linkle draws and swings her sword in a close camera view.](docs/tesseract-stage6/forest-linkle/adult-near-sword.webp)](docs/tesseract-stage6/forest-linkle/adult-near-sword.webp) | [![Impa and Nabooru close in on the enemy alongside the player.](docs/tesseract-stage6/forest-party/nabooru-impa-pair-live-review.webp)](docs/tesseract-stage6/forest-party/nabooru-impa-pair-live-review.webp) |

</details>

These silent clips show gameplay from the Windows development build.

## What changes in Tesseract

- **Party combat.** Bring up to two active recruits. Set conditions for when they attack, guard, heal, or use abilities while you control the lead.
- **Encounters and gear.** Named enemies carry distinct traits. Weapons and equipment can roll effects that change how you fight.
- **Seeded runs.** Enter your own seed in Observed Tesseract (OTESS), or let Unobserved Tesseract (UTESS) generate one. The first campaign follows the story route. New Game+ shuffles progression items and carries over recruits from your completed file.

## Playing on Windows

Tesseract targets Windows and is in development.

1. Follow the [Windows build instructions](docs/BUILDING.md#windows) from this checkout, including the Git submodules.
2. Launch the built game and supply a legally acquired, supported dump of *Ocarina of Time* for asset extraction. You can check compatibility with [Ship Equipment](https://ship.equipment/).
3. Create a new save in Tesseract mode. Choose Link or Linkle and whether to enter or generate your seed.

## Credits

Tesseract is built on [Ship of Harkinian](https://github.com/HarbourMasters/Shipwright), [libultraship](https://github.com/kenix3/libultraship), and the [Ocarina of Time decompilation project](https://github.com/zeldaret/oot). See the [upstream credits](docs/CREDITS.md) for the people and projects behind the port.
