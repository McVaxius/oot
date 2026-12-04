# Tesseract Windows RC progress and ETA

## 2026-12-04 · America/Toronto

**First-day baseline.** No prior dated entry. **2 of 6 stages passed.** Stages 0 and 1 passed on Windows, stages 2–4 are in progress, and stage 5 awaits final integrated acceptance. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

| Launch affix pool | Committed `2cc9fb0ef` represented / target | Remaining | Integrated working source represented / target | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Creature prefixes (CP) | 51/100 | 49 | 51/100 | 49 |
| Creature suffixes (CS) | 20/100 | 80 | 21/100 | 79 |
| Equipment prefixes (EP) | 35/100 | 65 | 37/100 | 63 |
| Equipment suffixes (ES) | 34/100 | 66 | 34/100 | 66 |
| **Total** | **140/400** | **260** | **143/400** | **257** |

Each count uses unique catalog IDs found in the creature, gear, and Artifact tables, including EP096–100 and ES096–100. The working source adds CS022 Empty Banner and EP035–036 Brightchannel and Riverchannel at rules 17. Seed OTESS `2143` selected Empty Banner at rules 17 and Cindering at rules 16 in the Forest Temple. Empty Banner still needs a measured change in frontal damage while the Wolfos is braced. The two equipment prefixes await combat integration. CP040 Saltbound, ES023 of the Clean Spring, and unapplied proposals are outside both counts. [Launch catalog](docs/tesseract-affix-catalog.md) · [Windows acceptance plan](docs/tesseract-plan.md#staged-implementation-and-acceptance)

**Completed Windows batch.** **5 of 5** techniques passed on the integrated Release and **5 of 5** landed locally. Impa L40 Hover Pivot, Impa L55 Decoy Feint, and Sheik L70 Smoke Screen landed in `89bc4b90f`. Nabooru L55 Riposte landed in `fc15c7667` and L70 Shield Stance in `b6ce3c1df`. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Other Windows results.** Ruto’s Long Tether and ordinary Water Guard both landed. Water Guard protected Link from a native fireball for 16 Power. A Hylian Shield bounce retained the ward and awarded zero Power. The case where the same pass hits Link’s body, a companion, and Link’s shield remains open. Fresh campaigns and New Game+ now use rules 16. Both cold-loaded on Windows, and the cleared rules-13 source file kept its original contents. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Verified local commits.** **10** on the feature branch’s first-parent history for December 4 Toronto time, from 00:00 EST through `2cc9fb0ef` at 11:20:59 EST. Count each commit with a verified feature or new accepted Windows evidence once. Report-only updates are excluded.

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

**Completion ETA.** The five-technique batch took **2 hours 23 minutes** from the first successful integrated link at 08:27:51 EST to the last accepted Shield Stance check at 10:50:22 EST. All five had landed by 10:52:34 EST. That window includes a correction and rebuild. Earlier preparation and the first failed link preceded it. A revised release estimate needs a comparable affix batch with selection, acquisition, and combat verified. The prior January 15–February 25, 2027 range assumed repeated candidate and integrated replays. The run paused at **81% weekly usage** on December 4. The weekly reset is December 10 at 06:23:29 EST. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)
