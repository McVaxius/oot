# Tesseract Windows RC progress and ETA

## 2026-12-04 · America/Toronto

**First-day baseline.** **4 of 6 stages passed.** Build and regressions, the first playable fight, the campaign party, and seeded New Game+ passed on Windows. Progression and combat rewards (stage 3) and the final integrated release (stage 5) are open. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

| Launch affix pool | Committed `97baebd82` represented / target | Remaining | Integrated working source represented / target | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Creature prefixes (CP) | 51/100 | 49 | 51/100 | 49 |
| Creature suffixes (CS) | 21/100 | 79 | 23/100 | 77 |
| Equipment prefixes (EP) | 37/100 | 63 | 41/100 | 59 |
| Equipment suffixes (ES) | 38/100 | 62 | 38/100 | 62 |
| **Total** | **147/400** | **253** | **153/400** | **247** |

Each count uses unique catalog IDs found in the creature, gear, and Artifact tables, including EP096–100 and ES096–100. Seven affixes landed in the afternoon. Empty Banner reduced a frontal 4-HP hit to 3 and then 2 HP as its Wolfos packmates fell. Brightchannel added 3 damage to one Light target, and Riverchannel added 3 damage to each of two tethered Water targets. Clear Blood and Long Vigil reduced native Jabu tick damage from 4 to 3 and Long Vigil required exactly 100 Power. Gohma awarded both on rules 18, and matched rules-17 fights preserved the earlier rolls. Rescue Bow increased Rauru's low-HP potion heal from 320 to 352. Last Remedy increased the last-bottle heal from 320 to 400. Both dropped from Morpha on rules 20 and survived a cold load. The 15:22 EST integrated Windows build also contains Rallying Cry, Split Pack, Warmetal, Guardbreaker’s, Groundsplit and Braidbound. These six are outside the committed count. New files use rules 16 in the committed source. Rules 20 has passed fresh and New Game+ file creation on the integrated build. CP040 Saltbound, ES023 of the Clean Spring, and unapplied proposals are outside both counts. [Launch catalog](docs/tesseract-affix-catalog.md) · [Windows acceptance plan](docs/tesseract-plan.md#staged-implementation-and-acceptance)

**Completed Windows batch.** **5 of 5** techniques passed on the integrated Release and **5 of 5** landed locally. Impa L40 Hover Pivot, Impa L55 Decoy Feint, and Sheik L70 Smoke Screen landed in `89bc4b90f`. Nabooru L55 Riposte landed in `fc15c7667` and L70 Shield Stance in `b6ce3c1df`. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Other Windows results.** Ruto’s Long Tether and ordinary Water Guard both landed. Water Guard protected Link from a native fireball for 16 Power. A Hylian Shield bounce retained the ward and awarded zero Power. One fireball reached Link, Impa and the Hylian Shield in the same pass. The shield bounced it, Impa kept her HP, and Ruto received 16 Power once. A fresh fireball then damaged Impa. Fresh campaigns and New Game+ now use rules 16. Both cold-loaded on Windows, and the cleared rules-13 source file kept its original contents. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Verified local commits.** **21** on the local first-parent history through the Megaton Strike commit. Each delivered feature or new accepted Windows check counts once. The two stage reconciliations below used previously recorded runs and count toward the stage total.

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
- `0ecdeb09d` landed Impa's Twin Intercept after both cuts hit the same Dodongo at level 100.
- `c46b9f090` verified that Brightchannel preserved an armored Iron Knuckle's immunity to Rauru's Light Arrow.
- `72b97f259` landed Impa's Thrust Counter after it interrupted a native Moblin charge at level 70.
- `5b816afd2` landed Rescue Bow and Last Remedy after potion, Morpha reward, and cold-load checks.
- `806406261` verified Link's manual Shield Counter and Knight's Recovery against a native Wolfos.
- `70693edc1` verified Shield-break Combo against the same native Stalfos shield.
- `4b939bc00` landed Darunia’s Megaton Strike. The selected guard stayed broken for 49 ticks versus 37. Only the nearby enemy took shockwave damage.

The campaign-party stage closed in `8f9f65abe` and seeded New Game+ in `97baebd82`. The Water Temple key route worked with full and empty rosters, the carried purse bought new stock, and the cleared source remained independently playable.

**Remaining time.** With 253 affix identities left, an average of 10 verified identities per active day would take 26 active days for the pools. At 20 per active day it would take 13. Allowing another 3–6 active days for remaining field checks and the final Windows pass gives a **planning range of 16–32 active days**. At 3–4 active days per week that spans roughly **January 1 to February 19, 2027**. These are throughput scenarios. The December 3 batch landed 29 already-prepared gear entries, while the first seven on December 4 included new native combat and boss-drop proofs. The next daily entry can measure the change in committed identities.

**Observed batch times.** The five-technique batch took **2 hours 23 minutes** from the first successful integrated link at 08:27:51 EST to the last accepted Shield Stance check at 10:50:22 EST. All five had landed by 10:52:34 EST. That window includes a correction and rebuild. Earlier preparation and the first failed link preceded it. The first two equipment affixes took **21 minutes 8 seconds** from the 13:57:21 integrated link to their 14:18:29 commit. That interval covers combat, boss acquisition, equip and cold reload, with parallel workers. Source and fixture preparation preceded the link. All **4 of 4** equipment affixes in the shared build landed by 14:33:31 EST, **36 minutes 10 seconds** after link. Empty Banner used its earlier build. Rescue Bow and Last Remedy took **21 minutes 26 seconds** from the 14:42:18 EST integrated link to their 15:03:44 EST commit, with potion, Morpha reward, and cold-load checks in parallel. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)
