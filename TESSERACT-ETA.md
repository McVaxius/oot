# Tesseract Windows RC progress and ETA

## 2026-12-04 · America/Toronto

**December 4 checkpoint.** **4 of 6 stages passed.** Build and regressions, the first playable fight, the campaign party, and seeded New Game+ passed on Windows. Progression and combat rewards (stage 3) and the final integrated release (stage 5) are open. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

| Launch affix pool | Committed at `526c823ae` | Remaining | Integrated working source | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Creature prefixes (CP) | 53/100 | 47 | 53/100 | 47 |
| Creature suffixes (CS) | 23/100 | 77 | 23/100 | 77 |
| Equipment prefixes (EP) | 41/100 | 59 | 41/100 | 59 |
| Equipment suffixes (ES) | 39/100 | 61 | 39/100 | 61 |
| **Total** | **156/400** | **244** | **156/400** | **244** |

Counts cover unique IDs with entries in the creature, gear, and Artifact tables, including EP096–100 and ES096–100. The December 4 count rose from 147 to 153 by 16:51 EST and reached 156 in the final batch. Rallying Cry and Split Pack added CS023–024, and Guardbreaker's, Groundsplit, Braidbound, and Warmetal added EP031, EP033–034, and EP038. Sixteen affix IDs landed on December 4, including Empty Banner, both elemental focus prefixes, both Poison suffixes, Rescue Bow, and Last Remedy. Empty Banner reduced a frontal 4-HP hit to 3 and then 2 HP as packmates fell. Brightchannel added 3 damage to one Light target, and Riverchannel added 3 to each of two tethered Water targets. Clear Blood and Long Vigil reduced native Jabu Poison ticks from 4 to 3, with Long Vigil requiring full Power. Both Poison suffixes dropped from Gohma on rules 18, and rules-17 controls preserved earlier rolls. Rescue Bow increased a low-HP potion heal from 320 to 352, and Last Remedy increased the last-bottle heal from 320 to 400. Both dropped from Morpha on rules 20 and survived cold loads.

The final batch added Grudging (CP053), Duelist (CP054) and First Aid (ES037) to the committed totals. Rauru's Fifth Note gained verified field behavior for an already-counted Artifact ID. CP040 Saltbound, ES023 of the Clean Spring and the four proposed rules-26 shop affixes remain outside the totals. Fresh campaigns and New Game+ now use rules 24. Both created and cold-loaded on Windows. [Launch catalog](docs/tesseract-affix-catalog.md) and [Windows acceptance plan](docs/tesseract-plan.md#staged-implementation-and-acceptance)

**Latest Windows checks.** All three newly counted affixes passed. A Grudging Wolfos changed its target from Saria to Link when Link's own bomb staggered it. A loose bomb preserved Saria as the target. Duelist backed away from close Z targeting and advanced at long range. First Aid healed 384 HP after a fairy revival, against 320 with neutral gear or after expiry. Morpha's earned First Aid focus survived a cold reload. Solar Aegis survived a native Hylian Shield bounce and absorbed a later unshielded hit. Twin Reflection dropped at Ganon's finale and survived a separate cold reopen. Both Spirit Mirror Artifacts now have direct finale, cold-load and field evidence. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Completed Windows batch.** **5 of 5** techniques passed on the integrated Release and **5 of 5** landed locally. Impa L40 Hover Pivot, Impa L55 Decoy Feint, and Sheik L70 Smoke Screen landed in `89bc4b90f`. Nabooru L55 Riposte landed in `fc15c7667` and L70 Shield Stance in `b6ce3c1df`. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Other Windows results.** Ruto’s Long Tether and ordinary Water Guard both landed. Water Guard protected Link from a native fireball for 16 Power. A Hylian Shield bounce retained the ward and awarded zero Power. One fireball reached Link, Impa and the Hylian Shield in the same pass. The shield bounced it, Impa kept her HP, and Ruto received 16 Power once. A fresh fireball then damaged Impa. The rules-16 run previously verified fresh and later-cycle creation and cold loading. The rules-20 run repeated the checks, carried 123,456,789 rupees into the new cycle, and preserved the cleared rules-13 source file. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Verified local commits.** **36** on the local first-parent history through `526c823ae`. Five more landed after the 31 recorded at `8f45f617f`. Each delivered feature or new accepted Windows check counts once. The two stage reconciliations below used previously recorded runs and count toward the stage total.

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
- `0b42ce9bd` landed Braidbound. Ruto's exact-target follow-up window grew from 100 to 130 frames, the cast at +115 dealt damage and spent 3 Mana, and a Morpha award survived a cold load.
- `c9d5d26e2` fixed Link's Dodge Counter. The Wolfos lost 4 HP at level 40 and 3 at level 39 from a Master Sword body hit 12 frames after the roll. Link retained 320 HP and spent zero reserve.
- `34c06b641` verified Solar Aegis at the native Ganon finale and on a separate cold reopen. The original 30-HP fight produced claim 127 and the Spirit Mirror. Twin Reflection's later finale check is recorded below.
- `0f1c4bc15` landed Biggoron's level-25 Guard Sweep. Both Stalfos took 4 HP and moved 21 units away from the protected ally, compared with 8.55 units at level 24.
- `8c4e49d3b` landed Warmetal. The same native Stalfos hit cost 11 total HP at full Power, compared with 13 at 99 Power or with neutral gear. Gohma awarded a Warmetal Field Coat on rules 21.
- `648e0b29a` landed Rallying Cry and Split Pack. Rallying Cry reduced a frontal arrow hit on the wounded peer from 2 HP to 1 during the timed armor window. Split Pack sent the nearer eligible Wolfos across its target while the other stayed put.
- `e4c86780c` advanced the committed default to rules 20 after separate Windows file creation and cold reopens for a fresh campaign and New Game+.
- `754a7b50f` verified Link's Focus Shot. A normal arrow corrected its yaw by up to 159 units at level 69 and 372 at level 70 under a native lock, and by zero at level 70 without a lock. Each release spent one arrow.
- `e34c3184a` landed Sheik's level-100 Twin Needles. Two exposed Stalfos each fell from 10 HP to 6. Sheik earned 12 Power once and spent zero Mana. Level 99 left both at 10 HP.
- `8f45f617f` landed the two Forge Hammer prefixes. Guardbreaker's extended the observed stagger from 37 to 49 ticks. Groundsplit raised Hammer Line damage from 5 to 7 on each of two grounded Stalfos. King Dodongo awarded a Guardbreaker's Forge Hammer that survived a cold load. Groundsplit's individual boss award is still open.
- `89c01454d` shortened Rauru's next cast from nine ticks to four after a successful Fifth Note interrupt. The following cast returned to nine.
- `2059794e1` landed First Aid after the revival, potion, Morpha award and cold-load checks.
- `0bdf27fd0` landed Grudging and Duelist after their native targeting, spacing and previous-rule comparisons.
- `c82c3cc6d` enabled rules 24 for fresh campaigns and New Game+. The new cycle kept the purse and a recruited Navi's mastery while resetting her to level 1.
- `526c823ae` landed the Solar Aegis and Twin Reflection field effects. The new shield and finale checks completed both Spirit Mirrors without adding catalog IDs.

The campaign-party stage closed in `8f9f65abe` and seeded New Game+ in `97baebd82`. The Water Temple key route worked with full and empty rosters, the carried purse bought new stock, and the cleared source remained independently playable.

**Remaining time.** With 244 affix identities left in committed source, 10 verified IDs per active day would take 25 active days for the pools. At 20 per day it would take 13. The existing allowance of 3–6 active days for remaining field checks and the final Windows pass gives a **planning range of 16–31 active days**. These are throughput scenarios carried forward from the earlier forecast. December 3 landed 29 already-prepared gear entries. The partial December 4 record includes new combat, acquisition, and cold-load checks, so it does not establish a daily rate.

**Observed batch times.** The five-technique batch took **2 hours 23 minutes** from the first successful integrated link at 08:27:51 EST to the last accepted Shield Stance check at 10:50:22 EST. All five had landed by 10:52:34 EST. That window includes a correction and rebuild. Earlier preparation and the first failed link preceded it. The first two equipment affixes took **21 minutes 8 seconds** from the 13:57:21 integrated link to their 14:18:29 commit. That interval covers combat, boss acquisition, equip and cold reload, with parallel workers. Source and fixture preparation preceded the link. All **4 of 4** equipment affixes in the shared build landed by 14:33:31 EST, **36 minutes 10 seconds** after link. Empty Banner used its earlier build. Rescue Bow and Last Remedy took **21 minutes 26 seconds** from the 14:42:18 EST integrated link to their 15:03:44 EST commit, with potion, Morpha reward, and cold-load checks in parallel. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

The final shared Release linked at 17:10:13 EST. Its three new affix IDs were locally committed by 17:38:34 EST, **28 minutes 21 seconds** later. The rules-24 default landed at 17:39:06 EST after the fresh and New Game+ checks. The interval measures verification and landing of features whose source and fixtures were already prepared.
