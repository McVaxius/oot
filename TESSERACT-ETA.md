# Tesseract Windows RC progress and ETA

## 2026-12-04 · America/Toronto

**First-day baseline.** No prior dated entry. **2 of 6 stages passed.** Stages 0 and 1 passed on Windows, stages 2–4 are in progress, and stage 5 awaits final integrated acceptance. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

| Launch affix pool | Committed `b6ce3c1df` represented / target | Remaining | Integrated working source represented / target | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Creature prefixes (CP) | 51/100 | 49 | 51/100 | 49 |
| Creature suffixes (CS) | 20/100 | 80 | 21/100 | 79 |
| Equipment prefixes (EP) | 35/100 | 65 | 37/100 | 63 |
| Equipment suffixes (ES) | 34/100 | 66 | 34/100 | 66 |
| **Total** | **140/400** | **260** | **143/400** | **257** |

Each count uses unique catalog IDs found in the creature, gear, and Artifact tables, including EP096–100 and ES096–100. The three extra working-source rows are CS022 Empty Banner and EP035–036 Brightchannel and Riverchannel. They are gated at rules 17, while fresh integrated files still use rules 16. Empty Banner awaits Windows acceptance and the two Magic prefixes await combat integration. All three remain outside the committed count and have no accepted gameplay result. CP040 Saltbound, ES023 of the Clean Spring, and unapplied proposals are outside both counts. Windows acceptance still requires evidence for each distinct mechanic. [Launch catalog](docs/tesseract-affix-catalog.md) · [Windows acceptance plan](docs/tesseract-plan.md#staged-implementation-and-acceptance)

**Completed Windows batch.** **5 of 5** techniques passed on the integrated Release and **5 of 5** landed locally. Impa L40 Hover Pivot, Impa L55 Decoy Feint, and Sheik L70 Smoke Screen landed in `89bc4b90f`. Nabooru L55 Riposte landed in `fc15c7667` and L70 Shield Stance in `b6ce3c1df`. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Separate Windows work.** Ruto’s Long Tether passed and landed in `7917d6bf3`. Earlier Water Guard checks showed that level 55 protected Link from the native fireball for 16 Power, while the level-54 and out-of-range controls let the fireball hit. The separate three-contact arbitration correction still awaits native confirmation. Empty Banner has an explicit rules-17 test build and its Windows acceptance is open. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Verified local commits.** **8** on the feature branch’s first-parent history for December 4 Toronto time, from 00:00 EST through `b6ce3c1df` at 10:52:34 EST. Count each commit with a verified feature or new accepted Windows evidence once. The report and cadence update in `d9a55e1a4` is excluded.

- `998e18662` landed Navi’s Focused Mark and Inspect Weakness.
- `840334ba9` landed Darunia’s Heavy Check and Hammer Line.
- `32242ade7` recorded the compact Fairy Aegis shield and independent ally-charge checks.
- `835537406` recorded the compact Fairy Aegis level gate and light-hit retention checks.
- `89bc4b90f` landed the two Impa techniques and Sheik’s Smoke Screen.
- `fc15c7667` landed Nabooru’s Riposte.
- `7917d6bf3` landed Ruto’s Long Tether.
- `b6ce3c1df` landed Nabooru’s Shield Stance.

**Completion ETA.** The five-technique batch took **2 hours 23 minutes** from the first successful integrated link at 08:27:51 EST to the last accepted Shield Stance check at 10:50:22 EST. All five had landed by 10:52:34 EST. That window includes a correction and rebuild. Earlier preparation and the first failed link preceded it. A revised release estimate needs a comparable affix batch with selection, acquisition, and combat verified. The prior January 15–February 25, 2027 range assumed repeated candidate and integrated replays. Weekly usage reached **78% at 10:57 EST**, with reset December 10 at 06:23:29 EST. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)
