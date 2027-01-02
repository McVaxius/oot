# Tesseract progress and ETA

## Milestone 4 · January 2, 2027

**[Plan complete](docs/tesseract-plan-4.md) · Paused before implementation.** The current playable release is [v0.0.0.26](https://github.com/McVaxius/oot/releases/tag/v0.0.0.26). No release date has been set for Milestone 4.

The first raid is an expanded Great Deku Tree. A suspicious storyteller in Kokiri Forest offers the trip in New Game+. The three sub-bosses and the super boss each have a small gear pool with higher-tier affixes. Each raid can be cleared once per cycle. Later raids will follow the main story’s dungeon order where practical.

**Resume here** · Use an existing New Game+ file to prove the trip from the stranger to the first new room and back. Check that a cleared Original file stays ineligible and the normal dungeon remains unchanged. Then defeat the first sub-boss, save and reopen the game. Confirm the boss stays defeated and the party keeps exactly one reward. Use that work to estimate the rest of the route.

The remaining work covers the other three fights, save compatibility, boss affixes, pack sizes, the optional +5 cheat restriction, nicknames, companion reactions, hero appearances, alternate outfits and Windows and Linux verification. The shared adult looks still need an unlock condition.

## Milestone 3 complete · January 2, 2027

[Download v0.0.0.26 for Windows or Linux](https://github.com/McVaxius/oot/releases/tag/v0.0.0.26) · [Rauru and Malon on Death Mountain Trail](docs/tesseract-plan-3.md#rauru-and-malon-on-death-mountain-trail) shows Rauru’s new stride and the fix for Malon’s gray arm at both ages. Adult Malon with both the Ranch Crook and Reed Buckler brings the total to 1,621 distinct starting loadouts. All 840 planned extra loadouts and all 12,333 legal equipment pairs remain covered.

[Build 53301149525](https://github.com/McVaxius/oot/actions/runs/53301149525) used `131a29214` for the Windows x64 ZIP (40,159,433 bytes) and Linux x86-64 AppImage (43,828,416 bytes). Young Linkle on Windows and adult Linkle on Linux walked and turned with Rauru and Malon in the Temple of Time. Both games saved through the pause menu. Fresh launches restored the party, Channeling Rod, Star Lens, Ranch Crook and Reed Buckler. Both saves stayed byte-for-byte unchanged (Windows 89,653 bytes, Linux 89,692 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**Classic coverage at closure** · We verified 2,075 of 2,540 contexts (81.69%) and 991 of 1,091 placements (90.83%). [All 465 exceptions](docs/tesseract-plan-3.md#what-the-465-unverified-contexts-represent) remain in the catalog without visual credit. We saw the same placement under other conditions for 306 of them. The other 159 cover 100 placements with no readable view. We found no supported way to display those missing views in this version.

**[Eight new Classic views](docs/tesseract-plan-3.md#saria-mido-and-the-courtyard-guards)** · Saria, Mido and two courtyard guards bring the review to **2,075 of 2,540 contexts across 991 of 1,091 placements**. These five visits used the game code from v0.0.0.25 with Enemy Randomizer enabled for character loading. The courtyard views also used Ship’s developer camera.

**[Download v0.0.0.25 for Windows or Linux](https://github.com/McVaxius/oot/releases/tag/v0.0.0.25)** · Ship’s developer shortcut now [returns control in the Temple of Time](docs/tesseract-plan-3.md#leaving-zeldas-memory-early) without crashing or leaving the screen gray. Since v0.0.0.24, 64 additional Classic views brought the total to 2,062 of 2,540 contexts across 978 of 1,091 placements.

[Build 53284739649](https://github.com/McVaxius/oot/actions/runs/53284739649) used `388e1322c` for the Windows x64 ZIP (40,159,226 bytes) and Linux x86-64 AppImage (43,828,416 bytes). In the Temple of Time, young Linkle walked with Granny and the Lakeside Scientist on Windows. Adult Linkle walked with the Scientist and the Poe Collector on Linux. Both parties kept their Channeling Rods. Fresh launches reopened the saves byte-for-byte unchanged (Windows 89,387 bytes, Linux 89,427 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.24](https://github.com/McVaxius/oot/releases/tag/v0.0.0.24)** · [Compare the equipped Channeling Rod](docs/tesseract-plan-3.md#channeling-rods-in-action) on Granny, the Lakeside Scientist and the Poe Collector. Four new combat views bring the total to 431. Seven more Classic views since v0.0.0.23 bring coverage to 1,998 of 2,540 contexts across 940 of 1,091 placements.

[Build 53259909041](https://github.com/McVaxius/oot/actions/runs/53259909041) used `bae407201` for the Windows x64 ZIP (40,159,197 bytes) and Linux x86-64 AppImage (43,828,416 bytes). In the Temple of Time, young Linkle traveled with Granny and the Scientist on Windows. Adult Linkle traveled with the Scientist and the Collector on Linux. Both parties kept their rods. Fresh launches reopened the saves byte-for-byte unchanged (Windows 89,387 bytes, Linux 89,427 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.23](https://github.com/McVaxius/oot/releases/tag/v0.0.0.23)** · After an age change at the Master Sword, Link and Linkle now [stand apart for the greeting](docs/tesseract-plan-3.md#a-greeting-at-the-master-sword). Both leads passed the check in both directions. At release the Classic review covered 1,991 of 2,540 contexts across 937 of 1,091 placements.

[Build 53248957524](https://github.com/McVaxius/oot/actions/runs/53248957524) used `d01037672` for the Windows x64 ZIP (40,158,481 bytes) and Linux x86-64 AppImage (43,828,416 bytes). Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time. Fresh processes reopened both saves byte-for-byte unchanged (Windows 89,106 bytes, Linux 89,145 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

[Young Linkle and adult Link](docs/tesseract-plan-3.md#meeting-the-opposite-hero-at-both-ages) complete the four visitor views at the Temple of Time. Both introductions ended with a visible recruitment notice. [Watch Link and Linkle ride with the party](README.md#riding-with-a-party). Both Windows runs showed Ruto and the Guard leaving play and rejoining after dismount. [Compare the field run and Navi’s three forms](README.md#on-the-road-with-linkle). The [retakes](docs/tesseract-plan-3.md#what-the-retakes-show) cover 18 flagged movement takes and 25 combat takes, including two cases where Ruto should skip her rescue. The [daytime Running Man](docs/tesseract-plan-3.md#the-runner-and-the-meadow-sky) completes the bridge pair. Of the [465 unverified Classic contexts](docs/tesseract-plan-3.md#what-the-465-unverified-contexts-represent), 306 refer to placements seen on another layer. The other 159 cover 100 placements with no readable view. None count as verified. Further progress depends on finding another way to see these scenes in the existing game. There is no reliable ETA for that.

**Pace through January 2, 1:25 a.m. Eastern** · From the [last December 31 commit](https://github.com/McVaxius/oot/commit/48bfcd97d42db65db8a8264b08433919be8bf2bc) to the [last January 1 commit](https://github.com/McVaxius/oot/commit/d01037672ded2839e84b6d5cd07fa7c27efb190a), Classic coverage rose from 1,715 to 1,985 contexts and from 847 to 936 placements. The first four commits on January 2 added 11 contexts across four more placements and fixed the three Channeling Rod grips. At that point the pace depended on scene access and camera angles.

**Classic footage since v0.0.0.22** · 128 more views across 74 additional placements. [Beyond the opening camera](docs/tesseract-plan-3.md#beyond-the-opening-camera) adds 36 views to the earlier [clock](docs/tesseract-plan-3.md#when-the-clock-changes-during-entry) and [camera checks](docs/tesseract-plan-3.md#at-the-edges-of-the-picture). That brought coverage to 2,062 contexts and 978 placements at v0.0.0.25. [Ingo’s five Ranch visits](docs/tesseract-plan-3.md#ingo-on-the-day-and-night-shifts) brought the review to 2,003 contexts after v0.0.0.24. [Darunia in the Chamber of the Sages](docs/tesseract-plan-3.md#darunia-at-night) adds both night layers with Time Sync enabled. [Young Link in the Temple memory](docs/tesseract-plan-3.md#young-link-in-the-temple-memory) brings the player starts to 70 of 129. [Malon’s prize cow](docs/tesseract-plan-3.md#the-cow-in-both-time-periods) appears in young Link’s house at noon and midnight with the reward shared across ages. After v0.0.0.23, [two more Kokiri](docs/tesseract-plan-3.md#two-kokiri-during-navis-flight) became visible during Navi’s flight with the draw distance increased and Kokiri fade disabled. The preview includes [Link at the edge of the altar shot](docs/tesseract-plan-3.md#what-the-classic-camera-can-show) and [five daytime Gold Skulltulas](docs/tesseract-plan-3.md#gold-skulltulas-in-daylight) with **Nighttime GS Always Spawn** enabled. [Twinrova after the merge](docs/tesseract-plan-3.md#twinrova-after-the-merge) now covers seven views across four placements, including the title preview. See [Ingo after the race](docs/tesseract-plan-3.md#ingo-after-the-race) and [both bridge finishes and Meadow skies](docs/tesseract-plan-3.md#the-runner-and-the-meadow-sky). [Ruto upstairs and young Link in the Tomb](docs/tesseract-plan-3.md#ruto-above-the-channel) join the [Temple rain, Ranch horses and armor](docs/tesseract-plan-3.md#blue-rain-and-the-edge-of-the-armor), [Medigoron and the Ruby](docs/tesseract-plan-3.md#medigoron-and-the-gorons-ruby) and [the six seals](docs/tesseract-plan-3.md#young-link-at-the-six-seals). [All remaining appearances](docs/tesseract-plan-3.md#which-classic-appearances-remain).

**[Previous preview · v0.0.0.22](https://github.com/McVaxius/oot/releases/tag/v0.0.0.22)** · A prepared Classic visit inside Jabu-Jabu now reaches [the channel across from Ruto](docs/tesseract-plan-3.md#across-the-channel-in-jabu-jabu). Together with [13 more views](docs/tesseract-plan-3.md#from-the-torch-floor-to-the-rope-bridge), this brings the Classic review to 1,947 of 2,540 contexts across 917 of 1,091 placements.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/53191385698) use `d1fbe82ad`. Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time. Fresh processes reopened the saves byte-for-byte unchanged (Windows 89,106 bytes, Linux 89,146 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.21](https://github.com/McVaxius/oot/releases/tag/v0.0.0.21)** · The Hyrule Guard [keeps his spear on the attacker](docs/tesseract-plan-3.md#keeping-the-spear-on-the-attacker) through Mastered Brace. See the new [Shield Counter replay](docs/tesseract-milestone3/Gameplay/shield-reply.webp) for [issue #13](https://github.com/McVaxius/oot/issues/13), [all four leads on an incline](docs/tesseract-plan-3.md#walking-and-running-on-the-incline) and [25 new Classic views](docs/tesseract-plan-3.md#two-sides-of-the-castle-gate). Between v0.0.0.20 and v0.0.0.21, the Classic review added 89 contexts for a total of 1,933 of 2,540 across 909 of 1,091 placements.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/53182513659) use `8ee59e92b`. Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time. Both pause saves reopened byte-for-byte unchanged in fresh processes (Windows 89,106 bytes, Linux 89,145 bytes). The Linux check used the extracted AppImage on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.20](https://github.com/McVaxius/oot/releases/tag/v0.0.0.20)** · Adult Ruto keeps the markings on her arm and fin when she raises the [Reed Buckler](docs/tesseract-plan-3.md#ruto-and-the-reed-buckler). All six casts across both ages kept their colors. The [latest Classic views](docs/tesseract-plan-3.md#gold-skulltulas-at-dusk) bring coverage to 1,844 of 2,540 contexts across 866 of 1,091 placements.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/53097539881) use `d712001ed`. Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time. A fresh process reopened each save byte-for-byte unchanged (Windows 89,106 bytes, Linux 89,148 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.19](https://github.com/McVaxius/oot/releases/tag/v0.0.0.19)** · [Six followers at the Temple doorway](docs/tesseract-plan-3.md#how-the-party-clears-the-doorway) now stop clear of the left pillar. Saria briefly overlaps the pillar while turning. The [Classic review](docs/tesseract-plan-3.md#what-falls-from-the-iron-knuckle) adds 22 contexts, including two armor breaks and Ingo inside the corral.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/53084436582) use `c5b96d7d3`. Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time. Both saved and reopened the file in a fresh process. Both saves stayed byte-for-byte identical (Windows 89,106 bytes, Linux 89,148 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.18](https://github.com/McVaxius/oot/releases/tag/v0.0.0.18)** · [Shield Counter](docs/tesseract-plan-3.md#behind-the-shield) shows Link and Linkle drawing the blade back and staying low through impact. The Windows opening showed “one girl” for Linkle and “one boy” for Link with the English text selected.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/53068853593) use `3e8b25a8d`. Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time. Both saved and reopened the file in a fresh process. The saves stayed byte-for-byte identical (Windows 89,106 bytes, Linux 89,148 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.17](https://github.com/McVaxius/oot/releases/tag/v0.0.0.17)** · [Focused Mark](docs/tesseract-plan-3.md#navis-mark-above-the-shield) stays above a raised shield. [Saria](docs/tesseract-plan-3.md#saria-hits-two-targets) hits two Tektites with one Split Shot, and [Rauru](docs/tesseract-plan-3.md#rauru-and-the-green-flame) extinguishes a Bubble’s flame.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/52900920837) use `b83c3a617`. Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time. Both saved and reopened the file in a fresh process. The saves stayed byte-for-byte identical (Windows 89,106 bytes, Linux 89,148 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.16](https://github.com/McVaxius/oot/releases/tag/v0.0.0.16)** · [Granny casts with both arms](docs/tesseract-plan-3.md#granny-casts-with-both-arms). [King Zora grips his spear](docs/tesseract-plan-3.md#a-spear-in-the-palm), and [followers stay on the trail](docs/tesseract-plan-3.md#turning-on-death-mountain-trail) near steep walls.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/52890166601) were built from `00c22174d`. Young Linkle on Windows and adult Linkle on Linux each moved with Epona in the Temple of Time, saved and reopened the file in a fresh process. Both saves stayed byte-for-byte identical (Windows 89,106 bytes, Linux 89,150 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.15](https://github.com/McVaxius/oot/releases/tag/v0.0.0.15)** · [See who gets guard cover](docs/tesseract-plan-3.md#who-gets-the-guard). A blue V marks a successful Burst block. [Nabooru at Lake Hylia](docs/tesseract-plan-3.md#sun-mirror-at-lake-hylia) and [young Malon in the Fire Temple](docs/tesseract-plan-3.md#relief-after-the-dive) complete the visual review of all 55 automatic ally Bursts.

The [Windows and Linux packages](https://github.com/McVaxius/oot/actions/runs/52874326045) use `8e7ca7770`. Young Linkle on Windows and adult Linkle on Linux moved with Epona in the Temple of Time and saved. Both files reopened byte-for-byte unchanged in fresh processes (Windows 89,106 bytes, Linux 89,148 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.14](https://github.com/McVaxius/oot/releases/tag/v0.0.0.14)** · [Watch Granny warn Link during a dive](docs/tesseract-plan-3.md#the-warning-during-a-dive). Party warnings now move clear of the enemy name and effect.

The [Windows and Linux builds](https://github.com/McVaxius/oot/actions/runs/52839970134) passed on `4cc90c380`. Young Linkle on Windows and adult Linkle on Linux each moved with Epona in the Temple of Time, saved and reopened the file in a fresh process. Both saves stayed byte-for-byte identical (Windows 89,106 bytes, Linux 89,148 bytes). The extracted AppImage ran on a pre-AVX Xeon X5670 with a GTX 960.

**[Previous preview · v0.0.0.13](https://github.com/McVaxius/oot/releases/tag/v0.0.0.13)** · Read the [recruitment notices](docs/tesseract-plan-3.md#recruitment-notices-at-four-counters) on the customer side of four counters and [beside the forge](docs/tesseract-plan-3.md#at-the-blade-shop). Once the King thaws, follow the [supply request](docs/tesseract-plan-3.md#king-zoras-supply-request) from the throne to the path toward Zora’s Fountain.

The [Windows and Linux builds](https://github.com/McVaxius/oot/actions/runs/52823841871) passed on `9e4a7f509`. Young Linkle on Windows and adult Linkle on Linux each traveled with Epona in the Temple of Time. After a pause save and a separate launch, both saves were byte-for-byte unchanged (Windows 89,106 bytes, Linux 89,148 bytes). The Linux test used the extracted AppImage on a pre-AVX Xeon X5670 with a GTX 960.

[Windows and Linux builds](https://github.com/McVaxius/oot/actions/runs/52794976247) passed for `f7bc858b7`. See [King Zora’s guard](docs/tesseract-plan-3.md#king-zora-raises-his-guard) and [Fado’s two-handed cast](docs/tesseract-plan-3.md#fado-casts-with-both-hands).

**After the preview** · [Watch the revised shield counters](docs/tesseract-plan-3.md#a-shield-in-front) on `cb707c9f6`. All four opposite-hero forms bring the shield forward and finish the sword reply. This change is on the development branch.

**Milestone 3 is open.** The [individual audit](docs/tesseract-plan-3.md#individual-verification-plan) now covers movement and Basic attacks for all 59 forms, plus the agreed equipment review. All 649 endgame actions have a readable result. The [Temple doorway](docs/tesseract-plan-3.md#how-the-party-clears-the-doorway) and [equipped attacks](docs/tesseract-plan-3.md#equipment-during-attacks) now have individual checks. Some movement transitions, visible gear fits and Classic story appearances remain open. [Watch the before-and-after comparisons](docs/tesseract-plan-3.md#movement-and-combat-comparisons). Start with the two carpenters. Both stand, step and turn. The Gorons walk at low speed and roll to catch up. Allies choose their own attacks and Bursts through Tactics.

**[Previous preview · v0.0.0.12](https://github.com/McVaxius/oot/releases/tag/v0.0.0.12)** · King Zora raises his hands in front of the mantle. Fado now reaches forward before the shot. Allies no longer gain hit Power when a Stalfos ignores their seeds.

In the Temple of Time, young Linkle traveled with Epona on Windows and adult Linkle traveled with her on Linux. Both pause saves reopened byte-for-byte unchanged in a new process (Windows 89,106 bytes, Linux 89,148 bytes). The Linux check used the extracted AppImage on a pre-AVX Xeon X5670 with a GTX 960.

**Gameplay guide delivered.** The [98-second guide](docs/tesseract-milestone3/00l-Campaign-guide.mp4) and [README gallery](README.md#gameplay) show the inventory, all eight equipment slots, a sword swap, the resulting Stats totals, gambits and other campaign features. The [fresh Stats comparison](docs/tesseract-plan-3.md#stats-layout-correction) uses the corrected layout.

**Individual review** · The [review records](docs/tesseract-plan-3.md#individual-review-records) count each form and action once. The [equipment comparisons](docs/tesseract-plan-3.md#equipment-during-level-10-and-25-actions) show why a saved loadout and a readable attack need separate checks.

| Category | Evidence | Coverage |
| --- | ---: | ---: |
| README gameplay gallery | Published in the development branch | 100% |
| Forms with a readable movement view | 59 / 59 | 100% |
| [Leads swimming and rejoining the party](docs/tesseract-plan-3.md#back-to-shore-at-lake-hylia) | 4 / 4 | 100% |
| [Turns on Death Mountain Trail](docs/tesseract-plan-3.md#turning-on-death-mountain-trail) | 59 / 59 | 100% |
| [Adult leads mounting, riding and dismounting](docs/tesseract-plan-3.md#riding-in-hyrule-field) | 2 / 2 | 100% |
| Readable Basic attacks | 59 / 59 | 100% |
| Readable Signature techniques | 55 / 55 | 100% |
| Readable automatic ally Bursts | 55 / 55 | 100% |
| Readable player Bursts | 4 / 4 | 100% |
| Endgame actions reviewed | 649 / 649 | 100% |
| Endgame actions with a readable result | 649 / 649 | 100% |
| [Forms with a readable equipped combat example](docs/tesseract-plan-3.md#equipment-during-attacks) | 59 / 59 | 100% |
| Additional loadouts checked in motion and after saving | 840 / 840 | 100% |
| Legal two-slot combinations recorded by form | 12,333 / 12,333 | 100% |
| Forms with every exact starting loadout recorded (reference) | 35 / 59 | 59.3% |
| Recorded starting loadouts by form (reference) | 1,621 / 4,106,019 | 0.0395% |
| Recorded main-hand and off-hand pairings by form | 410 / 410 | 100.0% |
| Recorded individual base items by form and slot | 672 / 672 | 100% |
| Predicted idle prop groups with a recorded input | 158 / 158 | 100.0% |
| [Readable Classic story contexts](docs/tesseract-plan-3.md#which-classic-appearances-remain) | 2,075 / 2,540 | 81.69% |
| Ordinary scene appearances | 1,655 / 1,813 | 91.29% |
| Cutscene actor appearances | 344 / 598 | 57.53% |
| Cutscene starts | 76 / 129 | 58.91% |
| Authored placements represented by those views | 991 / 1,091 | 90.83% |
| [Distinct campaign appearances](docs/tesseract-plan-3.md#counting-the-campaign-appearances) | 212 / 212 | 100% |
| [Campaign appearances against the original catalog](docs/tesseract-plan-3.md#campaign-appearances-already-on-camera) | 212 / 224 | 94.6% |

[Granny’s right arm](docs/tesseract-plan-3.md#granny-casts-with-both-arms) is visible during Herbal Remedy and on the Trail. [Seven Classic scenes](docs/tesseract-plan-3.md#from-the-sapphire-to-the-nocturne) add 21 views, including the moving shadow at the well.

**Equipment in combat** · [All 42 forms that accept hand items](docs/tesseract-plan-3.md#equipment-during-attacks) have a readable action with one equipped. The other 17 wear gear elsewhere. [Granny and the Scientist now carry their rods](docs/tesseract-plan-3.md#channeling-rods-in-action). The Poe Collector’s existing stick gains a blue crystal. The [four unresolved entrances](docs/tesseract-plan-3.md#four-entrances-without-landing-points) have no corresponding player starts in the archive. Those references add no Classic views.

**Guard and movement review** · [Mastered Brace](docs/tesseract-plan-3.md#keeping-the-spear-on-the-attacker) now keeps the spear on the attacker through impact. The two angles brought the count to 427 readable equipped combat examples. The four rod casts bring it to 431. The [incline comparison](docs/tesseract-plan-3.md#walking-and-running-on-the-incline) shows both leads at both ages walking, running, drawing, guarding and stowing.

**Action review** · All 649 endgame actions have at least one readable result. The [Kokiri comparison](docs/tesseract-plan-3.md#the-kokiri-brothers-punch) shows the forward punch on the lakeshore. [Fourteen lakeside views](docs/tesseract-plan-3.md#lake-hylia-from-the-side) show the Business Scrub’s shots, Epona’s forefeet and the difference between a stun and a damaging hit. [The sword cut and the stun](docs/tesseract-plan-3.md#a-sword-cut-and-a-stun) show two more attacks. [Royal Stand](docs/tesseract-plan-3.md#king-zora-raises-his-guard) and [Fado’s casts](docs/tesseract-plan-3.md#fado-casts-with-both-hands) made the hands easier to follow. [Three Quick Strikes](docs/tesseract-plan-3.md#quick-strike-against-a-downward-slash) and [ten Tempo comparisons](docs/tesseract-plan-3.md#guru-guru-speeds-up-forge-cleave) bring the total to 514 readable actions. In the Ice Cavern, [the Scientist’s wards](docs/tesseract-plan-3.md#the-scientist-and-the-freezard), [Elemental Mixture](docs/tesseract-plan-3.md#elemental-mixture-on-links-target) and [six guard actions](docs/tesseract-plan-3.md#bracing-against-the-ice) bring the total to 529. The guards blocked a hit each. [Caster Cover](docs/tesseract-plan-3.md#who-gets-the-guard) later showed the Hyrule Guard protecting Ruto. [Nabooru’s Mirror Guard](docs/tesseract-plan-3.md#nabooru-blocks-and-counters) brings the count to 530. [Six antidotes after the Stinger dives](docs/tesseract-plan-3.md#six-antidotes-after-the-stinger-dives) bring the total to 536. [Four heals in the Ice Cavern](docs/tesseract-plan-3.md#first-aid-in-the-ice-cavern) bring it to 540. [Three red potion gambits](docs/tesseract-plan-3.md#three-red-potion-gambits) bring it to 543. [Guard and Burst comparisons](docs/tesseract-plan-3.md#who-gets-the-guard) bring the total to 552, including every Signature technique. [Quarry Stand](docs/tesseract-plan-3.md#quarry-stand-against-a-heavy-swing) also has a comparison against a heavy hit. [Sun Mirror](docs/tesseract-plan-3.md#sun-mirror-at-lake-hylia) and [five casts after a dive](docs/tesseract-plan-3.md#relief-after-the-dive) bring the total to 558, including all 55 automatic Bursts. [Five more support casts](docs/tesseract-plan-3.md#five-support-casts-in-two-dungeons) bring the total to 563. [Four Coordinated Strikes](docs/tesseract-plan-3.md#one-lock-and-four-coordinated-strikes) bring it to 567. [Five foal attacks](docs/tesseract-plan-3.md#five-foal-attacks-in-the-water-temple), [two casts](docs/tesseract-plan-3.md#quick-strikes-in-the-spirit-temple) and [two close exchanges](docs/tesseract-plan-3.md#a-fist-and-a-fin) bring it to 576. [Quick Reguard](docs/tesseract-plan-3.md#a-spear-in-the-palm) and both [adult Focus Shots](docs/tesseract-plan-3.md#adult-focus-shot-from-the-side) bring the total to 579. [Richard’s Quick Strike](docs/tesseract-plan-3.md#richard-answers-the-downswing) brings the count to 580. [Adult Epona’s foreleg strike](docs/tesseract-plan-3.md#eponas-quick-strike) adds one more. [Four lead shots](docs/tesseract-plan-3.md#four-lead-focus-shots), [four shield counters](docs/tesseract-plan-3.md#a-shield-in-front) and [the foal and young Link](docs/tesseract-plan-3.md#the-foal-and-the-low-cut) bring the total to 591. [Ruto’s tethers](docs/tesseract-plan-3.md#ruto-stops-the-jump), [seven Knight counters](docs/tesseract-plan-3.md#knight-counters-at-both-ages) and [three attacks against a shield](docs/tesseract-plan-3.md#three-openings-against-a-shield) bring it to 604. [Water Guard at both ages](docs/tesseract-plan-3.md#ruto-stops-a-fireball) brings it to 606. [Navi’s marks and wards](docs/tesseract-plan-3.md#navis-mark-above-the-shield), [Saria’s arrows](docs/tesseract-plan-3.md#saria-hits-two-targets), [the close exchanges](docs/tesseract-plan-3.md#a-spade-and-a-greatblade) and [Rauru’s dispels](docs/tesseract-plan-3.md#rauru-and-the-green-flame) bring it to 624. [Clean Landing and Fairy Aegis](docs/tesseract-plan-3.md#clean-landing-and-fairy-aegis) bring it to 626. [Sheik, young Zelda, compact Navi and Impa](docs/tesseract-plan-3.md#turning-the-stalfos-away-from-link) bring it to 632. [Two Shield-break Combos, two Quick Strikes and Guard Follow-up](docs/tesseract-plan-3.md#two-rebounds-and-an-opening) bring it to 637. [Knight’s Recovery](docs/tesseract-plan-3.md#knights-recovery-against-a-tektite) brings it to 638. [Impa’s two hits](docs/tesseract-plan-3.md#two-hits-in-the-ice-cavern) bring it to 639. [Biggoron’s Guard Sweep](docs/tesseract-plan-3.md#one-sweep-against-two-stalfos) brings it to 640. [Young Zelda’s Sure Feint](docs/tesseract-plan-3.md#zelda-answers-the-downswing) brings it to 641. [Saria’s Slowing Arrow](docs/tesseract-plan-3.md#two-arrows-at-bramble) and [Sheik’s Sure Feint](docs/tesseract-plan-3.md#sheik-ducks-under-the-sword) bring it to 643. [Open Guard at both ages](docs/tesseract-plan-3.md#when-open-guard-creates-an-opening), [Reveal](docs/tesseract-plan-3.md#a-lantern-without-a-body), [Lantern Diversion](docs/tesseract-plan-3.md#dampé-draws-the-swing) and [Biggoron’s two strikes](docs/tesseract-plan-3.md#two-strikes-after-the-armor-breaks) bring the count to **649 of 649**. The clips show the actions at gameplay speed. Exact bonuses, timers and weapon fit still have separate limits. The Trail retakes show young Malon staying on the ground and the Stalfos stepping downhill. [Five takes at the lake](docs/tesseract-plan-3.md#weapons-at-the-lake), [six Reed Buckler checks](docs/tesseract-plan-3.md#ruto-and-the-reed-buckler) and [sixteen more equipped actions](docs/tesseract-plan-3.md#when-the-bow-replaces-the-blade) brought the equipped combat review to 425 readable examples across all 59 forms. Two [Mastered Brace](docs/tesseract-plan-3.md#keeping-the-spear-on-the-attacker) retakes brought that count to 427 before the four Channeling Rod casts. [All three Navi forms](docs/tesseract-plan-3.md#navi-on-the-descent) stayed visible through the downhill turn after recall. [All five Gorons](docs/tesseract-plan-3.md#five-gorons-at-two-speeds) walked at the slower pace, rolled at the faster pace and stood up at the stop. The [mounted check](docs/tesseract-plan-3.md#riding-in-hyrule-field) now covers both adult leads with two companions. Sustained gaits, stances and visible weapon fits still need individual review where the footage leaves them unclear.

**Story review** · [Ruto across the channel](docs/tesseract-plan-3.md#across-the-channel-in-jabu-jabu) adds one Classic placement. [Thirteen more views](docs/tesseract-plan-3.md#from-the-torch-floor-to-the-rope-bridge) since v0.0.0.21 cover four Gorons, the Temple of Time and the castle grounds. [Nineteen more views](docs/tesseract-plan-3.md#from-the-throne-room-to-the-title-screen) include the helmet coming apart, Nabooru getting up and Dampé walking behind the headstones. The previous [36 views, including Sheik on the crater bridge](docs/tesseract-plan-3.md#sheik-on-the-crater-bridge), cover 18 more placements. [Young Link’s Spirit Temple fights](docs/tesseract-plan-3.md#what-falls-from-the-iron-knuckle) add 18 views and [the daytime square at three other age and time settings](docs/tesseract-plan-3.md#the-daytime-square-on-another-layer) adds 55. These use prepared starting positions. [The bridge, night square and Temple paths](docs/tesseract-plan-3.md#at-night-in-the-market) add 41 views on prepared visits. The earlier alley visit identifies one more dog. These views establish appearance only. Adult visits to child-only characters get no credit. [The alleys, castle courtyard and two older Temple views](docs/tesseract-plan-3.md#from-the-alleys-to-the-courtyard) add 52 contexts and two placements. [Sabooro, the altar jewels and the arena rubble](docs/tesseract-plan-3.md#a-seat-by-the-wall-and-two-views-of-the-altar) add eight views across five more placements. [Gold Skulltulas at dusk and after dark](docs/tesseract-plan-3.md#gold-skulltulas-at-dusk) add 28 contexts across 11 more placements. [Sheik in the meadow and on the bridge](docs/tesseract-plan-3.md#sheik-at-the-bridge-and-in-the-meadow) adds four contexts across two more placements. [The carpet merchant’s greeting](docs/tesseract-plan-3.md#the-carpet-merchants-greeting) adds four contexts at one placement. The 465 unverified contexts include 158 actor appearances in ordinary scenes, 254 on cutscene layers and 53 cutscene starts. Some never draw a visible character. The [Market gate](docs/tesseract-plan-3.md#at-the-market-gate) adds three placements. [Prepared visits to five counters](docs/tesseract-plan-3.md#behind-the-closed-shop-doors) show eleven more age and time combinations. Those doors remain closed or absent in ordinary play. [Navi’s flight and the Emerald](docs/tesseract-plan-3.md#navis-flight-and-the-kokiri-emerald), [the courtyard and the Chamber](docs/tesseract-plan-3.md#the-courtyard-and-the-chamber) and [the Ranch horses](docs/tesseract-plan-3.md#horses-beyond-the-rail) add 44 contexts across 28 placements. [Two night views in the forest](docs/tesseract-plan-3.md#two-night-views-in-the-forest) add two placements. [The rooftop and the sages](docs/tesseract-plan-3.md#the-rooftop-and-the-sages) adds nine Classic views across five new placements. [The tower collapse](docs/tesseract-plan-3.md#the-tower-comes-down) adds 28 Classic views. [The Master Sword](docs/tesseract-plan-3.md#light-around-the-master-sword) adds two views of the light around the pedestal. The [castle and altar views](docs/tesseract-plan-3.md#the-six-barriers-and-the-tower) cover the active seals and the three stones. [The courier, the watchman and the duel](docs/tesseract-plan-3.md#the-courier-the-patrol-and-the-duel) add twelve appearances. [Lon Lon Ranch](docs/tesseract-plan-3.md#who-is-at-lon-lon-ranch) adds eleven Classic views. [The song lesson and closing celebration](docs/tesseract-plan-3.md#the-song-lesson-and-the-closing-celebration) add 32 more. [The Temple and six sages](docs/tesseract-plan-3.md#the-door-of-time-and-the-six-sages) add 43 Classic appearances. [Lantern escorts and sparring](docs/tesseract-plan-3.md#following-a-lantern-and-facing-a-sparring-partner) add 15 campaign appearances. [Death Mountain, the Spirit Temple and Kokiri Forest](docs/tesseract-plan-3.md#the-mountain-the-witches-and-the-sprout) add 40 Classic views. [The windmill, the tent and the courtyard](docs/tesseract-plan-3.md#the-windmill-the-tent-and-the-courtyard) add 49 more. [Lake Hylia and four dungeons](docs/tesseract-plan-3.md#lake-swimmers-and-dungeon-walls) add 40. [The ranch dancers and eleven dungeon walls](docs/tesseract-plan-3.md#the-ranch-dancers-and-eleven-dungeon-walls) add 54. [Looking over the water and through the bars](docs/tesseract-plan-3.md#looking-over-the-water-and-through-the-bars) adds 20. [Behind the gate and above the ivy](docs/tesseract-plan-3.md#behind-the-gate-and-above-the-ivy) adds 28 more. [Spider walls and the castle escape](docs/tesseract-plan-3.md#spider-walls-and-the-castle-escape) adds 68. [The roof and four exterior gates](docs/tesseract-plan-3.md#the-roof-and-four-exterior-gates) add 36. [Eight bosses in their arenas](docs/tesseract-plan-3.md#eight-bosses-in-their-arenas) add 32. [A bookcase and four Kokiri paths](docs/tesseract-plan-3.md#a-bookcase-and-four-kokiri-paths) add 16. [Mido and the village carpenters](docs/tesseract-plan-3.md#mido-and-the-village-carpenters) add 6. [Six scarecrow perches in Classic](docs/tesseract-plan-3.md#six-scarecrow-perches-in-classic) add 20. [Four more dungeon perches](docs/tesseract-plan-3.md#four-more-dungeon-perches) add 16. [Six outdoor perches](docs/tesseract-plan-3.md#six-outdoor-perches) add 12. [Fortress, ranch, graveyard and temple visits](docs/tesseract-plan-3.md#who-answers-at-the-gate-and-the-ranch) add 15. [Sheik’s lessons, the Goron’s Ruby and the courtyard](docs/tesseract-plan-3.md#sheiks-lessons-and-zeldas-courtyard) add 16. [The ranch bonfire](docs/tesseract-plan-3.md#around-the-ranch-bonfire) adds 19. [Night patrols and the castle grotto](docs/tesseract-plan-3.md#night-patrols-and-the-castle-grotto) add 25. [The Trail wall and the archery target](docs/tesseract-plan-3.md#the-trail-wall-and-the-archery-target) add 14. [The arena before the rise](docs/tesseract-plan-3.md#the-arena-before-the-rise) adds 28. [Ganon and the outer blocks](docs/tesseract-plan-3.md#ganon-and-the-six-outer-blocks) add 28 more. [The Sages, Darunia’s dance and the castle lights](docs/tesseract-plan-3.md#the-six-sages-after-the-seals-break) add 20. [The castle lights and creation story](docs/tesseract-plan-3.md#four-views-of-the-creation-story) add 21. [The Sapphire, the Nocturne and five other scenes](docs/tesseract-plan-3.md#from-the-sapphire-to-the-nocturne) add another 21. [Three pieces of armor](docs/tesseract-plan-3.md#the-armor-comes-apart) and [twelve views from the ledges](docs/tesseract-plan-3.md#skulltulas-above-the-ledges) and [nine views past the stonework](docs/tesseract-plan-3.md#looking-past-the-stonework) plus [twelve views of the valley, armor and altar](docs/tesseract-plan-3.md#behind-the-armor-and-the-altar) brought the count to 1,408. [The bridge guards and four other stops](docs/tesseract-plan-3.md#the-guard-on-the-bridge) and [three owl greetings](docs/tesseract-plan-3.md#three-greetings-from-the-owl) left 1,109 Classic contexts without a readable view. [The four field greetings and thirteen more views](docs/tesseract-plan-3.md#four-calls-across-hyrule-field) left 1,092. [Twenty more spider views and the Bombchu Shop owner](docs/tesseract-plan-3.md#above-the-waterline) left 1,071. [Zelda’s letter, five interior views and the lights over the ranch](docs/tesseract-plan-3.md#zeldas-letter-and-the-lights-over-the-ranch) left 1,062. [The bridge, the drawbridge and the ranch](docs/tesseract-plan-3.md#above-the-clouds-and-across-the-bridge) left 1,050. [Ruto, the sages and the ranch crowd](docs/tesseract-plan-3.md#ruto-the-sages-and-the-ranch-crowd) bring the remaining count to 1,019. These include [25 more model and scene restrictions](docs/tesseract-plan-3.md#missing-models-and-scene-conditions), [32 age, clock, cue and access restrictions](docs/tesseract-plan-3.md#clocks-shop-doors-and-cutscene-cues) and [22 day and travel restrictions](docs/tesseract-plan-3.md#daytime-interiors-and-the-adult-alleys). [Stock entrance routes](docs/tesseract-plan-3.md#scene-layers-and-stock-arrivals) redirected 180 originally unobserved entries. Prepared visits have since shown some of these actors. Another group comprises [150 rows with no stock draw](docs/tesseract-plan-3.md#classic-contexts-with-no-visible-actor). [Source and scene checks](docs/tesseract-plan-3.md#why-some-catalog-entries-stay-unseen) identified 58 more skipped appearances and 241 repeated placements. All remain in the original count. [Seven more distinct notices](docs/tesseract-plan-3.md#the-pen-tent-and-windmill) and [King Zora’s supply request](docs/tesseract-plan-3.md#king-zoras-supply-request) leave 35 campaign entries. [Richard’s trail and three rescue scenes](docs/tesseract-plan-3.md#richards-trail-and-three-rescue-scenes) cover ten more. [Two supply stashes and a timed match](docs/tesseract-plan-3.md#two-supply-stashes-and-a-timed-match) and [Pierre’s two hidden perches](docs/tesseract-plan-3.md#pierres-two-hidden-perches) complete the thirteen remaining distinct appearances. Twelve catalog rows repeat first quest signs. The final review classified the remaining setups by what prevented a readable view.

**Equipment review complete** · The [first 120 visits](docs/tesseract-plan-3.md#equipment-on-the-temple-steps) added 257 distinct loadouts. The [next 300 visits](docs/tesseract-plan-3.md#comparing-gear-during-the-turn) added 840 and covered the remaining legal pairs. We checked all eight slots after saving. Of those 840 views, 819 showed movement clearly. Follow-up views showed [Navi in flight](docs/tesseract-plan-3.md#following-navi-above-the-party) in all 20 obscured cases and confirmed the [fix for Link’s tunic](docs/tesseract-plan-3.md#link-beside-skull-kid). The exact totals are for reference. Three or more specific items together or a particular combat pose can still expose a visual problem.

Use [ordinary gameplay speed and camera distance](docs/tesseract-plan-3.md#what-passes). Limit minor refinements to three rounds per issue. Keep gameplay failures and missing actions open.

[Windows and Linux](https://github.com/McVaxius/oot/actions/runs/52637254883) passed for `75ad0d55a`. Ruto now skips Rescue Line when there is no safe retreat for another ally. The new [Stalfos and Green Bubble clips](docs/tesseract-plan-3.md#stalfos-reactions-and-magic-guards) show enemy reactions. [The opposite hero comparisons](docs/tesseract-plan-3.md#blades-shields-and-the-opposite-hero) separate offensive swings from actual counters.

The [Windows and Linux builds](https://github.com/McVaxius/oot/actions/runs/52632104970) passed for `87bbaf524`. [Automatic cures](docs/tesseract-plan-3.md#automatic-cures-after-a-hit) show which ally received help. [Hammer strikes, bow shots and tethers](docs/tesseract-plan-3.md#hammer-strikes-bow-shots-and-tethers) include the original Rescue Line failure at both ages.

[Windows and Linux](https://github.com/McVaxius/oot/actions/runs/52665000335) passed on `2e91780a4`. Dampé can now redirect a Stalfos slash before the opening closes. The [Fire Temple reel](docs/tesseract-plan-3.md#ranch-rally-and-two-protective-spells) shows Element Ward, Bubble Guard and two partial views of young Malon’s Ranch Rally.

**Preview checks for v0.0.0.4** · The [Windows and Linux jobs](https://github.com/McVaxius/oot/actions/runs/52645342801) passed on `bf94b230b`. On both platforms, adult Link and Epona moved through the Temple of Time. After a pause save and a fresh launch, both returned and the save stayed byte-identical (Windows 89,145 bytes, Linux 89,148 bytes). Linux used the extracted AppImage on a pre-AVX Xeon X5670 with a GTX 960. The macOS job was cancelled.

**Visual checks** · The [48 animated demonstrations](README.md) include adult Epona at riding size and the foal. [Compare the earlier and revised kicks](docs/tesseract-plan-3.md#adult-epona-at-riding-size). The side views show the adult landing before she turns back. The head-on view remains partial. Seven Windows runs verified the same Power gain. The [first Shield Counter comparison](docs/tesseract-plan-3.md#shield-counter) showed three of the four forms. [The current comparison](docs/tesseract-plan-3.md#behind-the-shield) includes all four.

**Earlier checks** · The [v0.0.0.3 preview](https://github.com/McVaxius/oot/actions/runs/52610335016) passed the same travel and restart check, plus Party and Tactics on Linux. [Build `ec122aa8d`](https://github.com/McVaxius/oot/actions/runs/52479938826) covered both directions of the Master Sword age change and greeting input on Windows, and Zelda’s autonomous Light Arrows on Linux. Milestone 4 has no scheduled date.

## Milestone 2 · December 28, 2026

**Milestone 2 complete.** Link finished the rated finale twice on the same save. The game recorded one clear and awarded one Echo Pendant. Linkle then started New Game+ from a copy with Link’s clear and the same five locked rules. [Browse 12 clips and 10 stills](docs/tesseract-plan-2.md#gameplay-preview).

**[Download v0.0.0.2 for Windows or Linux](https://github.com/McVaxius/oot/releases/tag/v0.0.0.2).** The [plan](docs/tesseract-plan-2.md) covers 46 companions, creation rules and ranks, expanded tactics and wardrobes, 18 event placements on six routes, six recurring parties, six markets and clear history. All required milestone checks are complete. The observations below describe the limits of that coverage.

| Stage | Results and limits of coverage |
| --- | --- |
| 0 · Rules and saves | The comparison across three ranks passed. In Cucco, Hero and Grand Sage order, one enemy hit cost 5/7/9 HP, ally recovery gave 34/1/1 HP, reserve XP was 2/0/0 and milk restored 100/80/60 HP. All three red potion checks passed. |
| 1 · Companions | Epona’s Hind Kick halved a Blue Tektite’s health in the Water Temple and at Lake Hylia. Both times she earned 12 Power and returned on Regroup. Pierre planted and returned, though his slash redirect is unconfirmed. The collision tests exclude benched fighters. Pause cancels Rauru’s remaining flight even while he stays active, so the gameplay comparison remains open. |
| 2 · Recruitment | Darunia’s son joined after the shield and sword defense and the Goron City report. A fresh launch showed him in reserve. Fado’s two opening conversations advanced an older file to step 2 after the trade. On the latest build Linkle fired one arrow at the marked Trail Tektite. The count fell from 30 to 29 and the quest advanced. An earlier stall during a bow draw remains unexplained. |
| 3 · Progression | Ingo earned level 100, reopened and defeated another Wolfos with the unchanged sixth order. Canopy's paid miss and the one-potion debit are recorded. 288 focused cases charged the last potion once. Simultaneous windups remain unconfirmed on screen. |
| 4 · Equipment and appearance | Thorn Guard #1 moved from Darunia to the Hyrule Guard. His equipment and sixth tactic survived a restart. All eight lead and outfit combinations have been worn. Matched hits, shield and spell use passed. The new King and Poe clothing changed visibly in play. The owl’s pin and stole are visible from specific angles in the model. The in-game camera did not confirm them. Prism wings appeared under lock. Both Gorons’ wraps rotated during their attacks. Navi’s Dewdrop charm shrank and disappeared with her. The Copper clasp moved with the Rolling Goron and disappeared when removed. |
| 5 · Exploration | All six branches have entry and return evidence and all six event types have payouts. The Shadow sign and door crossing were separate runs. The older goblin and current escort runs cover cold reloads. |
| 6 · Regions | Three local labels stayed separate in Kakariko. Earlier checks cover returning carters, failure, shortages, restocking, insufficient funds and cancellation. |
| 7 · Dialogue and menus | Active Saria’s conversation worked before and after the pedestal transition. The guard and dodge cues, long join notice and speech eligibility checks passed. Audible output is unverified. Keyboard input meets the agreed scope. |
| 8 · History and NG+ | The 86,258-byte Knight save was identical after the first ending, a fresh launch and the repeat ending. File 1 and its File 2 copy stayed intact. File 3 reopened as Linkle on OTESS 21, NG+1 in progress, with Knight 7/14 and Link’s Original OTESS 32 clear. Earlier checks covered a shuffled Legacy reward, two independent descendants and NG+2 from prepared parent saves. |
| 9 · Integration | The [Windows and Linux jobs](https://github.com/McVaxius/oot/actions/runs/52396454826) passed on `a8324e6f5`. The separate macOS job was cancelled, so the overall run shows cancellation. The Linux AppImage passed combat commands, save and restart on a pre-AVX Xeon X5670 with a GTX 960. The Windows package reopened King Zora and Epona with the saved wardrobe selections and identical file contents. The rated endings and New Game+ used the local integrated Windows build of the same source. |

**Scope.** The campaign checks used selected saves near key decisions. They do not cover a continuous playthrough or every party combination. Controller testing was deferred. Model and animation refinement, walking, running and idle stances belong to Milestone 3. The first milestone’s 400 focused and 400 shared checks remain complete. The separate Shared Torch award check remains unverified.

## 2026-12-27 · America/Toronto

**Windows release candidate ready on December 27.** Stages 0–5 and the agreed first-release scope of Stage 6 passed. This replaces the December 20 estimate of 13–16 more development days. Packaging and publication remain separate.

**400/400 focused and 400/400 shared.** All four groups reached **100/100** in focused checks and in the shared Windows build. The final focused result was High Perch V4 with 402 assertions. Tether Salve passed 129 combat checks in V3 and 46 loot and save checks in the corrected V4 run. Rules 190, Forest loot and cold reload, the staged finale and a playable seeded New Game+ cycle passed on Windows.

**Stage 6.** Integrated V5 built `947c60c6c` with all 44 Forest resources verified. The final checks covered Light Shot, the counterpart’s Basic spear thrust, Ruto’s spear and buckler, Biggoron’s cleave, and the enlarged Frostbitten Keese. Saria’s arrow defeated that lead without injuring its five packmates. Link used the Fire Temple west door in both directions. The first-release visuals were approved. The broader review of attacks, walking, running and idle stances is deferred.

**Separate evidence gap.** Automatic cybersecurity review stopped the isolated Shared Torch claim 88 award and cold reload check. No direct pass is recorded for that case.

The local milestone finished with 96% of the weekly allowance remaining. No test profile or game remains active. See the [first-release checkpoint](docs/tesseract-plan.md#first-windows-release--december-27) and [138 gameplay clips](docs/tesseract-stage6/).

## 2026-12-20 · America/Toronto

**295/400 verified (73.75%).** Four more since December 17. **105 remain.** Four of six Windows RC stages have passed. Stage 3 is active.

| Affix pool | Opening | Verified | Remaining |
| --- | ---: | ---: | ---: |
| Creature prefixes | 93 | 93/100 | 7 |
| Creature suffixes | 63 | 64/100 | 36 |
| Equipment prefixes | 61 | 64/100 | 36 |
| Equipment suffixes | 74 | 74/100 | 26 |
| **Total** | **291** | **295/400** | **105** |

**Windows 144 · 2/2 verified in gameplay.** Release, deployment and the private diagnostic build passed. Both effects were tested with a Spirit Mirror and one Freezard in the Temple. With Runeplated, Nabooru took 22, 17 and 17 damage. The same three hits dealt 22 each without the prefix and under the previous rules. With Warden’s Answer, her counter protected Link against the next Ice hit. He lost 6 HP versus 8 in both controls. Two earlier attempts stopped in menus and earned no credit. All six completed cases restored their original profiles.

The focused checks passed 920 cases for Runeplated and 554 for Warden’s Answer. Each gear reader passed 80 cases. Of 60 records tested in each direction, seven lost their new prefix when saved again by the older reader. Existing Kept Vow data survived.

**Windows 145 · Forest tests · 0/2 verified in gameplay.** Short Fuse and Vanishing Ring passed 2,546 focused checks. Ruto tethered two enemies seven times in the first fight and twice in the second. The first had no confirmed guard break. In the second, Link readied the Hammer but locked onto a different Wolfos. Vanishing Ring still needs to cancel only the named enemy’s tether. Short Fuse needs a faster charge after two guard breaks by one fighter.

**Windows 145 · Forge Hammer tests · 1/2 verified.** Opening Cut added 1 damage to Darunia’s first landed hit after breaking a Stalfos guard. He dealt 3, then 2. Without the prefix and under the prior rules, each hit dealt 2. The fitted and prefix-free cases required manual review of the recorded gameplay and damage events. Darunia triggered Hammersong on three Stalfos guard breaks. No ally received protection in that fight, so the movement effect remains open.

Release, deployment, the private diagnostic build and the isolated Opening Cut compile passed. Opening Cut passed 2,519 focused checks and Hammersong passed 440. Both gear readers passed 164 cases each. Of 123 records transferred each way, saving through the older reader removed 12 new prefixes from 11 records.

**Windows 146 · 1/8 verified in gameplay.** Release, deployment and the private diagnostic build passed. All 24 affected units rebuilt. Running Track also passed all 17 isolated compile checks.

**Movement tests · 1/2 verified.** In the Forest, the Running Track Wolfos took five steps along each of four 45-unit sides and returned to its starting point. Under the previous rules, the Motespun Wolfos moved under lock without starting a lap. Both logs reached their limits, so the comparison covers the completed lap and 168 consecutive control frames. Running Track and Pathcutting passed 1,853 focused checks. Pathcutting still needs a visible turn toward Link’s escape path after a missed dash.

**Ward tests · 0/2 verified in gameplay.** The first Temple test stopped before the encounter because Link’s sword stayed sheathed. Borrowed Shield passed 1,601 focused checks and Sheltered Flame passed 39,221. The corrected test uses separate wearers for two off-hand items. Each gear reader passed 402 cases. Of 268 records transferred each way, 11 lost a total of 12 new suffixes when saved by the older reader.

**Wall Bounce and Crossfire · 0/2 verified in gameplay.** Both passed 3,734 focused checks on native Windows. Tests covered a single rebound off a wall, a registered bolt and two reasons to cancel a shot when the packmate moves. The live fight and visual cues remain open.

**Hammerbeat and Last Slag · 0/2 verified in gameplay.** The 2,279 focused checks passed. Hammerbeat cuts eight ticks from the next heavy attack’s recovery. Last Slag gives one close shockwave after Darunia drops below half health and staggers an enemy. Live timing, nearby targets and the visible effect still need confirmation. Both gear readers passed 552 cases. Of 207 records tested in each direction, five lost a total of six new prefixes when saved by the older reader. All existing fields survived both trips.

**Estimated time to the Windows RC** remains 13–16 active development days at the previous planning rate of 12 verified affixes per day. This includes time for field checks, regressions and integrated acceptance. Today’s partial batch does not establish a new rate. Stage 6 modeling, animation and visual approval are separate. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

## 2026-12-17 · America/Toronto

**291/400 verified (72.75%).** 6 affixes passed today. **109 remain**. The count excludes unfinished drafts, including those in the December 15 checkpoint `1f80a03a7`.

| Affix pool | Opening | Verified | Remaining |
| --- | ---: | ---: | ---: |
| Creature prefixes | 93 | 93/100 | 7 |
| Creature suffixes | 61 | 63/100 | 37 |
| Equipment prefixes | 60 | 61/100 | 39 |
| Equipment suffixes | 71 | 74/100 | 26 |
| **Total** | **285** | **291/400** | **109** |

**Windows 143** passed the Release build, deployment and private diagnostic link. Winter Door shortened the first freeze from 98 to 74 neutral updates. Link thawed with 299 HP wearing the suffix and 292 HP in the control. Both runs used the same Leather Wraps and took 8 initial Ice damage. Hollow Guard delayed recovery by six updates after blocking Ice. Broken Rhythm added six only after an unused guard expired. The shared control took 57 updates in both cases. Riven Tether passed on the third approach. Ruto broke two fresh tethers on the same named Wolfos for 2 and 3 damage. The game log showed 13, 11 and 8 HP. The scorer rejected an earlier harmless contact. Independent review confirmed that the reaction flag it checked can be set when damage is zero.

**Windows 142** passed the Release build, deployment and private diagnostic link. Watchful Friend passed its live comparison. Nabooru blocked the first Ice hit in both runs. The second hit took 6 HP with the ward and 8 without it. The ward lasted 60 active updates. The separate selection compiled with both Spirit Mirror descriptions corrected to avoid revealing a recruit’s name.

Borrowed Moment passed 7,601 focused checks and all 17 isolated Release compilations. In the third live run a locked Hookshot failed to interrupt the original Wolfos. Its bolt charges took 34, 26 and 34 updates. The operator left one visual check unset. Review of the saved gameplay confirmed the later charge under lock. On **Windows 141**, Overwatcher’s and Ward Needle each produced real interrupts. Their follow-up arrows did not register on the intended enemy in time. Wound Collector still needs a second damaging sting during the original Poison window.

**Estimated time to the Windows RC** remains 13–16 active development days at the previous planning rate of 12 verified entries per active day. That allows about 9–10 days for affixes and 3–6 days for remaining field checks, regressions and integrated acceptance. There is no new full day of work to recalibrate that rate. Four of six RC stages have passed. The estimate excludes Stage 6 modeling, animation and visual approval. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

## 2026-12-15 · America/Toronto

**285/400 verified and committed** (71.25%). The day opened at 279, so **6 completed today** and **115 remain**. The latest affix commit is `f35d97896`. December 14 closed with 27 newly verified entries.

| Affix pool | Opening | Committed | Remaining |
| --- | ---: | ---: | ---: |
| Creature prefixes | 92 | 93/100 | 7 |
| Creature suffixes | 59 | 61/100 | 39 |
| Equipment prefixes | 59 | 60/100 | 40 |
| Equipment suffixes | 69 | 71/100 | 29 |
| **Total** | **279** | **285/400** | **115** |

**Windows 141** passed the stock build, deployment and private diagnostic link. Guarded Thought saved 6 HP during guard windup. The same Ice hit cost 16 HP with the suffix and 22 without it. Once windup ended, both runs lost 22 HP per hit. All 19 affected units compiled in isolation for `a87e55f16`.

Circle Guard granted Nabooru a 60-update ward after a successful counter. Two later Ice hits cost 17 HP each, compared with 22 each when the prefix was removed. All 19 affected units compiled separately for `f35d97896`. A live Stalfos riposte remains open.

The corrected resistance formula passed 6,770 focused checks per source variant. Ward Needle passed 1,453 and Overwatcher’s passed 779. The save tests transferred 31 equipped-item records in each direction per variant. Wound Collector passed 688 focused checks per variant. Its first live test recorded two stings 823 frames apart, too late for the 240-frame Poison bonus. The second test recorded no hit from the named Stinger. Both interrupt effects still need live verification.

**Windows 140** passed the stock build, deployment and private diagnostic link. Snareline (`9e348113e`) gave 28 warning updates before the line closed and hit Link for 2 HP. All 16 affected units compiled on the selected source. Darunia and Saria arrived on the Temple floor after Farore’s Wind. Saria followed a short walk and settled. The targeting bar cleared the other enemy’s name in both observed positions.

Motespun dealt 2 HP damage in one cast. The matching image and HP loss still need to be captured together. Four later visible casts missed. The Circle Guard attempt stopped at File 1. The longer confirmations worked on build 141.

**Windows 139** passed the stock build and deployment with 25 affected objects. The private build linked five diagnostic objects. Astra checked the 33 diagnostic strings against both executables. Only the private build contains them. Six affixes passed focused checks. Rushing Water and Reforming passed live checks and all 19 affected MSVC compilations on their selected source in `cabcb2bed`. The gameplay runs used the integrated build. The campaign default remains rules 60.

| Windows 139 | Focused Windows result | Gameplay evidence and open checks |
| --- | --- | --- |
| Fair Fight and Reviver’s Bane | 344 and 462 checks passed | Only Saria damaged the named enemy. The second fighter and post-revival pursuit are still open. |
| Rippling Line and Rushing Water | 2,536 behavior checks on each source selection, 15 award cases and 12 save transfers | Rushing Water reduced Slow from 39 to 29 updates at equal 2 HP damage. The displaced enemy still needs a Water follow-up. |
| Reforming and Bell Toll | 8,527 checks passed | Reforming blocked a second Ice Arrow after 60 channel steps. Bell Toll increased a claw from 3 damage to 4. Sheik interrupted two active channels. Neither granted the bonus. Both passed the deadline check. All 15 affected units compiled for Bell Toll in `5196d0294`. |

The stock 139 Forest check passed. In two locked views the rune cleared the text by at least 64 pixels. It can appear over another enemy. The spacing fix is in `04a65a5c0` and does not add another affix. Veilsunder still needs a hit on an enemy revealed from hiding. Neither input timing nor ammo use proves the damage bonus.

**Windows RC estimate** is 13–16 active days at the existing planning rate of 12 entries per active day. That allows 10 days for the remaining affixes and 3–6 for field checks, regressions and integrated acceptance. Timing depends on reproducing the remaining combat conditions. Four of six RC stages have passed. Stage 6 presentation follows and has no reliable estimate yet. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

## 2026-12-14 · America/Toronto

**279/400 verified and committed** (69.75%). Today opened at 252, so **27 completed today** and **121 remain**. The December 12 report stopped at 248. Four more entries landed that evening. They were Empty Hall, Faintlight, Stagger Debt and Marked Focus.

| Affix pool | Opening | Committed | Remaining |
| --- | ---: | ---: | ---: |
| Creature prefixes | 87 | 92/100 | 8 |
| Creature suffixes | 50 | 59/100 | 41 |
| Equipment prefixes | 52 | 59/100 | 41 |
| Equipment suffixes | 63 | 69/100 | 31 |
| **Total** | **252** | **279/400** | **121** |

**Windows RC** has passed four of six stages. Campaign progression and rewards are still in verification, and final integrated acceptance remains open. Presentation follows the RC, so four of seven stages have passed overall. Fresh files and New Game+ still use rules 60.

| Completed this batch | Evidence and limits | Local commit |
| --- | --- | --- |
| Three Shells | The first live heavy break removed one layer. The native function test verified all three and the damage sequence 1, 2, 3, 4. | `35100dfa1` |
| Crossed Ward | Ice dealt 2 during the opening and 1 after it closed, versus 2 both times in the control. Companion triggers have focused coverage. | `2ef2d0793` |
| Deep Breath | Two live claw windows led into 18 slower recovery updates. The prior rules went straight to waiting. | `397af50cb` |
| Hollow Call | The first two decoy footsteps came from opposite sides, 90 units away. Beacon had no cues over 420 frames. | `397af50cb` |
| Early Parry | The first strike advanced 25% faster after a timely guard. The native fixture covered one use, copy changes and encounter reset. | `bac4361df` |
| Stingturn | Interrupts delayed the next cast by 12 active updates. The Wolfos prior-rules and overlap cases have focused coverage. | `bf190e8f8` |
| Quenched | Ruto’s paid Water hit took 1 HP versus 2 without the drawback. Signed saves preserved its Armor compensation. | `9550fe5c1` |
| Small Mercy | Rauru’s emergency potion cleared an active Slow. The ordinary potion left it in place. | `9550fe5c1` |
| Rescue Line’s Grip | Impa skipped the first Slow after a rescue. Focused tests checked the next Slow and the corrected gear filter. | `9550fe5c1` |
| Afterimage | A visible copy stayed at the dash origin for 16 updates. The real Wolfos kept target lock and registered its claw. The prior rules showed no copy. | `ec7e85b1f` |
| Second Breath | The first successful Slow cure restored up to 2 Mana in the native checks. The previous Small Mercy fight covers the potion and cure. | `0edd5dbc8` |
| Answered Call | Ruto moved Impa 50 units away from danger. Her next Rescue Line started with a 4-update windup instead of 7. The native checks cover Water Guard. | `0edd5dbc8` |
| Echoing | The same Wolfos replayed its slash once after two cues. Link lost 3 HP on the first hit and 1 HP on the replay in two sequences. | `ec601f312` |
| Open Seam | A heavy block left the Wolfos unharmed and exposed the opposite flank. The amber cue was visible. Focused native checks verified the extra damage. | `ec601f312` |
| Shared Well | After healing Link with a red potion, Rauru’s next paid ward on Link lasted 85 updates. The native control lasted 65. | `52b5e6e8a` |
| Veiled | The locked enemy faded during a sidestep, left two cyan glints and returned to normal. | `52ff5e99f` |
| Light Returns | A real dispel protected the closest ally for 65 active updates. | `52ff5e99f` |
| Dawn Relay | A Light hit defeated the Bubble Navi had marked and gave her 4 Power. | `52ff5e99f` |
| Glass Hall | Breaking the ward launched eight slow shards in both live tests. Native collision checks recorded 2 damage on Link and Impa. | `10266e010` |
| Hoarded Spark | The first bolt charged the next. Its physical and Fire damage took 8 HP in the second live hit. | `10266e010` |
| Stolen Time | After Undertow held the caster, Water Guard took 10 updates instead of 7. It absorbed a fireball. | `10266e010` |
| Fading Footprints | A fresh lock revealed the hidden target for 30 updates. It faded again while locked. | `e85088b1e` |
| Lantern Flare | Light damage took the hidden target from 10 HP to 2. A gold flash broke the cloak. | `e85088b1e` |
| Crazegrip | Sheik’s late interrupt extended her next Basic from four to eight updates. The following Basic took four again. | `6eb59d3b0` |
| Fogcaller | The locked Wolfos was obscured by mist at a fixed position for 21 draws. Closing to 119 units cleared it. | `4f5ead312` |
| Runeclad | Ice damage changed from 1 to 2 when the rune switched from cyan to orange. | `4f5ead312` |
| of the Far Lantern | The hood extended a distant manual reveal from 30 to 45 ticks. The focused test checked expiry. | `4f5ead312` |

Five private Windows sessions on the existing QA131 build covered the two rules 84 suffixes. One Openfield attempt was inconclusive. Release 132 and its private diagnostic build both linked. Two Forest sessions verified Afterimage. Release 133 and QA133 both linked. Release 134 and QA134 also linked. The isolated Windows checks compiled all 11 affected Release objects for the Water gear and all 19 for the Forest pair. Two Echoing sequences and blocks on both flanks verified the Forest effects in play. Release 135 and QA135 linked. The final three-affix selection passed 17 fresh Release compiles plus nine unchanged units from the earlier 31-unit check. Release 136 and QA136 linked. The isolated three-affix selection passed all 19 Release compiles. Release 137 and QA137 linked. The Forest pair and both placement fixes passed all 29 isolated Release compilations. Release 138 and QA138 linked. The three verified Forest entries passed all 21 isolated Release compiles. Release 139 linked after 25 affected files compiled. The next six entries have focused Windows coverage and await gameplay verification. Breakwater, Unsteady Crown, Last Step, Clean Spring, Hollow Step, Shared Torch and Kept Vow remain outside the completed count.

**Verification limits**

- We checked the gear rolls for Early Parry and Stingturn and reused earlier tests of the shared award and reload code. Neither item was earned in a fresh Bongo Bongo fight. The Water gear tests used in-memory saves and earlier Morpha rewards for the shared path. No new Morpha drop or cold launch is claimed.
- The QA133 scorer required Water Guard. The live game showed the bonus being spent on another Rescue Line. The second cast’s completion and payment were not observed. The empty-suffix and rules 85 comparisons used native function tests.
- Clean Spring kept the potion with early Regroup. Only an ordinary Keese was identified, so the two Slows and the cure remain open. Shared Well passed on QA134 after a Farore’s Wind return into the Nave. The level 10 ward, ordinary duration and late protection checks used focused native tests. All 19 Release objects compiled with Shared Well alone.
- The five QA131 games, both Afterimage QA132 games, the Answered Call QA133 game, and the QA134 Echoing and Clean Spring games returned `0xC0000409` on close after gameplay. The supervisors verified that they restored the test profiles. The cause of the shutdown error remains open.
- QA135 showed Veiled’s movement and trail. The optional health bar overlapped part of the label. Hollow Step produced a stationary decoy, but the arrow hit level geometry before the next decoy formed. The Temple waypoint attempt missed the room. A Farore’s Wind return reached the Nave and the two gear effects passed in one fight. The controls and incoming spell mitigation were tested separately in native functions.
- The QA135 Veiled, Hollow Step and first Temple games returned `0xC0000409` on close. The successful Temple game exited normally. All four supervisors restored their original files.
- All six QA136 games exited normally, and the test profiles were restored. Glass Hall’s shards registered in play, but none hit Link. Shardcast previously demonstrated the shared hit path in play. The Ruto comparison and repeat used focused checks. Both attempts at Kept Vow retained the Burst charge, including one with Nabooru on the ground. The target name was readable, but the optional health bar still overfilled in QA136.
- QA137 verified the named bar at 10/10 and 2/10 HP. Impa and Sheik arrived on the floor after Farore’s Wind. Both Forest games returned `0xC0000409` on close. The first two Temple games exited normally. Both profiles were restored after each run. Oathweight remains open. Shadow Pass initially stopped before movement and the latest attempt stayed at File Select. The third Crazegrip run verified the delay and its reset on the same caster. All 23 affected Release compilation checks passed.
- QA138 verified the mist and two Ice Arrow hits. Fire damage and the rune spacing adjustment still need live checks. The first hood run recorded the 45-tick grant. The later two runs missed the trigger. No live recording covers the whole interval. Veilsunder still needs confirmed arrow damage. All five games exited normally and the original profile was restored each time.

**Estimated time to the Windows RC** is 14–17 active days at 12 verified entries per active day. The estimate includes 11 days for affixes and 3–6 days for remaining field checks, regression and integrated acceptance. At 16 entries per day the estimate falls to 11–14 active days. At 8 it rises to 19–22. These are planning scenarios. December 12 closed 17 entries using some earlier work. Today’s results also draw on earlier playtests. The duration of Stage 6 presentation is still unknown. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

## 2026-12-12 · America/Toronto

**248 of 400 affixes verified and committed**, up thirteen from December 11. **152 remain**. Four of six Windows RC stages have passed, or four of seven including presentation. The QA120 batch has **3 of 9** affixes committed. Both QA121 affixes are now complete. Both QA122 affixes and three of six new affixes introduced in builds 123 and 124 are committed. QA129 verified both new Forest affixes. Fresh files and New Game+ still start on rules 60.

| Affix pool | Opening | Committed | Remaining |
| --- | ---: | ---: | ---: |
| Creature prefixes | 83 | 87/100 | 13 |
| Creature suffixes | 41 | 49/100 | 51 |
| Equipment prefixes | 50 | 50/100 | 50 |
| Equipment suffixes | 61 | 62/100 | 38 |
| **Total** | **235** | **248/400** | **152** |

| Current batch | Native Windows result | Remaining |
| --- | --- | --- |
| Spent Shell | In QA120 the stone hit Link at frame 77 and an arrow hit the exposed Wolfos at 102. A shield block did not trigger the opening. A second damaging stone did not restart it. Earlier rules produced no opening. | Complete in `53bb8cbeb`. |
| Narrow Ledge | Stock 120 gave the Legendary Field Coat with the suffix on rules 74 and without it on 73. Both earned saves reopened unchanged. Fitted grounded recovery took 11 ticks, compared with 7 in each control. | Complete in `1035744f5`. |
| Fading Crest | QA121 verified 1 HP damage before release, 2 HP after release and 1 HP after the pause. Rules 74 took 2 HP before release. | Complete in `be970c546`. |
| Moonstruck | Three attacks alternated high, low and high. The rendered claws and both collision spheres agreed. Rules 75 kept the regular pose. | Complete in `df1893a6c`. |
| Cold Shoulder | QA124 confirmed 1 HP on the first frontal Ice hit and 2 HP on the second. The quarter-turn ended at tick 4. Rules 75 took 2 HP twice. | Complete in `ca35cb1e7`. |
| Harvest Moon | QA122 verified a 3 HP transfer and two later chances with no repeat. The prior-rules control cast a bolt. | Complete in `1d3dffebb`. A separate interrupt attempt missed the caster. |
| Echo Chamber | QA124 confirmed 4 HP near a wall and 2 HP on open ground. Earlier rules dealt 2 HP at the same wall. Three shield blocks prevented damage. | Complete in `e03796ada`. Shield impacts inside 32 units remain unobserved. |
| Three Shells | A heavy guard break removed one layer without HP loss. A normal bounce left the layer count unchanged. | Confirm the remaining breaks, later damage and earlier-rule guard. |
| Drum and Needle | QA125 verified a blocked pulse, damaging dart, damaging pulse and blocked dart in one fight. Both outside-ring checks missed. Earlier rules produced ordinary claws. | Complete in `0acd1935f`. |
| Sudden Silence | A sword hit 11 ticks after a fresh block sealed the cast for 150 ticks. Both controls let the next cast through. | Complete in `060f72509`. |
| Empty Hall and Faintlight | All four targeting comparisons passed. Five dispel routes revealed weaknesses for 80 ticks. | Earn both items and reopen the saves. Investigate abnormal exits on QA123. |
| Marked | In QA126 a normal arrow left the faster slash intact. A Fire Arrow increased the windup from 6 to 9 frames. The earlier rules stayed at 9. | Complete in `580f16253`. |
| Crossed Ward | QA128 confirmed frontal Ice damage of 2 during the 80-update opening and 1 after closure. Rules 79 took 2 both times. A sword stagger also opened the ward. | Verify Gauntlet Counter and Forged Horizon on the named target. |
| Early Parry | A timely guard sped up the next ordinary strike and the crouch thrust. | Check the unequipped control, repeat and rearm, then earn and reload the item. |
| Stingturn | The Anubis comparison passed. QA127 and QA128 each confirmed a 12-update delay on the named Wolfos, then a new cast and projectile. With the prefix removed in QA128, the same caster fired again with no extra delay. | Verify an actual interrupt on rules 80. Earn and reload the Bongo reward. |
| Redoubt | The first Shield Stance intercept is documented. | Verify two recipients and a follow-up hit, then earn and reload the shield. |
| Stagger Debt | Three weak hits opened all 12 extra vulnerable frames in QA119. | Land the fourth hit inside them. |
| Timeworn | The original Stinger recovered in 31 updates after a clean miss and 11 after a hit. Release 127 and both Jabu selector checks passed. | Complete in `7abbd11c9`. |
| Openfield | QA129 confirmed a 44-unit move to clear space, a 13-update charge and a claw attack. A displaced charge was canceled. Earlier rules kept ordinary movement. | Complete on rules 82. |
| Of the Beacon | A cyan cue drew an eligible packmate closer. A separate fight confirmed no repeat after a second surviving hit. The earlier rules produced no invitation. | Complete on rules 82. |
| Last Step | Neither walking clear nor taking a hit triggered the snare. | Verify the close dodge, snare and return to movement. |
| Quenched and Small Mercy | Both field comparisons stand. A Longshot and sword reached Morpha above water, but the boss survived. | Morpha rewards and cold loads. |
| Shared Torch and Rescue Line's Grip | Shared Torch still lacks an accepted Ice hit. Ruto moved Impa away from the threat and prevented the next 40-tick Slow. | Confirm ward absorption and the rescue controls, then earned items and cold loads. |

**Windows RC estimate** remains 11 to 22 active days. The 152 remaining affixes take 16, 11 or 8 days at 10, 15 or 20 per active day, rounded up. Adding 3 to 6 days for field checks and regression gives **14 to 17 days at 15 per day**. These are planning rates. The thirteen completed affixes include testing from earlier sessions. Stage 6 presentation follows the RC and has no measured duration. [Execution checkpoint](docs/tesseract-plan.md#december-11-restart-from-build-120)

## 2026-12-11 · America/Toronto

**235 of 400 affixes committed**, unchanged since December 6. **165 remained** at midnight. Creature prefixes stood at 83, creature suffixes at 41, equipment prefixes at 50 and equipment suffixes at 61. Four of six Windows RC stages had passed, or four of seven including presentation.

Work resumed at 11:35 p.m. The QA120 link passed with all 1,246 inputs unchanged. Spent Shell completed its Windows comparison before midnight, including a blocked stone followed by a damaging one. The feature commit landed on December 12. At midnight, one of the nine current affixes had completed gameplay and zero had been committed. The stock rules-73 Gohma defeat had reached the Field Coat reward. Save and cold-load verification carried into December 12.

## 2026-12-06 · America/Toronto

**235 of 400 affix IDs verified**, up three from the December 6 opening. **165 remain** and **4 of 7 stages have passed**. The planning range remains **12 to 23 active development days** to the Windows RC, or **15 to 18** at 15 verified IDs per active day. December 5 added 48 IDs. Today's opening commit is `4c1244353`.

| Affix pool | At opening | Verified now | Remaining |
| --- | ---: | ---: | ---: |
| Creature prefixes | 82 | 83/100 | 17 |
| Creature suffixes | 40 | 41/100 | 59 |
| Equipment prefixes | 50 | 50/100 | 50 |
| Equipment suffixes | 60 | 61/100 | 39 |
| **Total** | **232** | **235/400** | **165** |

Paused at 6:36 p.m. EST. Stock Windows build 120 passed. All local and C2 workers stopped, and the private test profiles were returned. Fresh campaigns and New Game+ still start on rules 60.

| Verified December 6 | Windows result | Local commit |
| --- | --- | --- |
| Late Relief | Red and Blue Potions healed 48 to 96 HP fitted and 48 to 112 under earlier rules. Blue restored 48 magic. Both Gohma awards and cold Gear Details passed. | `91a63c372` |
| Sounding | After the same unseen arrow, the Wolfos turned toward the shot in two updates. The earlier-rules Wolfos took four. | `b079820a8` |
| Unspent Wrath | The claw dealt 3 HP normally, 4 after one interrupted cast, and 5 after two. It returned to 3 after expiry. A separate Windows component test confirmed the two-point cap on the third and fourth interruptions. | `b4798d74e` |

| Open check | Verified so far | Remaining |
| --- | --- | --- |
| Narrow Ledge | Stock 120 rules 74 Gohma defeat, native Field Coat award, unchanged cold save and visible Legendary Armor +9. Standalone compilation passed. | Rules-73 award and cold Details, then fitted, clear and prior-rules stagger. |
| Quenched | Ruto dealt 1 damage to the same Stalfos while fitted and 2 in both controls. Standalone compilation passed. | Morpha award and cold reload. |
| Timeworn and Last Step | Timeworn hit from beyond the ordinary range. The game can report a flat landing as a wall; the correction passed source review. | Native longer recovery and Last Step snare on the corrected build. |
| Stagger Debt and Spent Shell | Stagger Debt registered all 12 vulnerable frames. Spent Shell opened for 56 frames after the first damaging stone. | Land the follow-up hit during each opening and finish the outstanding controls. |

The next build operation is the isolated QA120 link. All seven diagnostic objects and the linker response file are retained. The separate rules-73 Gohma check can run on stock 120. Stage 6 remains open; the child and adult Linkle Forest outfits have visual approval. [Execution checkpoint](docs/tesseract-plan.md#december-6-pause-after-windows-build-120) · [Linkle handoff](docs/tesseract-linkle-v4-handoff.md)

## 2026-12-05 · America/Toronto

**232 of 400 affix IDs verified**, up **48** from today's opening 184. **168 remain**, and **4 of 7 stages have passed**. The Windows RC estimate is **12 to 23 active development days**, or **15 to 18** at 15 verified IDs per day. Stage 6 presentation follows the RC and has no measured duration.

Paused at 1:49 p.m. EST on December 5. Broken Pattern shipped in `628f76e3f`, and `3775df96c` advanced fresh campaigns and New Game+ to rules 60. Five stock Windows processes verified creation, inheritance, cold loads and continued play from the completed rules-13 source. All workers have stopped. [Pause checkpoint](docs/tesseract-plan.md#december-5-pause-after-windows-build-119)

Build 119 passed. Timeworn and Last Step are in the working tree and await their diagnostic build and gameplay checks. Their IDs and Late Relief remain outside the verified totals below.

| Affix | Observed on Windows | Still to verify |
| --- | --- | --- |
| Sounding and Stagger Debt | A real arrow at about 66 degrees dealt 2 HP and gave the ordinary turn. Two weak hits advanced Stagger Debt to 2. | Land an unseen-side shot. Reach Stagger Debt 3 and land a separate hit during the extra opening. |
| Unspent Wrath | A Deku Nut interrupted the brace. The Wolfos's next claw dealt 4 HP with one banked point. | Verify a damaging follow-up under earlier rules, the uninterrupted comparison and the two-point cap. |
| Twin Lanes | The original Wolfos marked and fired left, right and left. The first shot took 3 HP. The earlier rules produced a Drenched claw hit for 3 HP. | Complete. |
| Hauntbound | After a Light Arrow the named Wolfos retreated 26.14 units along the shot’s direction, then attacked. Both the normal arrow and prior-rules Light Arrow produced a hit and a later claw without a retreat. | Complete. |
| Returning Guard | After two distinct Wolfos blocks the next shield recoil fell from 18 to 13.5. After expiry, with the suffix cleared, and with two attackers on rules 53, recoil stayed at 18. King Dodongo’s award and separate cold reload also passed. | Complete. |
| Small Mercy | Rauru's emergency potion healed Link from 136 to 320 HP and cleared Slow. With the suffix cleared, Slow remained. | Earn the item from Morpha and reopen it under both rules. The latest dry-platform run reached combat without a qualifying sword hit. |
| Redoubt | After Shield Stance protected Rauru, a Hulking Wolfos claw cost Nabooru 12 HP. Both controls also cost 12 HP. | Protect two different allies in one fight, then verify the armor benefit. King Dodongo's award and a cold reopen are also pending. |
| Late Relief | Red and Blue Potions healed 48 to 96 HP fitted and 48 to 112 under earlier rules. Blue restored 48 magic. Gohma awarded the Field Coat with the suffix on rules 70 and without it on rules 69. Both earned saves reopened byte-for-byte. | Verify the earlier-rules Details view and the standalone Windows compilation before the local feature commit. |
| Broken Pattern | After two native slashes at Link, the Wolfos sidestepped 36 units and resumed attacking. The earlier-rules Wolfos made nine ordinary attacks. | Complete. |
| Spent Shell | A damaging stone opened the Wolfos for 56 frames. A second damaging stone did not reopen it. | Land an attack during the opening and compare the earlier-rules encounter. |
| Quenched | Four runs reached the authored Stalfos room. The attempted orders produced no paid Water cast. | Use Attack/Nearest for Ruto, verify the paid hit and HP loss, then compare cleared and earlier rules. |
| Power Drain | The first damaging Stinger dive drained Power from 7 to 4. A second damaging dive left it at 4. The earlier-rules dive dealt the same 7 HP damage and left Power at 7. | Complete. |
| Sundering | A Spike dealt 24 HP and activated Wound Knot. The named dive weakened Impa's armor, so the next Spike dealt 22 HP. The same sequence under earlier rules dealt 18 HP on the last hit. | Complete. |

| Launch affix pool | At opening | Verified now | Remaining |
| --- | ---: | ---: | ---: |
| Creature prefixes | 59 | 82/100 | 18 |
| Creature suffixes | 29 | 40/100 | 60 |
| Equipment prefixes | 47 | 50/100 | 50 |
| Equipment suffixes | 49 | 60/100 | 40 |
| **Total** | **184** | **232/400** | **168** |

The opening baseline was `71ed73ba2`. Build 119 advances fresh campaigns and New Game+ to rules 60. Both earned saves reopened byte-for-byte, and the completed rules-13 source entered the Forest with its original save intact. Build 107 verified Rearing and Counterspell Bell. Build 108 passed the Marked Prey and Potion Watch field comparisons. Build 109 verified Open Palm and Wallguard. Build 110 verified the Ledgewise correction. Build 111 verified Dimming Wards. Build 113 verified Gatewatching and Crowdshy. Progression and combat rewards, the integrated Windows RC check, and presentation remain open. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**First verified batch.** At `6ce704267`, December 5 has added **4 IDs** in **1 qualifying commit**. The committed totals are **CP 63, CS 29, EP 47 and ES 49**, or **188/400** with **212 remaining**. On build 93, Bellheaded interrupted Link's bow draw without spending his arrow. Gravelspitting's stone rose and fell before taking 3 HP. Shardcast fired three projectiles after its windup and a Deku Nut cancelled an earlier volley. Ricocheting bounced once, hit Link on one shot, and stopped at the second floor on a dodged shot. The four matched rules-38 controls kept their previous affixes. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Third Cup verified.** Build 94 awarded the Rare Prism Focus from Morpha and reopened the earned copy. Ruto saved two successful wards, reopened that same save and received the refund on the third. Rauru independently received the same refund. December 5 now has **5 verified IDs in 2 feature commits**. The committed total is **189/400** (CP 63, CS 29, EP 47, ES 50), with **211 remaining**. Four of seven stages have passed. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Forest Temple casts verified.** On build 95, Threadcasting slowed Link to 55% of his normal travel speed. Siphoning healed the attacking Wolfos only after the marked shot damaged Link. Sparkthrowing charged and fired a fast bolt that Link could block. The matching earlier rules produced none of those casts. December 5 has added **8 verified IDs in 3 feature commits**. The committed total is **192/400** (CP 66, CS 29, EP 47, ES 50), with **208 remaining**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Blunt and Flimsy verified.** On build 95, Blunt reduced a Master Sword cut from 2 HP to 1 and left the thrust at 2. Flimsy increased shield recoil from 18 to 22.5 and slowed the recoil animation by 25%. Both affixes came from native rewards and survived separate cold loads. December 5 has added **10 verified IDs in 4 feature commits**. The committed total is **194/400** (CP 66, CS 29, EP 49, ES 50), with **206 remaining**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Campaign default.** Five Windows game processes verified new rules-39 campaigns, New Game+, both cold loads, and continued play from the original rules-13 save. This adds a fifth qualifying commit for December 5. The affix count stays at 194. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Spare Step verified.** The Gohma boots reduced the next Slow after recovery. Two Threadcasting hits applied Slow for 39 then 27 ticks with the suffix, against 39 then 39 with the same plain boots. Both second hits landed 47 frames after expiry. December 5 has added **11 IDs in 5 affix commits**, plus the campaign default commit. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Rootcalling and Maskweaving verified.** On build 97, leaving the mark in time avoided Rootcalling. Staying on it held Link for 18 ticks through a roll, and he moved again on expiry. Maskweaving stopped a Fire Arrow, then a Deku Nut interrupted the ward and a subsequent arrow dealt 4 HP. With these two Forest Temple prefixes, December 5 has added 13 IDs in six affix commits. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Unbraced verified.** The Goron shop sold the new hammer on rules 44 and Lowcenter on rules 43. Both earned purchases reopened correctly. The fitted hammer increased horizontal recoil from 4 to 5 during the windup. Damage and vertical recoil stayed the same. The earlier plain-hammer windup comparison supplies the baseline. December 5 has added 14 IDs in seven affix commits. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Wrathful and Panicked verified.** A Wrathful Wolfos dealt 5 HP with its claw during the low-health window and 3 afterward. Panicked retreated at least 27 units when it crossed half health and ignored a later hit while still below half. The two earlier-rule native comparisons kept their previous behavior. December 5 has added 16 IDs in eight affix commits. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Two Jabu Stinger suffixes verified.** A missed dive armed Patient Stinger's next damaging sting, which applied Poison. Overreach recovered 18 ticks more slowly after a sidehop. Walking clear left its recovery at the stock duration. The Windows field checks bring creature suffixes to **31/100**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Warding Bell verified.** Rauru's ward gave its recipient 90 ticks of Light resistance. The same Luminous ring took 3 HP with Warding Bell and 5 with the plain focus or previous rules. Morpha's earned focus survived a cold reload. Build 101 displayed the complete effect in both gear comparison columns. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**New campaign default verified.** Five Windows game processes covered fresh and New Game+ creation, both independent cold loads, and reopening the original rules-13 source. New campaigns now select verified cohorts through rules 47. Existing saves keep their recorded rules. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Safe Passage verified.** Morpha awarded the Water Tether. With its suffix equipped, the rescued ally moved 2.56 units per tick through Long Shadow, compared with 2.08 for the same rescue with the suffix cleared. The effect lasted 80 ticks. The native comparison screen showed the full effect on both copies. December 5 has added 20 affixes since the opening count of 184. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Two Forest Wolfos prefixes verified.** Woundtight visibly called before its first claw and shortened that windup from nine frames to five. Bloodied pursued a healthy Lead at 7.5 units per update and a half-health Lead at 15. The earlier-rule Wolfos moved 12 units per update. December 5 has added 22 verified IDs. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Build 103 campaign default verified.** New campaigns and New Game+ now include the five previously verified affixes from rules 48 through 50. Both new slots reopened in gameplay, and the original rules-13 slot retained its progress. This advances the default and keeps the total at 206. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Wound Knot verified.** Gohma awarded a Rare Field Coat that retained its suffix after a cold load. After a 28-HP hit activated the coat, a Stalfos sword hit took 12 HP. The same hit took 16 HP after expiry, with the suffix cleared, and under the previous rules. December 5 has added 23 verified IDs. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Borrowed Courage verified.** Morpha awarded a Rare Prism Focus that survived a cold load. Rauru revived Nabooru, who took the same 48-HP sword hit in both comparisons. She entered Shield Stance seven ticks after the hit with Borrowed Courage and fifteen ticks after it with the suffix cleared. Her hurtbox reopened at tick 16 in both. December 5 has added 24 verified IDs. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Waiting Blade verified.** A longer wait before the opening claw pushed shielded Link back 40.05 units versus 24.75 after a shorter wait. Later claws and the prior-rule control gave the stock 18 units. The named enemy awarded the same boots and XP in both versions, and both earned saves reopened. December 5 has added 25 verified IDs. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Split Tell and Third Beat verified.** Link's side hit broke Split Tell's feint. A frontal hit dealt the same damage and the Wolfos completed its attack. Third Beat's third slash gave Impa eight extra stagger ticks at the same 12 HP loss as the prior-rule control. December 5 has added 27 verified IDs. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Darunia's level-10 Ground Slam verified.** His hammer staggered both Stalfos inside its forward arc and spared a nearer target behind him. At level 9, the same tactic did not activate. This closes a Stage 3 technique check. The December 5 affix gain remains 27. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**New campaigns now use rules 53.** Five native Windows processes verified fresh creation, New Game+, separate cold loads of both earned saves, and continued play on the original rules-13 file. The five affixes introduced by rules 51 through 53 already count in the 211 verified IDs. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Hardened and Unraveling verified.** Hardened reduced a normal arrow from 2 HP to 1 while its armor lasted. Against Unraveling, three Fire Arrows dealt 2, 3 and 4 HP as two layers broke. A fresh stun also removed one layer without dealing damage. December 5 has added **29 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Breathless verified.** The named Wolfos opened with a six-frame windup, stood still for 24 frames, then registered a stock nine-frame slash. The earlier-rules Wolfos had no recovery pause. December 5 has added **30 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Two Legendary support suffixes verified.** Careful Reviver let Nabooru survive the next Stalfos sword attack at full revived health. Second Watch returned 2 MP to the ally protected by each of two paid wards. Both Morpha rewards survived separate cold loads. December 5 has added **32 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Rearing verified.** The opening sweep of the named Forest Wolfos raised both native claw hit spheres 18 units. The second sweep returned to stock height. December 5 has added **33 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Counterspell Bell verified.** After Sheik interrupted an Anubis, its next fireball took 0 HP from her with the Bell and 12 HP in both controls. Bongo Bongo awarded the Legendary Needle Set and a separate game reopened the earned save. December 5 has added **34 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Open Palm verified.** Morpha awarded the Legendary Prism Focus and a separate game reopened the earned copy. After an unused ward expired, wounded Link recovered 2 MP. Absorbing a fireball consumed the ward and left his mana unchanged. The suffix-clear and prior-rule controls also left him at 12 MP. December 5 has added **35 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Two Fire Temple Keese suffixes verified.** Marked Prey made the next dive start early and raised its speed from 4 to 6 after a body hit. A shield block left the mark clear. Potion Watch turned the Keese toward Rauru when he used a red potion on Link. The previous rules produced the same heal without the turn. December 5 has added **37 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Two Forest Temple prefixes verified.** Ledgewise held the upper shelf while Link stood below, then returned to its native claw attack when Link reached a safe approach. Wallguard faced Link with a solid wall behind it and released when he moved close enough to attack. December 5 has added **39 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Dimming Wards verified.** A named Wolfos claw shortened Link's Fairy Aegis by 16 ticks. Impa kept her remaining protection, and the prior-rules control kept the full 110 ticks after a hit. December 5 has added **40 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

**Gatewatching and Crowdshy verified.** The two Forest Temple prefixes bring December 5 to **42 verified IDs**. [Windows receipts](docs/tesseract-plan.md#execution-checkpoint)

December 4 delivered **44 verified IDs** and **68 qualifying first-parent commits**, including work prepared earlier. December 5 has only a partial day of observations.

**Windows RC estimate.** At 10, 15, and 20 verified IDs per active day, the remaining 168 IDs would take 17, 12, and 9 active days, respectively. Allowing 3 to 6 additional active days for remaining field checks and the final Windows pass gives **12 to 23 active days**, with **15 to 18** at 15 IDs per day. These are planning rates carried forward from December 4. Stage 6 follows the Windows RC and has no measured duration. [Staged implementation and acceptance](docs/tesseract-plan.md#staged-implementation-and-acceptance)

## 2026-12-04 · America/Toronto

**December 4 close at 23:57 EST.** **4 of 7 stages passed.** Build and regressions, the first playable fight, the campaign party, and seeded New Game+ passed on Windows. Progression and combat rewards (stage 3), the Windows release candidate (stage 5), and presentation and weapon handling (stage 6) remain open. Stage 6 was added to the revised working plan. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint) [Stage 6](docs/tesseract-plan.md#stage-6-presentation-and-weapon-handling)

**The Windows RC is an estimated 14 to 28 active development days away**, including the final field checks. At 15 verified IDs per active day, the estimate is 18 to 21 days. Stage 6 presentation follows the RC and still has no measured duration.

| Launch affix pool | Committed at `71ed73ba2` | Remaining | Verified integrated build | Remaining |
| --- | ---: | ---: | ---: | ---: |
| Creature prefixes (CP) | 59/100 | 41 | 59/100 | 41 |
| Creature suffixes (CS) | 29/100 | 71 | 29/100 | 71 |
| Equipment prefixes (EP) | 47/100 | 53 | 47/100 | 53 |
| Equipment suffixes (ES) | 49/100 | 51 | 49/100 | 51 |
| **Total** | **184/400** | **216** | **184/400** | **216** |

Counts cover unique IDs with entries in the creature, gear, and Artifact tables, including EP096–100 and ES096–100. The December 4 count rose from 147 to 153 by 16:51 EST and reached 156 in the 17:10 build. The four rules-26 shop affixes brought the committed total to 160 by 18:46 EST. The two rules-25 Forest prefixes brought it to 162 at 19:51 EST. The three rules-27 suffixes brought the committed count up to the integrated count of 165 at 20:04 EST. Leaking Flask and Thin Coat brought it to 167 at 20:25 EST. Pouchsniff and Wardseeker brought it to 169 at 20:32:59 EST. Chaser and Backbiter brought it to 171 at 20:53:03 EST, and Sore Heel brought it to 172 at 20:55:11 EST. Rallying Cry and Split Pack added CS023–024, and Guardbreaker's, Groundsplit, Braidbound, and Warmetal added EP031, EP033–034, and EP038. Rear Guard, False Retreat, Pitted and Ironroot took the total to 176 by 21:53:56 EST. Ashen Witnesses brought it to 177 at 22:31:06 EST and Borrowed Blade to 178 at 22:40:38 EST. Warped and Cold Fingers brought it to 180 at 23:16 EST. Shared Footing and Shield Line brought it to 182 at 23:32 EST. Dullcore and Choked Channel brought it to 184 at 23:43 EST. December 4 closed at **184 of 400 verified IDs**, up **44** from its opening 140, including Empty Banner, both elemental focus prefixes, both Poison suffixes, Rescue Bow, and Last Remedy. Empty Banner reduced a frontal 4-HP hit to 3 and then 2 HP as packmates fell. Brightchannel added 3 damage to one Light target, and Riverchannel added 3 to each of two tethered Water targets. Clear Blood and Long Vigil reduced native Jabu Poison ticks from 4 to 3, with Long Vigil requiring full Power. Both Poison suffixes dropped from Gohma on rules 18, and rules-17 controls preserved earlier rolls. Rescue Bow increased a low-HP potion heal from 320 to 352, and Last Remedy increased the last-bottle heal from 320 to 400. Both dropped from Morpha on rules 20 and survived cold loads.

The 17:10 batch added Grudging (CP053), Duelist (CP054) and First Aid (ES037) to the committed totals. Rauru's Fifth Note gained verified field behavior for an already-counted Artifact ID. Leadbound (EP083), Poor Seal (ES085), Broken Hearth (ES086), and Frost Crack (ES087) landed together. Stragglehound (CP057), Frontbreaker (CP058), Damp Wick (ES088), Split Ward (ES089), and Heavy Stitches (ES090) landed after the evening pause. Link's tested Fifth Note behavior landed on the already-counted Artifact. CP040 Saltbound and ES023 of the Clean Spring remain outside both totals. The fresh campaign and New Game+ default advanced from rules 27 to rules 29 at 20:45:12 EST after both rules-29 slots opened cold on Windows. [Launch catalog](docs/tesseract-affix-catalog.md) and [Windows acceptance plan](docs/tesseract-plan.md#staged-implementation-and-acceptance)

**Latest Windows checks.** The three affixes from the 17:10 build and the four rules-26 shop affixes passed. A Grudging Wolfos changed its target from Saria to Link when Link's own bomb staggered it. A loose bomb preserved Saria as the target. Duelist backed away from close Z targeting and advanced at long range. First Aid healed 384 HP after a fairy revival, against 320 with neutral gear or after expiry. Morpha's earned First Aid focus survived a cold reload. Solar Aegis survived a native Hylian Shield bounce and absorbed a later unshielded hit. Twin Reflection dropped at Ganon's finale and survived a separate cold reopen. Both Spirit Mirror Artifacts now have direct finale, cold-load and field evidence. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Evening Windows results.** Stragglehound advanced 22.61 units toward isolated Saria. Grouped and rules-24 controls showed no special advance. Frontbreaker chose guarded Link over a closer Impa, then its native claw bounced on the Hylian Shield. Link kept 320 HP. The shield-side contact pointers had already reset when sampled. With Link's guard down, Frontbreaker showed ordinary targeting. Rules 24 selected Ironhide and showed a stock claw bounce. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

Damp Wick increased the native Luminous ring hit from 5 to 6 HP. Split Ward increased a matching Ice hit from 8 to 9 HP with Link wearing the bead. Moving it to reserve Saria restored the 8-HP control. Heavy Stitches extended Frostbitten Slow from 43 to 51 ticks with the same 8-HP loss. A Hylian Shield bounce prevented both damage and Slow. The authored Big Octo in Jabu room 6 awarded claim 96 and a Field Bead. On raw seed 39, the rules-27 reward added Damp Wick and preserved the final positive roll from the rules-26 control. Raw seed 13 awarded Split Ward with `[[-25,2],[8,3]]`. Both rules-27 items and their claim survived separate cold opens. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

Link's Fire Arrow interrupted the same Stalfos and took it from 10 to 8 HP in both Fifth Note cases. The fitted pendant charged only Link. His Din's Fire consumed the charge and released after 24 frames, compared with 35 on neutral gear. Link had 44 Magic at each cast. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Age-84 Windows results.** Leaking Flask and Thin Coat reduced the fitted wearer's maximum Mana or HP by four. The Zora Prism Focus cost 3,080 rupees and the Goron Forge Plate cost 55,680. Rules 28 and 29 kept those prices and their positive rolls through native purchases and separate cold reopens. Pouchsniff pursued Rauru after he used an assigned remedy even though Link was closer. Wardseeker advanced 22.49 units toward warded Impa and struck the ward without reducing her HP. The unassigned supply, no ward, Hylian Shield and earlier-rule controls showed no directed pursuit. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Age-85 Windows results.** Rules 29 created a fresh cycle-0 campaign and a cycle-1 New Game+ destination. The new cycle retained the roster, 123,456,789 rupees and Navi's learned progress, and reset levels, XP and Power. Three separate cold opens verified the two destinations and the byte-identical rules-13 source. Across two native dodges against Chaser, Link kept 320 HP and the Wolfos then closed 15 units in three frames. A single dodge followed by a shield bounce produced no pursuit. Backbiter turned into a native slash against exposed Impa, who lost 12 HP, while the closer Link kept 320 HP. Earlier-rule controls showed ordinary behavior. Sore Heel's rules-30 Trail Boots survived a cold open. Link moved at 5.70 with the boots fitted and at 6.00 after he transferred them to reserve Saria and reopened the save. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

The Canopy Pin follow-up applied an 18-tick pin in ordinary combat. A staged simultaneous native arrow/body and sword/shield contact left the Stalfos at 8 HP with zero pin. The Gear menu equipped a recreated Fairy Bow. The actual Ganon award was verified in a separate cold open. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Completed Windows batch.** **5 of 5** techniques passed on the integrated Release and **5 of 5** landed locally. Impa L40 Hover Pivot, Impa L55 Decoy Feint, and Sheik L70 Smoke Screen landed in `89bc4b90f`. Nabooru L55 Riposte landed in `fc15c7667` and L70 Shield Stance in `b6ce3c1df`. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Other Windows results.** Ruto’s Long Tether and ordinary Water Guard both landed. Water Guard protected Link from a native fireball for 16 Power. A Hylian Shield bounce retained the ward and awarded zero Power. One fireball reached Link, Impa and the Hylian Shield in the same pass. The shield bounced it, Impa kept her HP, and Ruto received 16 Power once. A fresh fireball then damaged Impa. The rules-16 run previously verified fresh and later-cycle creation and cold loading. The rules-20 run repeated the checks, carried 123,456,789 rupees into the new cycle, and preserved the cleared rules-13 source file. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

**Verified local commits.** **68** of the 88 first-parent commits dated December 4 in Toronto delivered a feature or recorded a new accepted Windows check. The last qualifying commit was `71ed73ba2` at 23:57:08 EST. Report-only updates and reconciliations of previously accepted stages are excluded.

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
- `8f45f617f` landed the two Forge Hammer prefixes. Guardbreaker's extended the observed stagger from 37 to 49 ticks. Groundsplit raised Hammer Line damage from 5 to 7 on each of two grounded Stalfos. King Dodongo awarded a Guardbreaker's Forge Hammer that survived a cold load. The individual Groundsplit boss award and separate cold load passed later in `59dc52280`.
- `89c01454d` shortened Rauru's next cast from nine ticks to four after a successful Fifth Note interrupt. The following cast returned to nine.
- `2059794e1` landed First Aid after the revival, potion, Morpha award and cold-load checks.
- `0bdf27fd0` landed Grudging and Duelist after their native targeting, spacing and previous-rule comparisons.
- `c82c3cc6d` enabled rules 24 for fresh campaigns and New Game+. The new cycle kept the purse and a recruited Navi's mastery while resetting her to level 1.
- `526c823ae` landed the Solar Aegis and Twin Reflection field effects. The new shield and finale checks completed both Spirit Mirrors without adding catalog IDs.
- `13b675127` landed four named shop drawbacks. Saria's Dexterity fell from 18 to 17. Poor Seal increased each Poison tick from 4 to 5 HP, and Broken Hearth and Frost Crack increased the matching Keese hit from 8 to 9 HP. The real purchases retained their prices through cold reloads.
- `e25d5d1b0` recorded the strict Poison contact and the integrated Stragglehound, Damp Wick and Split Ward gameplay results.
- `dcbc9603e` landed Stragglehound and Frontbreaker with their rules-25 Forest targeting and earlier-rule controls.
- `9a8209e3e` landed Damp Wick, Split Ward and Heavy Stitches after the wearer comparisons and the representative Big Octo acquisitions and cold reopens.
- `fa3c44315` landed Link's Fifth Note after the matched 24- and 35-frame Din's Fire releases.
- `648261178` integrated Saria's approved normal bow draw and release. Her unbounced arrow took the Wolfos from 12 to 10 HP.
- `2c8d1bc3a` landed Leaking Flask and Thin Coat after the vendor, wearer and cold-reopen checks.
- `036bb906f` enabled rules 27 for fresh campaigns and New Game+. The new cycle kept the roster, purse and learned progression, reset levels, XP and Power, and left the rules-13 source save byte-identical.
- `37a3efc1b` landed Pouchsniff and Wardseeker after the matched Forest targeting and attack checks.
- `20bf0edf4` enabled rules 29 for fresh campaigns and New Game+ after five Windows processes verified creation and cold reopens of both destinations and the cleared source.
- `9ceb23069` landed Chaser (CP059) and Backbiter (CP060) after native pursuit, flank and earlier-rule checks.
- `87301a18b` landed Sore Heel (ES084) after native acquisition, cold reload and the fitted-versus-reserve movement check.
- `1e2e6282b` landed Canopy Pin's field behavior at 20:58:34 EST. The already-counted Artifact added zero catalog IDs.
- `cb9092a84` enabled rules 31 for fresh and New Game+ saves. Separate cold processes loaded both destinations and the byte-identical rules-13 source.
- `c707ba09b` landed Rear Guard and False Retreat. One packmate hurried away from an incoming arrow. In the second encounter the lead withdrew 36 units before advancing with its packmate.
- `666e5bfb4` landed Pitted. A native Stalfos hit took 16 HP with the Spirit Circlet worn by Link and 14 with the same gear on reserve Rauru. Both tested gear bases dropped from the Iron Knuckle and survived cold loads.
- `99aa4bdd7` landed Returning Chime's field behavior. Across two real wards Rauru restored 3 Mana to Link on the first and zero on the second. The native Ganon reward and its cold load also passed. Its catalog ID was already counted.
- `fd6f789fb` landed Ironroot. Guarded Slow lasted 32 ticks with Ironroot and 43 with neutral gear. Lowering the guard restored the 43-tick result. Two Gohma fights and two cold loads verified the rules-34 Ironroot and rules-33 Warmetal awards.
- `cb80a256f` landed Canopy Path. Link's follow-up arrow dealt 4 HP instead of 2 in the Fire rescue and against a Stalfos. A shield bounce preserved the opening.
- `365814c0f` verified the two Forge Greatblade finale rewards and separate cold loads. Forge Door's barrier armed on a native Guard Sweep. On build 90 the fitted Forge Door stopped a live incoming fireball and preserved Biggoron's 118 HP. The matched artifact-clear trial has yet to bring the same missile through the cleave window.
- `59dc52280` verified Groundsplit on King Dodongo's earned Forge Hammer and in a separate cold game.
- `6b517c463` fixed two unresolved Wardseeker calls found by compiling the committed files independently. All 14 targeted translation units compiled with MSVC.
- `ae84519d5` landed Ashen Witnesses. A raw-8 Fire hit cost the marked fighter 10 HP during the weakness and 8 after expiry or under rules 34.
- `a23eff6af` landed Borrowed Blade. After Link parried an ordinary packmate, the named Wolfos dealt 5 HP with its claw. The same-seed prior-rule control dealt 3 HP.
- `05f7b094d` enabled rules 34 for fresh campaigns and New Game+. Five native processes on build 90 verified both destinations, cold loads and preservation of the cleared rules-13 source.
- `dc74b6991` landed the Forge Hammer pair. Mountain Fault hit a second Stalfos for 2 HP and staggered it for 12 ticks. Molten Step let Rauru cross a hazardous Fire Temple floor after Darunia's counter dealt actual damage.
- `56e8f98cc` landed Warped and Cold Fingers after their fitted bow tests, Kokiri purchase, Forest drop, and cold loads.
- `7277d985a` landed Forged Horizon. Both cleaves dealt 4 HP to the primary. The third Stalfos stayed at 10 HP in both runs and staggered for 13 ticks with the Artifact fitted.

- `2f8cb54cc` landed Shared Footing and Shield Line. The same 8-HP Fire hit pushed a braced packmate 3 units under rules 37 and 6 under rules 36. A nearby packmate held a hard block through both of the named Wolfos?s claw windows and returned to ordinary movement by frame 73.
- `6a9b174d0` landed Dullcore and Choked Channel. Rauru's Light hit an exposed Dinolfos for 1 HP with Dullcore and 2 with neutral gear. Choked Channel raised his damaging follow-up from 3 Mana to 5 while the dispel still cost 3. The Market ReDead and Water Temple Dark Link awarded the respective items, and both earned saves reopened in separate games.

- `60c3a8387` verified Ruto's Choked Channel. A native Water follow-up cost 5 Mana with the fitted focus and 3 with the neutral focus. Both took the same red Tektite's remaining 2 HP. With 4 Mana, Ruto could apply Long Tether, but the damaging follow-up did not start and all 4 Mana remained.
- `71ed73ba2` enabled rules 38 for fresh campaigns and New Game+. Five private Windows processes verified creation and cold reopening of both destinations in scene 52, then reopened the unchanged rules-13 source in scene 3. New Game+ retained roster mask 640, 123,456,789 rupees, and Navi's learned progression while resetting levels, XP, and Power.

The campaign-party stage closed in `8f9f65abe` and seeded New Game+ in `97baebd82`. The Water Temple key route worked with full and empty rosters, the carried purse bought new stock, and the cleared source remained independently playable.

**Remaining time through the Windows RC.** At 10, 15 or 20 verified IDs per active day, the remaining 216 catalog IDs take 22, 15 or 11 active days, rounded up. Adding 3 to 6 active days for field checks and the final Windows pass puts the RC at **14 to 28 active days**, or **18 to 21 active days** at 15 IDs per day. December 4 added 44 IDs, including work prepared earlier. A second completed day with comparable tracking would improve the forecast.

**Stage 6 timing.** Presentation and weapon handling follow the Windows RC and add an unknown amount of time. The working plan calls for review of roster movement and attacks, weapon grips, named-monster presentation, and both gameplay ages of Linkle. Saria's approved normal bow shot passed integrated Windows checks. Her quick technique and Burst poses remain open. The Linkle head prototype is an accepted starting point and the body review remains open. A full seven-stage estimate is pending representative integrated presentation timings. [Stage 6](docs/tesseract-plan.md#stage-6-presentation-and-weapon-handling)

**Observed batch times.** The five-technique batch took **2 hours 23 minutes** from the first successful integrated link at 08:27:51 EST to the last accepted Shield Stance check at 10:50:22 EST. All five had landed by 10:52:34 EST. That window includes a correction and rebuild. Earlier preparation and the first failed link preceded it. The first two equipment affixes took **21 minutes 8 seconds** from the 13:57:21 integrated link to their 14:18:29 commit. That interval covers combat, boss acquisition, equip and cold reload, with parallel workers. Source and fixture preparation preceded the link. All **4 of 4** equipment affixes in the shared build landed by 14:33:31 EST, **36 minutes 10 seconds** after link. Empty Banner used its earlier build. Rescue Bow and Last Remedy took **21 minutes 26 seconds** from the 14:42:18 EST integrated link to their 15:03:44 EST commit, with potion, Morpha reward, and cold-load checks in parallel. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

The rules-24 Release linked at 17:10:13 EST. Its three new affix IDs were locally committed by 17:38:34 EST, **28 minutes 21 seconds** later. The rules-24 default landed at 17:39:06 EST after the fresh and New Game+ checks. The interval measures verification and landing of features whose source and fixtures were already prepared.

The rules-26 Release linked at 18:32:15 EST. Its four new IDs landed at 18:46:05 EST, **13 minutes 50 seconds** later. The integrated Forest and uncommon-equipment build linked at 18:41:04 EST. The Forest pair landed at 19:51:26 EST, **1 hour 10 minutes 22 seconds** later. The three uncommon suffixes landed at 20:04:10 EST, **1 hour 23 minutes 6 seconds** after link. Link's Fifth Note landed at 20:05:56 EST after separate verification on the age-81 build.

The age-83 Release linked at 20:06:53 EST. Saria's normal bow presentation landed at 20:22:08 EST, **15 minutes 15 seconds** after link. The age-84 Release linked at 20:20:32 EST. Leaking Flask and Thin Coat landed at 20:25:48 EST (**5 minutes 16 seconds**), the rules-27 default at 20:31:52 EST (**11 minutes 20 seconds**), and Pouchsniff and Wardseeker at 20:32:59 EST (**12 minutes 27 seconds**). The Saria and default commits added zero affix IDs. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)

The age-86 build linked at 21:06:09 EST. Rear Guard, False Retreat and Pitted were committed by 21:32:03 EST, **25 minutes 54 seconds** later. The age-87 build linked at 21:37:50 EST. Ironroot landed at 21:53:56 EST, **16 minutes 6 seconds** later. These windows include the native comparisons and local commits. The fixtures and source were already prepared. The age-88 build linked at 21:58:15 EST. Ashen Witnesses landed at 22:31:06 EST, **32 minutes 51 seconds** later. Borrowed Blade landed at 22:40:38 EST, 42 minutes 23 seconds after the same link. Build 89 verified both rules-36 drawbacks. Link's measured aim correction fell from 372 to 331 with either drawback and to 291 with both. Saria's primary Focus shot shifted 200 units per drawback and her secondary kept its original aim. The Kokiri shop charged 2,552 rupees for Warped at OTESS 45, compared with 3,080 for the earlier-rule bow. Both sold listings and purse balances persisted in separate cold loads. At OTESS 69559, the Forest Wolfos dropped Cold Fingers under rules 36 and the earlier unnamed wraps under rules 35. Both earned items survived cold loads. [Execution checkpoint](docs/tesseract-plan.md#execution-checkpoint)
