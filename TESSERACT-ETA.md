# Tesseract Windows RC progress and ETA

## 2026-12-04 · America/Toronto

**First-day baseline.** No prior dated entry. **2 of 6 stages passed.** Stages 0 and 1 passed on Windows, stages 2–4 are in progress, and stage 5 awaits final integrated acceptance. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

| Launch affix pool | Committed `b4ee5364d` represented / target | Remaining | Integrated working source represented / target | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Creature prefixes (CP) | 51/100 | 49 | 51/100 | 49 |
| Creature suffixes (CS) | 21/100 | 79 | 21/100 | 79 |
| Equipment prefixes (EP) | 37/100 | 63 | 37/100 | 63 |
| Equipment suffixes (ES) | 36/100 | 64 | 36/100 | 64 |
| **Total** | **145/400** | **255** | **145/400** | **255** |

Each count uses unique catalog IDs found in the creature, gear, and Artifact tables, including EP096–100 and ES096–100. Five affixes landed in the afternoon. Empty Banner reduced a frontal 4-HP hit to 3 and then 2 HP as its Wolfos packmates fell. Brightchannel added 3 damage to one Light target, and Riverchannel added 3 damage to each of two tethered Water targets. Clear Blood and Long Vigil reduced native Jabu tick damage from 4 to 3 and Long Vigil required exactly 100 Power. Gohma awarded both on rules 18, and matched rules-17 fights preserved the earlier rolls. Fresh files use rules 16. CP040 Saltbound, ES023 of the Clean Spring, and unapplied proposals are outside both counts. [Launch catalog](docs/tesseract-affix-catalog.md) · [Windows acceptance plan](docs/tesseract-plan.md#staged-implementation-and-acceptance)

**Completed Windows batch.** **5 of 5** techniques passed on the integrated Release and **5 of 5** landed locally. Impa L40 Hover Pivot, Impa L55 Decoy Feint, and Sheik L70 Smoke Screen landed in `89bc4b90f`. Nabooru L55 Riposte landed in `fc15c7667` and L70 Shield Stance in `b6ce3c1df`. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Other Windows results.** Ruto’s Long Tether and ordinary Water Guard both landed. Water Guard protected Link from a native fireball for 16 Power. A Hylian Shield bounce retained the ward and awarded zero Power. One fireball reached Link, Impa and the Hylian Shield in the same pass. The shield bounced it, Impa kept her HP, and Ruto received 16 Power once. A fresh fireball then damaged Impa. Fresh campaigns and New Game+ now use rules 16. Both cold-loaded on Windows, and the cleared rules-13 source file kept its original contents. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Verified local commits.** **14** on the local first-parent history, from midnight through the Poison suffix commit at 14:33:31 EST. Count each commit with a verified feature or new accepted Windows evidence once. Report-only updates are excluded.

- `998e18662` landed Navi’s Focused Mark and Inspect Weakness.
- `840334ba9` landed Darunia’s Heavy Check and Hammer Line.
- `32242ade7` recorded the compact Fairy Aegis shield and independent ally-charge checks.
- `835537406` recorded the compact Fairy Aegis level gate and light-hit retention checks.
- `89bc4b90f` landed the two Impa techniques and Sheik’s Smoke Screen.
- `fc15c7667` landed Nabooru’s Riposte.
- `7917d6bf3` landed Ruto’s Long Tether.
- `b6ce3c1df` landed Nabooru’s Shield Stance.
- `05d97d29b` enabled rules 16 for fresh campaigns and New Game+.
- `2cc9fb0ef` landed Ruto’s ordinary Water Guard and shield priority.
- `6d84539d2` protected a companion when the same projectile touched Link and his shield.
- `c114535f1` landed both focus prefixes after native acquisition, gear-menu equip, cold reload and combat.
- `1401fd93b` landed Empty Banner after the guarded 4/3/2 damage check.
- `b4ee5364d` landed both Poison suffixes with native acquisition and wearer, Power and version controls.

**Completion ETA.** The five-technique batch took **2 hours 23 minutes** from the first successful integrated link at 08:27:51 EST to the last accepted Shield Stance check at 10:50:22 EST. All five had landed by 10:52:34 EST. That window includes a correction and rebuild. Earlier preparation and the first failed link preceded it. The first two equipment affixes took **21 minutes 8 seconds** from the 13:57:21 integrated link to their 14:18:29 commit. That interval covers combat, boss acquisition, equip and cold reload, with parallel workers. Source and fixture preparation preceded the link. All **4 of 4** equipment affixes in the shared build landed by 14:33:31 EST, **36 minutes 10 seconds** after link. Empty Banner used its earlier build and is counted separately. The old January 15 to February 25, 2027 estimate used duplicate candidate and integrated replays. The field and equipment samples show the new verification cadence. A calendar ETA also needs preparation time and throughput for the remaining affix families, campaign routes and final regression. Work resumed on December 4 after the user retired the earlier one-time quota cutoff. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)
