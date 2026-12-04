# Tesseract Windows RC progress and ETA

## 2026-12-04 · America/Toronto

**First-day baseline.** No prior dated entry. **2 of 6 stages passed.** Stages 0 and 1 passed on Windows, stages 2–4 are in progress, and stage 5 awaits final integrated acceptance. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

| Launch affix pool | Committed `835537406` represented / target | Remaining | Integrated working source represented / target | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Creature prefixes (CP) | 51/100 | 49 | 51/100 | 49 |
| Creature suffixes (CS) | 20/100 | 80 | 20/100 | 80 |
| Equipment prefixes (EP) | 35/100 | 65 | 35/100 | 65 |
| Equipment suffixes (ES) | 34/100 | 66 | 34/100 | 66 |
| **Total** | **140/400** | **260** | **140/400** | **260** |

Both source inventories contain the same unique catalog IDs. The count includes EP096–100 and ES096–100 from the dedicated Artifact table. CP040 Saltbound and ES023 of the Clean Spring are excluded because the selectors do not enable them. These counts measure selector representation. Windows acceptance requires evidence for each distinct mechanic. [Launch catalog](docs/tesseract-affix-catalog.md) · [Windows acceptance plan](docs/tesseract-plan.md#staged-implementation-and-acceptance)

**Current Windows batch.** **3 of 5** techniques passed on the integrated Release. Impa L40 Hover Pivot, Impa L55 wounded-ally feint, and Sheik L70 Smoke Screen passed. Nabooru L55 Riposte and L70 Shield Stance remain open. **0 of 5** batch techniques have landed in verified local commits. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Verified local commits.** **4** on the feature branch’s first-parent history for December 4 Toronto time, from 00:00 EST through `835537406` at 08:17:55 EST. Count each commit that lands a verified feature or new accepted Windows evidence once. Daily report updates are excluded.

- `998e18662` landed Navi’s Focused Mark and Inspect Weakness.
- `840334ba9` landed Darunia’s Heavy Check and Hammer Line.
- `32242ade7` recorded the compact Fairy Aegis shield and independent ally-charge checks.
- `835537406` recorded the compact Fairy Aegis level gate and light-hit retention checks.

**Completion ETA.** A revised range is pending. The earlier forecast was 23–33 active workdays, roughly January 15–February 25, 2027 at 3–4 active days per week. It included repeated candidate and integrated replays. Use actual elapsed time and verified outcomes from the first comparable completed batch under the integrated-first Windows test cadence. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)
