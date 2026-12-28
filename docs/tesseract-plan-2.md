# Tesseract Milestone 2 · Feature completion

**Status** — Implementation and campaign verification are in progress. The [first Windows checkpoint](tesseract-plan.md#first-windows-release--december-27) records the previous milestone's evidence.

The goal is one complete campaign expansion. A player can discover all 36 additional recruits, build a party from 46 companions, meet other adventurers again, see local trade react to events, explore optional routes and carry their progress into another seeded run. The player lead is separate from the 46. All four regions are in scope from the first stage.

[Stage order](#stage-order) · [Save rules and rank](#choose-the-rules-once) · [Recruitment](#stage-2--recruitment-and-discovery) · [Branches](#stage-5--six-optional-branches-and-18-event-placements) · [Adventurers and trade](#stage-6--six-recurring-adventurer-parties-and-six-regional-markets) · [Verification](#stage-9--integrated-verification-and-release-readiness)

Use the [original design](tesseract-plan.md#the-game) for inherited gameplay rules, the [roster](tesseract-recruit-roster.md#37-candidates-by-region) for clues and quest premises, and the [affix catalog](tesseract-affix-catalog.md) for existing effects. This plan supersedes the earlier candidate shortlist and the old opposite-hero requirement. Biggoron already occupies one of the original ten slots and appears once in the regional source list.

### Gameplay preview

[Browse the Milestone 2 captures](tesseract-milestone2/) · [First release gallery](tesseract-stage6/)

**Spirit Temple on Windows**

The west lookout’s note leads back along the wall to this chest. The player takes the supplies in a shuffled New Game+ cycle. The stash pays 20 rupees and 5 XP once.

![The player chooses Take the supplies at the Spirit Temple lookout stash](tesseract-milestone2/windows-spirit-lookout.webp)

**Regional prices on Linux**

The Forest market shows its potion, sticks and nuts with bundle size, stock and both prices. Moving down to the Ranch returns the selection to its first item.

![The player checks the three Forest listings and switches to the Ranch market](tesseract-milestone2/linux-region-prices.webp)

**Reef Bubble range on Linux**

The Shopkeeper has a full meter. When the command fails the range check, the menu explains why and leaves Reef Bubble ready.

![The Power Bursts menu shows Beyond ally reach and keeps the Shopkeeper’s charge](tesseract-milestone2/linux-reef-bubble-range.webp)

**Death Mountain Trail on Linux**

Child Linkle climbs the trail with the Hyrule Guard and Zora Shopkeeper as Tektites gather on the slope. This 4.6-second clip shows the approach in the Linux package for `29c831925`.

![Linkle, the Guard and the Shopkeeper approach a group of Tektites on Death Mountain Trail](tesseract-milestone2/linux-trail-party.webp)

**Forest Temple on Linux**

Link calls Regroup as the Wolfos close in. This silent 3.2-second clip comes from the third launch of the Linux package for `c0b20ea9d`, after copying, upgrading and reopening a Legacy campaign.

![Link approaches the Forest Temple steps and orders Regroup in a pack of Wolfos](tesseract-milestone2/linux-forest-regroup.webp)

**Power Bursts on Linux**

| Before confirming | After confirming |
| --- | --- |
| ![Power Bursts shows a downed Shopkeeper at 100 percent and a ready Hyrule Guard](tesseract-milestone2/linux-burst-status.jpg) | ![The game refuses Reef Bubble and keeps the Shopkeeper’s charge](tesseract-milestone2/linux-burst-refusal.jpg) |
| The Shopkeeper has a full meter but cannot act. The Guard can use Castle Watch. | Trying Reef Bubble leaves the meter at 100%. Navi went down while the menu was open. |

**Party combat and progression on Windows**

| Hyrule Guard’s personal trial | Zora Shopkeeper’s Reef Bubble |
| --- | --- |
| ![The Guard faces a Stalfos during the trial to block a telegraphed blow](tesseract-milestone2/guard-trial.jpg) | ![A translucent cyan ward surrounds Linkle after the Shopkeeper releases Reef Bubble](tesseract-milestone2/reef-bubble.jpg) |
| The Guard must time a block against the incoming strike. | The ward leaves the ground and approaching Tektite visible. |
| **Ingo at the Great Fairy** | **Ingo’s tactics after reopening the save** |
| ![The Rebirth preview shows one permanent Dexterity point and a return to level 1](tesseract-milestone2/ingo-rebirth.jpg) | ![Tactic six still contains Finishing Strike with its level 100 requirement](tesseract-milestone2/ingo-tactics.jpg) |
| Rebirth trades level 100 for a permanent Dexterity point. | Finishing Strike stays in row six until Ingo can use it again. |

**Wandering Poe recruitment on Windows**

| Follow the lantern | Return after protecting the guide |
| --- | --- |
| ![Link walks alongside the lantern guide with eight seconds left on the clock](tesseract-milestone2/wasteland-follow.jpg) | ![The notification confirms that the Wandering Poe joined the party](tesseract-milestone2/wasteland-recruit.jpg) |
| The first escort timed out. This second attempt succeeded. | After the fight, speaking at the sign added the Wandering Poe to the roster. |

## Feature boundary

**Milestone 2** requires functional, readable visuals for every feature. Players must recognize the fighter, weapon, target, warning, action and result. The visible strike or release must line up with the actual combat event. Fix a missing attachment, misleading pose, invisible hazard, blocked camera or movement failure in the stage that introduces it. Every feature needs a reachable player interaction, a real consequence and a working save path.

**Milestone 3** owns the sustained refinement pass. Review models, proportions, faces, seams, rigging, detailed grips, animation quality, walking, running, flight, turns, stops, catch-up, combat movement, relaxed idle, drawn-weapon stance, transitions and every attack. Keep the approved first-release appearances as references. A rough but readable action can pass Milestone 2. A swing that damages before the attacker visibly moves cannot.

The scope includes all 46 companions, five creation settings, six display ranks, six optional branches, six event types across 18 placements, six recurring parties and six markets. Exact room assignments, party concepts, tactic and preset counts, and numerical tuning below are starting proposals. Resolve them within those totals. Treat additional systems, new regions and full new dungeons as separate scope decisions. A stage closes when its features work together and the relevant checks pass. Detailed visual refinement can continue in Milestone 3.

## Rules that span stages

- **The opposite hero remains the final recruit.** Every locked save, including an existing one, requires the other 45 companions. Count the six sages, Sheik, Biggoron, combat Navi and all 36 additions, including reserves. Talk in free play at the Temple of Time. Preserve every legitimately earned counterpart through upgrade, reload, age changes and New Game+. Switching the lead changes the counterpart's appearance while preserving their separate record.
- **Every prerequisite must remain obtainable.** No quest may require the opposite hero or a later step in its own chain. Credit previously completed story milestones. Provide a repeatable way to start the optional follow-up if the original giver has moved or a one-time scene has passed. A failed escort, retired adventurer, sold item or expired local job cannot permanently block the roster.
- **The lead owns progression.** Preserve scripted actors, quest rewards, mount access, songs, tools, keys, puzzles, boss phases and the ending. Keep recruits, jobs, trade and branches optional for the main route. Classic and ordinary randomizer files retain their own behavior.
- **Respect old saves.** Retain existing identities and earned progress, including original seed data, rolled items, sold offers, pending choices and resolved events. Keep the source of a New Game+ slot unchanged. A reload cannot repeat a payout or change an accepted offer.
- **All 46 can fight in every normal party area.** This supersedes the earlier field-only and stationary availability ideas. Keep each companion's identity and combat role. Supply a suitable combat form, footprint and navigation behavior for every supported area. Epona's combat presence must coexist safely with normal mount rules. Pierre can hold a position during an action and rejoin the group afterward. Large, flying and spectral companions still obey room, targeting, collision and line-of-sight rules. Use the same party-wide suspensions for loading, scripted scenes and unsupported traversal.
- **Preserve the first release's combat foundation.** Carry forward the four verified pools of 100 affixes, the ordinary and named encounter rules, the first-recruit density change and the active-fighter scaling rules. Recheck affected interactions as content is added. Existing evidence covers unchanged behavior only. The separate Shared Torch claim 88 award and cold reload still have no direct pass because automatic review blocked that specific check.

## What must change together

| Current assumption | Milestone 2 requirement | Starting points |
| --- | --- | --- |
| Recruit and encounter membership use 16-bit fields. The opposite hero is the last existing ID. | Keep IDs 0–10 stable. Represent the lead and all 46 companions wherever membership matters. Use an explicit set of 45 prerequisites independent of numeric order. | [Save layout](../soh/include/z64save.h), [loader](../soh/soh/SaveManager.cpp), [campaign](../soh/soh/Enhancements/Tesseract/Campaign.cpp) |
| Fighter-indexed arrays, XP and effect recipients use the original count or narrow masks. | Check selection, combat snapshots, downed and revived actors, Power, targeting, XP, trials, stat changes and every affected affix at both ends of the new range. | [Progression](../soh/soh/Enhancements/Tesseract/Progression.cpp), [companions](../soh/soh/Enhancements/Tesseract/Companions.cpp), [encounters](../soh/soh/Enhancements/Tesseract/Encounters.cpp) |
| The gear catalog treats the opposite hero as an upper bound. The save has fixed space for 128 claims, six offers and three named rooms. | Separate wearer eligibility from roster ordering. Budget identities for new rewards, rooms and markets before assigning them. Protect existing item IDs, finale claim 127 and outstanding choices. | [Gear state](../soh/include/tesseract_gear.h), [catalog](../soh/soh/Enhancements/Tesseract/Gear.cpp), [gear saves](../soh/soh/Enhancements/Tesseract/GearSave.cpp) |
| Rumors enumerate three cases. The menu and saved orders rely on short fixed lists. | Support discovery, selection, targeting, equipment comparisons and dialogue for a full roster while keeping unrevealed identities hidden. | [Story](../soh/soh/Enhancements/Tesseract/Story.cpp), [party menu](../soh/soh/Enhancements/Tesseract/PartyMenu.cpp), [gear menu](../soh/soh/Enhancements/Tesseract/GearMenu.cpp) |
| Three dungeon event slots also serve as placement identities. Story, encounter and reward state have different lifetimes. | Distinguish each event type from each location. Preserve partial events and older placement rules. Define what persists and resets for every new system before it writes to a save. | [Dungeon events](../soh/soh/Enhancements/Tesseract/DungeonEvents.cpp), [New Game+](../soh/soh/Enhancements/Tesseract/NewGamePlus.cpp) |

## Stage order

Read down the table for the default implementation order. A stage can start when its prerequisites are ready. Its exit requires the integrated result described below. Work by shared system across the entire roster. Region labels organize content and never determine who ships.

| Stage | Deliverable | Requires | What the player can do at exit |
| --- | --- | --- | --- |
| 0 | Campaign rules, compatibility and content allocation | First milestone baseline | Set up a rated save or open a previous campaign with its earned state intact. |
| 1 | Full party support and selection | 0 | Select, move, fight and regroup with every supported combat form in an unlocked test campaign. |
| 2 | Recruitment and discovery | 1 | Follow all 36 new leads from a rumor to a saved unlock, then earn the opposite hero. |
| 3 | Fighter progression, tactics and trials | 1, 2 | Develop each recruit through mastery, level 100 and Rebirth, and use the resulting kit in combat. |
| 4 | Gear, rewards and wardrobes | 2, 3 | Earn, compare, equip and preview the expanded gear and cosmetic choices. |
| 5 | Exploration and dungeon events | 0, 1, 4 | Complete optional branches and encounter all six event types without disrupting progression. |
| 6 | Adventurer society and regional markets | 2, 4, 5 | Revisit parties and merchants and see the effects of prior choices. |
| 7 | Conversations and complete interface | 2–6 | Understand and manage the whole campaign through normal controls, with context-sensitive conversations. |
| 8 | Clear history, campaign continuity and New Game+ | 0–7 | Record a clear and start another seeded run with the correct history and permanent progress. |
| 9 | Integrated verification and release readiness | 0–8 | Install clean builds and exercise key points across the campaign. |

Every stage delivers its own playable UI, save behavior and readable feedback. Stages 7 and 8 exercise how the earlier features work together. Stage 9 verifies the result. Fix defects in the owning stage when they surface.

### Windows and Linux verification so far

The [Windows and Linux jobs for `781e96043`](https://github.com/McVaxius/oot/actions/runs/52295687575) passed. Both packages contained x86-64 executables and all 1,171 expected port resources. All Linux resources matched the development build after accounting for line endings. The Windows package differed only in the line endings of two shaders. Neither package contained a ROM, an extracted game archive, saves or personal settings. The earlier [`37100fa44`](https://github.com/McVaxius/oot/actions/runs/52281075110), [`3d1f1b457`](https://github.com/McVaxius/oot/actions/runs/52273148950), [`29c831925`](https://github.com/McVaxius/oot/actions/runs/52264142613), [`c0b20ea9d`](https://github.com/McVaxius/oot/actions/runs/52260194471), [`892be3f56`](https://github.com/McVaxius/oot/actions/runs/52256247071) and [`e823bdacb` packages](https://github.com/McVaxius/oot/actions/runs/52247466561) passed the same inspection. The table identifies package checks separately. Other gameplay observations used local Windows builds.

| Check | Observed result | Scope |
| --- | --- | --- |
| Creation and upgrade | All eight checks passed on the first development build. OTESS saved Hero 9, UTESS saved Knight 7, and cancellation left its slot empty. A version 3 file kept its Legacy designation and earned roster after saving as version 5. | A fresh process showed both ranks, two saved presets and Rauru's level-locked Ward in row six. All three saves stayed byte-identical. |
| Final two recruits | On `6df9f1bd8`, a disposable Legacy file started at 44 with the lantern encounter already won. Graveyard Talk awarded Dampé, the Grave Spade and Grave Lantern. Temple Talk awarded Linkle. Active Dampé earned the 100 quest XP and reached level 5 with 10 XP left. | The earlier lantern steps still need play coverage. After a cold reopen the roster contained 46, both tool rolls were intact and Dampé wore the Vigil veil and the 65-rupee Ember seal. The 89,701-byte save stayed byte-identical. |
| Progression and saves | Focused tests passed 7,201 assertions across campaign rules, the 243 settings combinations, technique eligibility, Rebirth, XP, recovery and combat scaling. Another 97 checked the production save reader and writer across seven cases, including larger regional day values. | The progression tests used fixed HP inputs for recovery and isolated wardrobe notifications. The save cases used four existing files, two synthetic early versions and one constructed version 5 campaign. Live field actions and individual quest routes require separate evidence. |
| Recruitment state | 1,223 focused assertions covered 143 objectives, all 36 new unlocks, rejection of repeated or out-of-order steps, inherited tactic conditions and the final invitation. | The test counted calls to grant gear and save. It did not simulate travel, quest actors or the actual inventory. |
| Companion forms | On `5ebf670af`, all 36 additions appeared in 18 Temple of Time pairings and responded to movement and Regroup. Mido, Epona, Guru-Guru and the Carpenter Boss also left the field when sent to reserve. | 34 had readable whole-body views on the first pass. On `6c9dedea7`, the Poe Collector moved without shop scenery and the Fishing Pond owner had a cap, legs and feet. Both followed Regroup. This brings visible bodies to 36/36. |
| Role labels and doorway | On `6c9dedea7`, the Zora courier and diving instructor had distinct, readable labels in the same view. King Zora and the Know-It-All Brother regrouped in the Temple and crossed the ordinary exit with child Link. | Both allies were visible on the outside steps after movement. The shopkeeper label, mounted transitions, flight in tight spaces and combat need separate checks. |
| Ingo's trials and Rebirth | On `5ebf670af`, level 1 Navi prevented the personal award. With every active member at level 50 or higher, Ingo earned his upgrade. He then earned mastery by landing Basic on the moving second opponent. | At the Great Fairy, Dexterity Rebirth returned Ingo to level 1 with zero XP and one permanent Dexterity point. After a cold reopen the two permanent techniques remained learned and Finishing Strike stayed in row six with its level 100 requirement. The 88,922-byte save stayed byte-identical. |
| Hyrule Guard's trial | A separate level 50 file on `5ebf670af` earned Improved Brace by blocking a telegraphed strike on the second ordered attempt. | The saved record showed the personal upgrade and no mastery. Both Ingo saves remained unchanged. |
| Forest combat | On `5ebf670af`, Epona and the Cucco Lady entered the Forest Temple with Link. Bramble of the Soot Ring appeared among the Wolfos. Link released an ordinary target, returned to Sacred Forest Meadow through the doorway, reentered the temple and locked on to an ordinary Wolfos again. | The one Cucco Swarm attempt returned “No opening. Charge retained.” Epona stayed at 0% Power. Target recovery passed. The later Trail test demonstrated the paid Swarm and stun. Epona’s hit remains open. |
| Equipment and appearance | Source-based checks covered all 46 wardrobes, the 2,115 combinations of fighter and base item, both accessory slots, two-handed swaps and copy restrictions. | The opposite hero shares the lead's base equipment families. Named effects tied to a player action still require the player. Companion previews show cloth and trim colors. The lead preview uses the character model. |
| Full inventory on upgrade | On `6c9dedea7`, the version 4 Forest file kept Taut Scout Bow #11 pending after Link walked out to Sacred Forest Meadow and saved. The 91,528-byte version 5 save stayed byte-identical across a cold reopen. | Compare explained why equipped #1 and locked #3 were protected. Cancellation preserved the choice. Replacing #2 produced the expected inventory and balance. |
| Recruitment at capacity | On `6c9dedea7`, Graveyard Talk recruited Dampé at 44→45 and recorded claim 121 once. Magic Grave Lantern #12 equipped in the off hand while Common Grave Spade #11 remained pending. | The cold save was byte-identical. The menu rejected locked #3, preserved the choice after cancellation and replaced #2 with the exact earned roll. Talking again gave the revisit line and no further award. |
| Temple equipment | On `6c9dedea7`, the opposite hero could equip a plain Guard Hammer. Counterweight showed an affix restriction. Saria's Scout Bow showed both displaced copies in Compare and Confirm. | C-Down switched Field Bead to Accessory 2 and left Ranch Bell in Accessory 1. Both equipped copies persisted in the save. |
| Linkle outfits | Adult Linkle wore Crimson and Moonweave on `6c9dedea7`. Moonweave cost 180 rupees once. The adult stats were unchanged. Returning the Master Sword preserved Crimson and restored the child Kokiri Sword. | Child Moonweave persisted after a cold reopen. The 90,503-byte save remained byte-identical. The Moonweave name touched the Worn label. The packaged Windows check below confirms the revised spacing. |
| Ranch and field | On `87b0e2ad3`, adult Link accepted Orin’s job through Talk. The carters named the loading bay and the event remained fresh. The same-day Ranch merchant quoted 16 rupees for five nuts, 17 after a purchase and 16 after selling the bundle for 5. The last bundle rose to 20. | Empty stock, 15 nuts and 36 rupees persisted. Two ordinary Sun’s Songs crossed dawn. A fresh quote showed three bundles at 16. Buying one saved two bundles remaining, 20 nuts and 20 rupees. Other markets were unchanged. |
| Payment refusal and XP | In a separate Ranch file with 15 rupees, the merchant refused a 16-rupee purchase. The save stayed byte-identical and the bag held zero nuts. | In Forest combat the active Hyrule Guard reached level 10 from level 9 with 40 XP. The lead earned two XP and reserves 16, 32 and 45 earned one each with no remainder. A fresh process has not rechecked those XP values. |
| Ranch approach | On `87b0e2ad3`, Link left Dodongo’s Cavern for Death Mountain Trail and returned through the ordinary entrance. He broke the rock wall with the Megaton Hammer and crossed the rising platforms. | A fall from the east shelf ended the attempt before the loading bay. The save still showed the accepted job, a fresh event and the original 100 rupees. |
| Optional routes | A collision check of the original layouts found valid ground at all 16 new hostile spawn points, including the two attackers at each of seven sites. The Water Temple dock and both attackers were 15 units above the water in the supplied layout. | This check covers floor height, slope, exit flags and static water surfaces. Physical access, moving obstacles and player-controlled water levels need gameplay checks. |
| Spirit caravan refuge | On `87b0e2ad3`, Link exited to Desert Colossus, returned to the temple and escorted the wounded guard to safety. The active escort became a win, adding 35 rupees and 10 XP. The other events, regional parties, markets, keys and claims stayed unchanged. | Link returned to the empty guard site before and after a cold reopen of the same earned save. No guard or second payout appeared. Pot traps accounted for separate two-point XP awards. The old test file’s invalid level 1 XP value had normalized to zero before the approach. |
| Regional jobs and resumed encounters | The original 177 attribution checks covered credit at resolution. Another 2,160 combinations covered event eligibility by age, party and job state across 18 placements. An accepted job now reserves its shared event for that age. | 1,536 checks covered enemy health at spawn and after injury, including an older fight with only a defeat count. The age and health checks used extracted C++ logic with simulated game state. |
| Bottle use | 160 configurations checked giving a delver a red potion, including no stock, multiple bottles and shortcut changes in both ages. Giving the last potion preserves the player’s permission for allies to use future stock. | The checks exercised the extracted bottle operations with simulated inventory and button assignments. The Spirit gameplay run used the escort choice. |
| Support and wardrobe | 45 focused checks covered the Scientist’s resistance and Power credit. A rounded hit with no reduction earns no Power. All 46 fighters have field draw paths for both cosmetic slots. 69 checks covered Navi’s visibility and the two Gorons’ rolling poses. | The Scientist checks compare damage at the resistance step and require an accepted hit. They do not isolate the final HP difference when simultaneous hits combine. The wardrobe checks used source and model geometry. The corrected poses still need visual confirmation. |
| Death Mountain Trail | On `87b0e2ad3`, one Cucco Swarm confirmation spent full Power. A visible flock struck the locked Tektite. It stayed blue and motionless with a full health bar in two sampled frames. The reopened menu showed 0%. | Both games exited normally. The supervisor failed to parse its final review entry after the observations. Epona’s Focus command reported no target after lock was lost, leaving her kick unverified. |
| Epona follow-up | On the same build, Hold targeting kept a full-health Tektite selected through two observations. The game accepted Focus. The target’s bar remained full and Epona still had 0% Power after Link returned through the exit. | The approach on the crowded slope did not demonstrate a kick, contact or shove. |
| Shopkeeper support | On `87b0e2ad3`, the Shopkeeper earned Merchant’s Bubble in the Temple trial. The Hyrule Guard recovered 8 HP and the Shopkeeper spent 3 mana. On the trail, cancelling and trying from out of range both preserved full Power. The game accepted a later command and showed 0% Power after Continue. | Link fell before a shield was visible. The underwater particle had expired on land. The next build attached the ward to the protected ally and moved the confirmation below the action. The Reef Bubble check below covers that revision. |
| Loading bay without intervention | On `e823bdacb`, Farore’s Wind returned Link to the Cavern’s freight passage. A cart-track goblin stole one rupee and escaped. The Field carter defeated both attackers and survived with 6/12 HP. Orin’s job recorded no help. | The purse stayed at 99 after the theft. No XP, job credit or market change followed the fight. The warp point was staged in a copy of the accepted job save. Walking the whole route and earning the delivery reward remain separate checks. |
| Loading bay with intervention | In a separate copy of the accepted job, a staged Farore’s Wind return put Link near the carter. Hammer attacks helped defeat both attackers. The carter survived at 9/12 HP. The 95,626-byte autosave recorded a win, Helped, 140 rupees and four bundles of seeds instead of three. | The reward was 40 rupees and 10 event XP. Ordinary enemies added another 6 XP. No other job, market, key or claim changed. |
| Orin’s return | On `e823bdacb`, a copy of the earned rescue save changed only the entrance and scene to the Ranch. On day two Orin was away. After two Sun’s Songs it was day three, Orin was back and stock changed from 4/3/3 to 4/4/4. Five seeds cost 11 rupees and sold for 4 on both days. | Two conversations left the 140 rupees and 16 XP unchanged. The day-three save stayed byte-identical after a cold reopen. The merchant had announced the return a day early. The revised merchant dialogue and price explanation now distinguish the trip from arrival. 216 focused checks covered price explanations. |
| Unfinished fight after loading | File Select reopens a dungeon at its entrance. The previous room check marked a saved fight in Jabu-Jabu or its older Forest location lost at that point. The corrected check preserved the fight in the same dungeon. | 11,520 combinations checked the extracted room and state logic across four rules versions. Actual departures from a live fight still use the existing loss path. Returning to an injured guard in the game needs separate verification. |
| Warping away | The departure check now also runs when an outgoing gameplay transition starts. Leaving an active fight counts as a loss. An untouched goblin or a sealed cache can be retried, an escort or camp can be resumed, and a Farore return within the same encounter area preserves progress. | 1,224 focused checks exercised transfer decisions across the 18 placements, including inactive transitions, repeated callbacks and returns inside and outside the area. These checks used isolated game state. The Fire Temple check below covers a live warp. |
| Campsites and escorts | All six paths between the initial marker or delver and the destination passed static floor and wall checks at the centre and 15 units to each side. The check sampled 984 points at intervals of at most five units. | The check used the supplied dungeon layouts. It excludes moving obstacles and changes to the water level. Only the Spirit escort has a live result so far. |
| Reef Bubble on land | On `e823bdacb`, the Guard received a visible cyan ward. The lower-left confirmation left the fight visible and the Shopkeeper’s Power went from READY to 0%. The shield had an opaque black rectangle behind it. | The replacement render mode uses the original texture’s intensity for opacity. All four corners have zero opacity and 2,304 simulated channel blends passed. Only the first active frame was complete. The later Trail check confirms the corrected effect on Linkle. |
| Companion dialogue and Gear focus | All 36 additions have an exploration observation, combat warning and Talk response. The Ranch and Water timeline meetings use two unused bits. All 512 checks of the two new flags preserved the prior witnesses. Ruto’s court exchange now requires the adult throne room with the King freed. | The Gear menu now reads the focused row, comparison and price through the existing speech option. The 70 source checks covered inputs and hidden identities. Actual speech and the new encounters need live checks. |
| Combat warnings | One-shot companion warnings used to count before the camera checked whether they were visible. The five affected warnings now count when the draw check accepts the speaker. | 455 decision checks covered off-camera and interrupted lines, party and room changes, and single delivery. The check did not render the warnings. |
| Copying a file | Copy now rejects a slot that looks empty when the save file still exists on disk. It checks the destination again at confirmation. If copying fails, File Select returns to the destination list. | 13 desktop, 15 console and seven menu cases covered the extracted copy and input logic. The checks included an occupied slot, an unreadable file, a destination created after selection, cancellation and metadata after a successful copy. Linux File Select copying passed on two builds. The Windows safeguards check below covers rated Copy and the unreadable-file warning. |
| Windows integration | The local x64 build for `892be3f56` compiled 35 affected sources, including all 29 previously traced users of the changed save header. All 1,201 objects linked with 71 library and resource inputs. The port archive matched the earlier integrated copy. | The standalone runtime checks of history and trade could not start on Windows. The compile-time checks below used the actual decision logic with isolated inputs. The gameplay rows describe what ran in the game. |
| Clear history | Sixteen compile-time sequences combined rated and Legacy history, both leads, both modes and an initial save failure or success. A repeat ending left one clear, two sibling saves preserved independent seeds and a later cycle inherited the correct branch. | The checks used the production record layout and extracted completion, inheritance and lookup logic with simulated file writes and awards. The Legacy opening and reload are recorded below. The rated finale and repeated clear still need gameplay evidence. |
| Regional trade | 54 compile-time sequences exercised all 18 product listings across six markets with successful, failed and unassisted job results. The checks covered payment refusal, buying, stale quotes, selling, age restrictions, other regions and next-day supply. In 1,620 quotes the sale price stayed below the purchase price. | The check used extracted trade and settlement logic with isolated stock, inventory and save calls. It supplies outcomes directly, including outcomes that a particular encounter cannot produce. Only the Ranch has demonstrated a returning party in live play. |
| Original nine without the opposite hero | On `e823bdacb`, Linkle entered the Temple nave with the original nine recruits and both ally slots empty. No counterpart appeared. Rumors showed no leads. The 88,916-byte native save still had exactly those nine and no counterpart progress. | This checks a locked file. The separate 44→45→46 and upgrade checks cover earning and retaining the counterpart. The first Kokiri visit reached the central pool after the opening scenes, without reaching the patrol clue. |
| Native Linux package | The `e823bdacb` AppImage ran on a Xeon X5670 without AVX and a GTX 960 using OpenGL. File Select opened a Legacy campaign with Rauru. Link walked into a Forest Temple fight, issued Regroup and saved. A fresh process reopened the same party in the Forest Temple. Both processes exited normally. | The 89,276-byte version 5 save stayed byte-identical after the cold load. The host lacked FUSE 2, so the test used `--appimage-extract` and the unmodified `squashfs-root/AppRun` in an isolated display. Direct mounting on that host remains unavailable. |
| Native Linux copy and reload | On `892be3f56`, the extracted package copied a 54,453-byte version 3 Tesseract file exactly. After restarting, Link walked into combat in the Forest Temple, commanded Rauru to Regroup and saved File 2. The 89,275-byte version 5 save preserved the Legacy rules and party. | A third process reopened File 2 with Rauru. Both the untouched File 1 and the upgraded File 2 stayed byte-identical across that reopen. All three processes closed normally on the pre-AVX Xeon and GTX 960. |
| First rated ending attempt | The Windows build for `892be3f56` created Original Link OTESS 32 with Knight 7/14. A restart showed zero clears. A disposable late-game copy started at the collapse prelude and reached the full-health final boss. | Link reached Game Over in phase one. The result gives no evidence of a finishing blow, claim 127 or a saved clear. |
| Jabu-Jabu entrance reload | On `892be3f56`, File Select started Link in room 0. A pause save preserved the unfinished fight in room 9 with the guard at 7 HP, one defeated attacker and 4 HP on the survivor. No reward was issued. | The 95,502-byte save retained the job, six markets, wallet, XP, claims and pending rewards. The unfinished fight was staged for compatibility. Returning to the live fight is a separate check. |
| Reef Bubble after the rendering change | On `892be3f56`, losing the target at READY kept the charge. On `c0b20ea9d`, the red Tektite stayed targeted through READY. One confirmation displayed “Burst released” and a translucent cyan ward around Linkle. | The terrain remained visible through the ward and the black rectangle was gone. The Guard was partly outside the frame, so this cast confirms Linkle’s appearance only. |
| Occupied save slots | File Select can hide an unreadable save while the file remains on disk. Copy, new campaigns, New Game+, Classic and Randomizer now check the slot at selection and before use. Both keyboards share the existing cancellation and campaign recovery paths. | 254 compile-time cases used simulated filesystem status and menu entry state, including missing, unreadable and linked files. The checks confirmed both keyboard paths still perform the earlier cancellation and campaign recovery steps. All 32 affected Windows Release sources compiled and linked, including 30 header consumers. Classic, ordinary Randomizer and Linux Copy passed below. The later Windows check confirms that Enter dismisses the warning and the unreadable slot stays protected. |
| Packaged Windows roster | The `e823bdacb` Windows package showed the full Skulltula family member and Hyrule guard labels at 16:9 and 4:3, ending at 46/46. Adult Moonweave Linkle and Crimson Link each used the Minuet to reach Sacred Forest Meadow. | Both games closed normally. The second test reached its time limit at a Club Moblin that cannot be targeted. Neither test showed a rolling Burst. Compact Navi was visible, but the frames did not distinguish both accessories. |
| Preset swaps | A simulation of the two slot assignments checked every move between the 2,071 legal lineups, including empty slots. All 4,289,041 moves reached the requested lineup. No retained ally left the party mid-swap, including 180,270 moves that changed an ally’s slot. | The simulation used the assignment order and swap conditions checked against `c0b20ea9d`. The earlier live preset test covers saving and applying two lineups. |
| Classic creation | On `c0b20ea9d`, File 1 started with the original introduction and child Link at three hearts. Link moved in his house, saved through Pause and regained control after a fresh launch. | The 43,996-byte save stayed byte-identical through reload. Neither a Tesseract nor a Randomizer section was present. The other two slots remained empty. |
| Linux save protection | On `c0b20ea9d`, File Select copied File 1 exactly. A second process opened File 2 in the Forest Temple with Rauru, accepted Regroup in combat and saved. The 54,453-byte version 3 file became an 89,275-byte version 5 file with the same party, seed, cycle, recruits, purse and Legacy settings. | The third process reopened File 2 and accepted Regroup again. Both files stayed byte-identical during that run. The three game processes exited normally on the pre-AVX Xeon and GTX 960 using the extracted AppImage. |
| Escort attackers and duels | Companions can now target the attacker threatening an escort. Sparring remains a duel. Both types of fight stop ambient Talk and party changes. The combat menu now draws over the targeting markers that crossed its labels. | 3,144 simulated decisions covered target selection and strike timing. All 47 name and Burst pairs fit the menu. Source checks confirmed the new drawing order and unchanged command input. The Linux Trail check below confirms menu visibility. Escort targeting needs a separate check in a live fight. |
| Ordinary Randomizer | On `c0b20ea9d`, the game generated a seed, displayed five icons and created File 1. Link moved in his house, saved through Pause and regained control after a fresh launch with the same icons. | The first-run presets notice blocked the first attempt. A new disposable profile used the normal notice acknowledgment. The 222,592-byte save stayed byte-identical through reload and contained Randomizer placements, entrances and settings without a Tesseract section. |
| Trail party on Linux | On `29c831925`, the four Power rows stayed legible over the targeting markers. A downed Shopkeeper kept 100 Power after a refused command. The Guard called for cover. After a native save and restart, Linkle issued Regroup under lock in a Tektite fight. Both processes exited normally and the 88,942-byte save stayed byte-identical. | The extracted AppImage ran on the same pre-AVX Linux machine. The menu incorrectly showed READY for the downed Shopkeeper. No Reef Bubble was cast in this run. |
| Second rated ending attempt | On `29c831925`, Original Link reopened at Knight 7/14 with zero clears. A late copy reached the final fight. The Blue Potion restored both health and magic. | The input controller stopped on a duplicate held key during phase one. Both game processes closed normally. The fight did not produce a clear or claim 127. |
| Party membership and level requirements | All 46 identities passed the two slot checks. The 45 selectable allies could enter either slot and return to reserve. Navi stayed independent. The technique checks passed 15,640 comparisons across the two slots, 17 levels and ten actions. At level 1 after Rebirth, learned personal and mastery actions remained eligible while the capstone locked. | Compile-time checks used the production selection and eligibility logic with isolated save data and counted departures in place of effect cleanup. Source checks traced 44 shared actor definitions and the two separate Saria and Darunia paths. The live Temple results above cover the 36 additions. |
| Wasteland lantern | On `29c831925`, the anonymous Quiet lantern lead opened a timed escort. Waiting out the timer allowed a retry. Following the guide completed it. During Protect, Rauru cast without an attack from Link and the foe disappeared. Final Talk recruited the Wandering Poe. The closed save contained recruit 43 and step 255. | The encounter ended before the pause check. The views did not isolate the hostile lock, the warning, Focus feedback or which attack dealt the final blow. |
| Windows File Select safeguards | On `29c831925`, File Select refused the occupied second slot. Cancelling a copy left File 3 absent. Confirming it made an exact 95,503-byte copy. The copy reopened in Lon Lon Ranch at Hero 8/14 with all five rules intact. Saving a C-button change there left both earlier files byte-identical. | A separate 24-byte malformed file triggered an Unreadable Save warning identifying slot 2. Both files survived unchanged. Keyboard navigation did not dismiss the warning on that build. The keyboard warning check below covers the fix. |
| Tactics compatibility | The editor now skips impossible conditions for Saria and Darunia. Only Dampé, Fado and the Poe Collector can select Enemy is concealed. Their picker offers the five reveal actions with either target and permits a future level or trial requirement. | Existing unsupported rows are preserved with a reason in the preview and speech text. The focused checks covered 1,840 combinations, 4,416 condition changes and 60 action changes. Preset decoding, applying and reordering retain their prior rules. |
| Tempo, Grave Strike and hit credit | Guru-Guru’s Tempo Crest removes up to three extra windup ticks compared with the level 70 move. Dampé can use Grave Strike against the Poe he revealed while the mark and Grave Spade are active. An ordinary expansion slingshot Basic gives no hit Power when a Stalfos rejects it. | 102 focused checks covered the differences, including release and contact checks for Dampé, the original resistance and Skull Kid’s separate decoy. These results cover the combat logic. Field confirmation remains separate. |
| Kokiri gate patrol | In a Legacy copy with the vanilla requirements staged, the Regions page identified the Forest scouts, garden rescue and adult request. Asking about the patrol advanced Rumors from 0/3 to 1/3. The sign directed Linkle to clear the bat and a live Keese attacked. | The 89,046-byte version 5 save retained the original ten recruits and Mido’s second step. On `3d1f1b457`, that save resumed at 1/3. The named Gate raider appeared and the patrol cleared with Saria active. The final hit was outside the view. Reporting at 2/3 recruited Mido once. A fresh launch showed Mido in reserve at 11/11 and left the 89,977-byte save byte-identical. |
| Combat readability and save warning | Downed fighters now show DOWNED with their remaining Power. During Protect, only the attacker gets a world label and the guide no longer draws target lock. The guard counter and timers sit above the Burst menu. The File Select handler consumes a controller acknowledgement before selecting a slot. | Checks covered 47 name and Burst layouts, ten availability states and 768 simulated popup and input combinations. All 35 affected Windows sources compiled and linked. On `3d1f1b457` the warning still blocked mapped keyboard A, B and Start, including a held A. The 95,503-byte save and 24-byte unreadable file survived unchanged and File 3 stayed absent. Physical controller dismissal remains unverified. |
| Gear in the Windows package | The `29c831925` package showed ??? for the hidden Warped effect in Details and Compare. The wearer filter skipped unrecruited Saria. Clearing a no-match filter returned to Scout Bow 3/10. Clear Shot #3 displayed both text pages and Back returned from Compare to the same item’s Details. | The process closed normally after a capture timing check stopped the controller. The later Windows package check covers the copies list, Moonweave spacing, saving and reopening. |
| Kokiri shop on an older campaign | On `3d1f1b457`, the version 4 save using rules 3 showed Steadyhand Scout Bow #3 at 2,816 rupees, with Interrupt −1 and Stamina +2. Buying the ordinary Deku Shield cost 40 rupees and left 99,960. | The 91,032-byte shop save contained the shield. At the Forest market the player cancelled a five-nut purchase and reopened the quote. Both views showed two bundles at 17 rupees to buy and 5 to sell. The 91,387-byte Forest save retained the shield, purse, ammo, old offers and all six markets. |
| Headroom for hovering companions | The owl, Wandering Poe and Dampé now check clearance again if they move after choosing an attack. Their collision bodies and visible height follow the final position. The vertical rise stays capped at four units per tick. | In the Ice Cavern model, the owl approached a 35.24-unit gap with a 30-unit body. It previously retained 19 units of lift on entry. All four modeled approaches now remove the lift on entry and restore four on exit. The model covered 3,000 lifted cases and 25 controls. Gameplay verification remains open. |
| Legacy New Game+ and shuffled opening | On `3d1f1b457`, File Select used a completed Legacy save to create OTESS 21 in File 2 as child Linkle. The file showed NG+1 in progress and one Original Legacy clear. The top-left chest in Mido’s House gave a Piece of Heart in place of the usual Blue Rupee. | The chest remained open and the clear count stayed at one in a fresh process. The 265,069-byte played file and the 32,076-byte source stayed byte-identical across the reload. This verifies the Legacy opening. Rated endings and independent descendants still need gameplay checks. |
| Party selection and action coverage | The focused audit found all 46 Party rows reachable within five cursor inputs. The 45 ordinary allies have removal paths when sent to reserve. Navi stays independent. All 46 have a level-1 Basic option, including 27 melee and 17 projectile paths plus Saria’s arrow and Darunia’s hammer. | This checks selection and eligibility in source. The Temple test above directly observed reserve removal for four recruits. Appearance speech now includes the party role. Navi speech follows the visible Found or Heard state and the same appearance unlock. Source checks limited the menu change to speech. Audio playback remains unverified. |
| Keyboard warning and Windows rebuild | The Unreadable Save warning now handles Enter and keypad Enter when the key is released while the warning has focus. The controller handler remains in File Select. | The focused check covered 9,216 simulated combinations, including queued warnings, mouse input, controller input, key release and focus. Four Windows Release files compiled. All 1,201 objects linked with 71 library and resource inputs. The executable matched its symbols and the port archive was unchanged. |
| Unreadable destination in Windows File Select | One Enter press and release dismissed the warning and left File 1 selected. Create stayed in File Select on the unreadable File 2. Copy stayed in the destination list. The empty third slot reached quest selection and Copy confirmation, and both cancelled normally. | The 95,503-byte File 1 and 24-byte File 2 remained byte-identical. File 3 stayed absent. Standard Enter passed in the rebuilt game. Keypad Enter and a physical controller remain untested in gameplay. |
| Linux downed status and reload | The [Linux package for `37100fa44`](https://github.com/McVaxius/oot/actions/runs/52281075110) ran on a pre-AVX Xeon X5670 and GTX 960. On the Trail, a downed Shopkeeper at 100% showed DOWNED beside a living Guard at READY. Trying Reef Bubble produced “Ally down. Charge kept.” The pause save preserved both meters at 100. | The disposable setup started the Shopkeeper down with no open encounter. Linkle moved and issued Regroup in Tektite combat after a fresh launch. Both processes exited normally. The 88,948-byte save stayed byte-identical. All 1,171 port resources matched. In two separate Windows approaches the Shopkeeper recovered before the comparison, including after clearing inherited encounter fields. Neither Windows attempt confirmed a command. |
| Rated finale on `37100fa44` | File Select created OTESS 32 as Link, Knight 7/14, with zero clears. The 85,610-byte save was retained in memory before preparing the late-game start. The run showed the collapse, disarm, Blue Potion use, fairy recovery and a red tail flash in phase one. | At least one tail hit registered. The attempt stopped before phase two. Sword recovery, the ending transition, claim 127 and a saved rated clear remain open. |
| Editing tactics on Windows | On `37100fa44`, Saria’s saved Slowed and Concealed orders and Guru-Guru’s saved Concealed order displayed as unavailable. Guru-Guru could still use Slowed as a condition. Scrolling past Saria’s incompatible option reached Disabled. Cancelling preserved the old rule. | Level 1 Fado saved Concealed, Leader’s target and Finishing Strike at level 100. The row survived reopening the menu. The 91,312-byte save kept the older rows and both presets. This checks planning a future move. Its live use at level 100 is separate. |
| Packaged Windows Gear and Moonweave | On `37100fa44`, the adult Moonweave label and Worn indicator had clear separation. The player equipped Moonweave and saved through Pause. A fresh process retained the outfit, gear and purse. Back from Clear Shot details restored the highlight to copy #3. | The 89,798-byte native save stayed byte-identical across the reload. Both processes closed normally. The optional recording stopped before encoding because the last frame rounded to zero milliseconds. |
| Second finale approach on `37100fa44` | The retained Knight save reached the collapse and arena. Nayru’s Love prevented health loss during sword contact. Link rolled through to the rear and locked onto the tail. | Seven hammer attempts and a follow-up with ordinary arrows gave no confirmed damage on the reviewed frames. The run ended in phase one. No clear or claim 127 was recorded. |
| Lakeside Scientist after a reload | A timed delivery could revert to the Prescription on load. The Rumors page kept the Scientist’s request while its next marker disappeared. The four in-progress steps now use the saved request as evidence of delivery. | 32,768 modeled combinations checked age, trade item, quest step, prior recruitment, sword completion and the shuffled handoff. First discovery still requires delivery evidence. The model leaves the required fish and the single award checks intact. The packaged Windows check below covers reloading and completing the request. |
| Regional prices and menu speech | Market view now lets players move left or right through three listings in each of six regions. Both the display and speech use the merchant’s quote and stock. Speech also covers the party lead, Talk cue, comparison effects, replacement gear, sale quantities and campaign completion. | The navigation model covered 648 input combinations and all 18 listings. The Linux check below covers the live menu. Source comparisons verified unchanged prices, item transfers and hidden-name filtering. Physical controller input and audible speech remain unverified. |
| Forest, Fire and shuffled Spirit on `37100fa44` | The ordinary Forest exit and re-entry worked. Wolfos stopped the approach to the garden. The Fire rescue never started. The played OTESS 21 New Game+ file entered Spirit from Desert Colossus and saved the west lookout clue as active. | The player could no longer move or pause after the clue. The supervisor forced the game to close. Both chest display lists in the supplied layout call segment 8. The event draw now binds the empty list used by an opaque chest before drawing either part. The next run tested that change on the same New Game+ file. |
| Shuffled Spirit lookout on `781e96043` | The same 265,069-byte OTESS 21 file entered from Desert Colossus and recorded the clue in slot 17. The player walked to the rendered chest and took the supplies. The notice and saved totals agreed on 20 rupees and 5 XP. | The player left and re-entered through the normal door. The event stayed won and paid nothing more. The earned File 2 was 265,532 bytes. The game closed normally. |
| Linux combat and reload on `781e96043` | On the pre-AVX Xeon X5670 and GTX 960, the extracted AppImage opened a campaign on Death Mountain Trail. Reef Bubble refused an out-of-range command and kept all 100 Power. Regroup worked during the Tektite fight. All three allies went down before the pause save. | A fresh process reopened the same party, accepted Regroup under lock and reached Kakariko Village. The 88,947-byte save stayed byte-identical. Both games exited normally. This checks refusal and charge retention. The earlier Windows cast shows the active ward. |
| Six regional markets on Linux | The player opened Regions from the Quest page and browsed all 18 listings. Moving left from Mountain item 1 reached item 3. Changing region selected the first item, including from Desert back to Forest. | Forest offered five nuts for 16 rupees with three bundles in stock. Village showed four bundles at 14 with “Local quest improved supply”. The other two Village goods showed regular supply. Browsing left the saved file unchanged. |
| Fire Temple forge and departure on `781e96043` | The player left for Death Mountain Crater and re-entered, used the west door to the forge and returned east to the upper landing without changing the key count. Breaking the vault seal brought out both guardians. Warping to Sacred Forest Meadow changed slot 10 from active to lost before the landing save. | The vault gave no claim, XP or payout. The slag-walkway goblin’s earlier theft of 20 rupees was separate. The 89,947-byte save records the departure. This run did not revisit the vault or complete the ambush. |
| Cavern and Water Temple approaches on `781e96043` | The Cavern run preserved the earned Ranch result, 140 rupees and markets across the Trail exit and re-entry. The hammer opened the entrance. The east jump from the central platform missed. In a separate file, the Hookshot and Iron Boots opened the Water Temple route. Removing the boots let Link climb onto the high walkway. | Room 11 and its escort were unreached. Two striders defeated Link before the dock. After Continue, the boots let him return to Lake Hylia. This confirms the submerged exit separately. The Lake market restocked at dawn, so its state could not serve as an unchanged control. |
| Shadow Temple approach on `781e96043` | Din’s Fire opened the Graveyard gate. The Hookshot crossed the first gap in both directions. The Lens revealed the hidden wall. The player returned through the ordinary exit to the Graveyard. | No death, key change or reward claim occurred. The 89,607-byte save covers the approach. The burial passage, crypt fight and memorial cache still need gameplay verification. |
| Packaged Windows Regions and Gear on `781e96043` | The clean Windows package opened adult Linkle at the Temple of Time and saved through Pause. A second process reopened the same 89,798-byte save. Forest potions, sticks and nuts cost 30, 10 and 16 rupees per bundle. Switching to Ranch selected the first listing, five seeds for 12. | Gear showed “???” for the missing recruit on bow #2 in Details, Compare and Confirm. Cancel returned to Compare. Back twice restored the highlight to #2 Common Warped. The file stayed byte-identical through browsing. Both games closed normally. The controls were keyboard inputs with speech off. |
| Lakeside scientist on packaged Windows `781e96043` | An adult save started with a discovered request. File Select reverted the Eyedrops to a Prescription. The request advanced anyway, and a new process reopened the same 89,057-byte save at the lab. Link took the sample outside, kept the bottled fish, returned to mix it and recruited the scientist. | The final 89,289-byte save recorded the completed quest and new recruit with the Prescription still equipped. A third process reopened the lab with the file byte-identical. First discovery was set up in advance. |
| Controller paths and rumor layout | The game’s SDL bindings route the pad buttons into the same input fields as the keyboard. A model checked 134,044 roster moves with one to 46 entries. Every recruit was reachable with at most five cursor moves from the first row. The 36 clues and 143 objectives fit the logical text bounds. | These checks cover mapping and menu logic. The keyboard runs show the longest roster labels at both aspect ratios. A physical controller and audible speech still need independent confirmation. |
| Darunia’s son in Goron City on `781e96043` | Adult Link found the young defender’s notice on the middle ring with the Fire Temple already cleared. The 89,286-byte save recorded discovery. A second conversation started the course and displayed “Roll here 1/3”. | The test sent the next confirmation before the save prompt was ready and read the prior save. Only discovery was verified on disk. The rolls, Trail defense and final recruitment remain open. |
| Epona at Lake Hylia on `781e96043` | Regroup worked on the lakeshore. Epona began at 0% Power. Link locked onto a grounded Blue Tektite and issued Focus. Epona moved toward it and turned. | The Tektite jumped and knocked Epona down during the turn. Its health bar stayed full and her Power stayed at 0%. This attempt showed approach and interruption. It did not establish hoof contact, recovery or knockback. |
| Rated finale and sword recovery on `781e96043` | The Knight OTESS 32 save showed zero clears. A late-game copy reached the arena, stunned Ganon with Light Arrows and landed rear Deku Nut hits. Zelda called Link to the sword. Ganon got back up after Link missed the pickup. A second opening led to the pickup animation and restored the sword on B. | Automatic review interrupted the test after the pickup. Phase two, the finishing blow, the Sages transition, the final reward and the saved rated clear remain unverified. |
| Cancelling an invitation | Skipping or closing a conversation with B no longer accepts the opposite hero’s invitation, starts Sheik’s drill, advances a lesson or changes the forge quest. Biggoron now offers to join before confirmation and announces the award only after it succeeds. | Focused C++ checks compared the previous and revised handlers. They covered cancellation, a confirmed retry, a repeated invitation, the recruit award and the original counterpart save. |
| Remembered meetings | A companion who meets their story counterpart now comments once per cycle. Returning through another entrance no longer repeats the exchange. The game keeps earlier memories and records which meetings appeared in the current cycle. Older Original saves use their existing memories. Older New Game+ saves can show one acknowledgment after the upgrade. | The change uses a previously reserved byte. Checks covered the layout, 5,120 reads of older or malformed data, 262,144 round trips and 6,144 meeting scenarios. The tests modeled visibility, alternate entrances, reopening a save and starting another cycle. |
| Lab conversation after recruitment | The scientist joined in the Windows test above, but the repeat conversation disappeared once the Eyedrops reverted. The lab now recognizes a completed request from the current cycle. A recruit inherited into New Game+ still needs that cycle’s delivery evidence. | Of 1,048,576 modeled combinations, the change affected only the 254 adult cases with a recorded completion and no other proof of delivery. |

### Stage 0 · Campaign rules, compatibility and content allocation

#### Choose the rules once

On a new Tesseract file, offer **Use defaults** and **Customize** before final confirmation. Show the five current choices, their effect, the resulting tier and a short warning that these rules stay with this save and its descendants. Let players go back, reset the draft or cancel before they commit. Saving the new file commits the choices together. Continue to allow ordinary equipment, party, tactic, control and accessibility changes.

| Setting | Easier | Middle | Hardest | Default | Points in column order |
| --- | --- | --- | --- | --- | --- |
| Enemy damage dealt | 75% | 100% | 125% | 100% | 0 / 2 / 4 |
| Enemy maximum HP | 75% | 100% | 125% | 100% | 0 / 2 / 4 |
| Downed allies after combat | Full HP | Half HP | Existing minimal HP | Minimal | 0 / 1 / 2 |
| Healing from combat supplies | 125% | 100% | 75% | 100% | 0 / 1 / 2 |
| XP for recruited reserves | Full | Half | None | None | 0 / 1 / 2 |

**Display rank.** Sum the five point values and preview the result after each choice. The two combat settings carry double weight. The default is **Hero, 9/14** (2 + 2 + 2 + 1 + 2). Changing only reserve XP to full would give **Knight, 7/14**. Only the hardest value in every row produces **Grand Sage**. These starting score bands cover all 243 configurations.

| Cucco | Adventurer | Knight | Hero | Sage | Grand Sage |
| --- | --- | --- | --- | --- | --- |
| 0–3 | 4–5 | 6–7 | 8–10 | 11–13 | 14 |

Rank describes the chosen rules, independent of player skill or completion. It grants no bonuses, rewards, extra difficulty, unlocks or progression privileges. Seed mode, controls, accessibility, appearance, party composition, subsequent play choices and cycle number do not affect rank. Show the five choices alongside the tier when inspecting a save. The same tier can represent different challenges. Keep the original values and scoring bands for existing rated saves if a later release changes the tuning.

Read the rules from File Select and the in-game campaign view. After creation both are read-only. Copying a file, reloading, changing age, using Rebirth and starting any New Game+ cycle preserve the choices and their scoring version. A new seed or opposite lead does not reopen setup. Existing files without explicit choices retain their previous gameplay values and display **Legacy** through their descendants. Start a separate new campaign to choose different rules.

**Combat application.** Apply the chosen HP and damage factors once to eligible enemy values after ordinary story, active-level and cycle scaling. Preserve immunities, zero damage, positive minima, representable limits and scripted phase thresholds. Never rescale a partially injured actor on reload. Keep environmental, puzzle and scripted damage independent. The recovery setting changes only the post-fight return of downed companions. The supply factor changes HP actually restored by combat consumables, within the normal HP cap. Preserve item count, fairy assignment, revival eligibility, safe rests and ordinary quest use.

**XP application.** An eligible active fighter still receives the full award. The reserve percentage grants additional XP to recruited, inactive fighters and never divides the active award. Determine both groups at the same instant, before a new recruit joins. Never pay both shares to one fighter. Count half shares across small awards so two one-point awards can grant one reserve XP. Reserve XP confers no combat participation, scaling weight, Power, quest witness credit or trial completion.

**Verification.** Check all 243 combinations with focused arithmetic checks, including the default, extremes and every tier boundary. Spot-test fresh creation, back, cancel, read-only inspection, a file copy and two successive NG+ cycles. Compare the same combat, downed ally, potion and XP award under the defaults and the two extremes. Confirm that new rules do not alter identical-seed item placements or ordinary story checks.

#### Save and content allocation

Establish the identity and save rules before adding quests. Reserve stable recruit IDs for the 36 additions, preserving the current counterpart ID. Distinguish the player lead from an empty selection where the existing format uses zero for both. Keep code that tests ownership separate from code that tests who is currently deployed.

Allocate quest, trial, tactic, item, appearance, event, reward and offer identities across the entire expansion. Assign each a lifetime and a source. A quest that needs a particular room, actor, age, item or follow-up must have a reachable place in the authored campaign, an upgraded save and a shuffled run. Resolve conflicting uses of a location here. Keep the optional recruitment routes reachable independently of the later economy and side branches.

**Exit evidence.** Round-trip old campaign saves with an earned and a locked counterpart, partially completed recruitment, a full inventory, a pending reward and a resolved event. Exercise IDs on both sides of the 16- and 32-bit boundaries and the last recruit in selection, equipment, saved orders and combat credit. Check an untouched Classic file. Verify the existing nine alone no longer unlock a locked counterpart, and a previously earned one survives a second reload.

### Stage 1 · Full party support and selection

Keep the controlled lead and two ordinary ally slots. Combat Navi remains a separate fourth fighter. Allow fewer allies. Keep active and reserve assignments visible in every selection view. Support saved party presets with an explicit preview of the lineup and ordered tactics. Applying one at a safe moment must leave all item ownership, equipped copies, current resources, assigned fairies and Navi's unlock intact. Reject an unavailable lineup before changing any slot and explain the conflict.

Start with six editable tactic rows per ally and six preset slots as planning defaults. Preserve the three existing rows in order, with added rows disabled. A preset can remember fighter identities and their rule order independently of other presets. Avoid copying live combat state into it. Check a full lineup, an empty slot, a reserve swap, a rejected duplicate, a level-locked action and a save and reload after switching between two presets.

Build the common fighter behavior for all 46 companions before authoring quest-specific rewards. Give each a recognizable combat form, joining implement or natural attack, basic action, default behavior, damage and recovery, and a way to rejoin after separation. The unlocks for actual play come in Stage 2. An unlocked test campaign only demonstrates behavior.

Handle unusual bodies explicitly. Test a large fighter beside a small one at a narrow door, flight under a low ceiling, spectral movement beside solid walls, a stationary skill followed by Regroup and a mounted-to-foot transition. A story NPC, mount or enemy must never be mistaken for its recruited counterpart. Preserve hostile variants, room-clear counts and progression triggers. Keep the main path usable with companions present or absent.

**Exit evidence.** Check selection, actor creation, an eligible action and reserve return for all 46 identities. In gameplay, sample each movement type in open ground, tight interiors and eligible dungeon spaces. Show a real action, loss of target, retreat and room transition. Include both leads at both ages, both Navi appearances and the unusual bodies above. No silent substitutions or area-specific loss of an otherwise eligible member.

### Stage 2 · Recruitment and discovery

Use the [regional quest premises and anonymous clues](tesseract-recruit-roster.md#37-candidates-by-region). Before discovery, reveal nothing. After discovery, show an anonymous region, clue, next objective and earned progress. Reveal identity, role and selection only on completion. Apply this to portraits, controller focus, speech, gear lists, notifications and dialogue as well as the roster.

Each route needs a trigger, playable objective, recoverable failure or interruption, repeat conversation, and one saved award. Resolve ordinary story rewards independently. Credit the eligible prior party before adding the level-1 recruit. Save the recruit, their applicable tactic reward and quest outcome together. Revisit the area with that recruit active and verify that the original interaction still works.

The following tables allocate every new recruit a distinct job. The last column describes an observable result to prove in Stage 3. Use the detailed [ranch and graveyard routes](tesseract-recruit-roster.md#proposed-malon-and-dampé-quests) for their respective encounters.

#### Forest and ranch · 7

| Recruit | Route to joining | Combat result |
| --- | --- | --- |
| Mido | Secure the forest gate patrol route | Intercept a blow aimed at a nearby ally. |
| Fado | Resolve the loose end on the Lost Woods trade trail | Mark a threat behind cover while retaining normal attack sight checks. |
| Know-It-All Brother | Complete targeting, block and dodge demonstrations | Call out the next visible enemy windup in time to respond. |
| Malon | After the adult ranch story, escort both horses home overnight | Clear a slow with Rally Call and let an ally reposition. |
| Talon | Complete a delivery and defend the supply crate | Push a closing foe away from the protected position. |
| Ingo | Win a fair rematch after the ranch story | Pressure a foe when another fighter flanks it. |
| Epona | Complete bond challenges after earning normal mount access | Kick a threat away and regroup safely in both open and confined spaces. |

#### Mountain and water · 6

| Recruit | Route to joining | Combat result |
| --- | --- | --- |
| Darunia's son | Complete the training route after freeing the mountain | Roll into guard and retreat behind the lead. |
| Rolling Goron | Beat the checkpoint course and secure the return path | Scatter eligible foes with a charge that stops safely in confined spaces. |
| Medigoron | Deliver ore and defend the quarry test | Hold a heavy guard and support an ally's weapon strike. |
| Zora diving instructor | Complete the expanded diving challenge | Interrupt a ranged windup with a water shot. |
| Zora shopkeeper | Recover and escort the lost shipment | Protect a teammate with a bubble and use an assigned potion legally. |
| King Zora | Complete the domain's recovery quest after the thaw | Hold a defensive position without trapping the player. |

#### Village, town and lakeside · 11

| Recruit | Route to joining | Combat result |
| --- | --- | --- |
| Dampé | After the race, follow all three lantern marks, defeat the named Poe and return the lantern | Expose a concealed combat target while leaving Lens puzzles intact. |
| Cucco Lady | Recover the strays and defend their pen | Remedy poison or slow and stagger susceptible foes with Cucco Swarm. |
| Granny at the potion shop | Follow the herbal trail for an optional recipe | Spend a limited remedy to counter a status or improve resistance. |
| Lakeside scientist | Test a mixture after the original delivery | Change the party's response to an elemental threat. |
| Fishing pond owner | Break the record and complete a follow-up challenge | Draw one eligible foe toward bait. |
| Guru-Guru | Resolve the windmill follow-up after learning the story song | Speed one prepared action without triggering a world song. |
| Carpenter Boss | Recover materials and defend the repair | Establish a temporary guard position. |
| Rescued carpenter | Secure the optional return route after the rescue | Shield an ally at a narrow approach without blocking passage. |
| Poe Collector | Complete a collection milestone and its dangerous follow-up | Weaken a ghost with a spectral shot. |
| Happy Mask Salesman | Complete the mask milestones and recover the additional mask | Divert an eligible target with a short decoy. |
| Richard | Return the lost dog and follow a scent trail | Warn the party of danger and briefly distract a threat. |

#### Desert and hidden encounters · 12

| Recruit | Route to joining | Combat result |
| --- | --- | --- |
| Gerudo fortress guard | Win the honor match after the rescue | Create and hold an opening with a spear. |
| Horseback archery attendant | Clear the new score bracket and a foot-combat trial | Prioritize a dangerous ranged attacker. |
| Training Ground attendant | Complete a timed match after legitimate access | Recognize the first guard-break opportunity. |
| Skull Kid | Resolve the music challenge and recover the token | Distract a foe at range with a decoy. |
| Business Scrub | Protect the merchant's route | Interrupt with a nut and provide consumable support. |
| Pierre | Complete the scarecrow song route and find both hidden locations | Hold attention from a planted position, then move with the party. |
| Freed Skulltula family member | Reach a curse milestone and complete the family follow-up | Weaken a snare and protect the trapped fighter. |
| Kaepora Gaebora | Find the perches and finish the pursuit trial | Warn of an approaching pack before contact. |
| Wandering Poe | Guide the light through the cursed clearing | Draw attention and expose a dark weakness. |
| Stalfos challenger | Return to a cleared room for an optional duel | Break an undead guard while remaining allied after transition. |
| Zora Domain courier | Finish the timed escort in the appropriate story phase | Reach a separated ally and remove a movement penalty. |
| Hyrule guard | Trace the missing watchman and complete the patrol | Cover a threatened caster with shield and spear. |

**Exit evidence.** Verify each route's prerequisites, interruption, completion and single award with focused checks. Play representative quests from all four regions, including an escort and a late pre-expansion save past a one-time trigger. For each prerequisite, remove only that unlock from the eligibility case and verify the final invitation is withheld. At 45, recruit the opposite hero through Talk exactly once and reload. Verify both lead choices, retained old unlocks, the original ten recruitment paths and all 46 selectable identities.

### Stage 3 · Progression, tactics and personal trials

Use the [progression rules](tesseract-plan.md#techniques-through-level-100) for the entire roster. Before implementing abilities, settle the action, target, cost, cooldown, visible cue, combat effect and cancellation conditions for every unlock. Give overlapping roles different reasons to join. For example, Malon keeps a group mobile, the courier reaches an isolated fighter and the Cucco Lady handles both debuffs and a pack interruption.

| Point in progression | Required behavior for each new fighter |
| --- | --- |
| Recruitment | Level 1 stats, usable basic and signature actions, a default tactic, a distinct full-Power benefit and a manually commanded Burst. |
| Levels 10 and 25 | Two techniques that give the player a new targeting or timing choice. |
| Level 40 | A further technique that works with another role or encounter state. |
| Level 50 personal trial | An individual challenge demonstrating the role. Check the actual levels of the whole active group at completion. Award the permanent upgrade once. |
| Levels 55 and 70 | Two additional techniques with working legal and unavailable states in the tactics editor. |
| Level 85 | A separate mastery challenge after the personal upgrade, with a permanent reward. |
| Level 100 | A level-only capstone and access to Great Fairy Rebirth. Confirm one permanent stat point, actual level 1 and retained permanent abilities. |

Make learned conditions reusable across compatible fighters. Include **Ally is slowed** from Malon and **Enemy is concealed** from Dampé. Evaluate the first legal, affordable action. Show why an action is unavailable and retain its saved position through Rebirth. Preserve manual Focus, Regroup and Burst commands. Honor the shared pouch, assigned bottle owner and real consumption at resolution. Prevent double spending when two fighters choose the same last supply.

Keep story progress, the mean actual level of participating fighters and cycle as distinct scaling inputs. Capture combat participation and scaling when the fight starts. Changing a reserve, earning a level or receiving a reward during the encounter cannot rescale the current opponent. Keep participation separate from the distribution of earned XP.

**Exit evidence.** Check all listed roles and unlock paths through mastery and Rebirth using focused cases. Sample attacks, support, successful and cancelled commands, a committed miss, a trial and Rebirth in gameplay. Check Power gain from effective support as well as attacks. Exercise the original roster against the new orders. Verify saved orders after a cold reload, including skipped level-only actions that become legal again.

### Stage 4 · Gear, rewards and wardrobes

Give every recruit a legal starting setup and a meaningful equipment choice. Use [the existing gear tables](tesseract-plan.md#proposed-equipment-by-fighter) and extend shared families where the action and fit agree. Include Malon's Ranch Crook and Dampé's Grave Spade and Grave Lantern. Use role-appropriate implements or accessories for nonhumanoid fighters. Preserve two-hand exclusions, one wearer per copy, reserve ownership and the lead's story equipment. The opposite hero shares the lead's eligibility with a separate loadout.

Allocate drops, quest rewards and merchant offers before balancing prices. Keep the ten-copy limit per affixable base, locks, last quest-base sale protection, pending replacement decisions and exact saved rolls. A recruitment reward at capacity must still unlock its recruit and retain the unresolved gear choice. Keep existing reward claims and versions stable when adding new sources.

Separate cosmetic ownership from combat bonuses. Offer purchases, personal quest rewards and level or Rebirth unlocks. Show requirements for discovered looks, preview them at safe moments, equip and remove accessories, and keep the chosen look through age changes and reloads. Preserve ordinary story costumes, functional tunics and Navi's two earned forms.

**Wardrobe minimum.** All 46 companions have at least one alternate appearance and one independently selectable cosmetic accessory each. Count coverage per companion, even where styles are shared. Add two new player outfits beyond Forest, Trail and Wayfarer. Each must fit child and adult Link and Linkle, giving eight lead outfit and body combinations. Check the opposite hero in both identities at both ages. A combat equipment bonus cannot substitute for an appearance unlock.

**Exit evidence.** Test shared transfers between original and new recruits, both accessory slots, an incompatible wearer, a two-handed swap, an inventory at capacity, a locked copy, cancellation and duplicate reward attempts. Check a quest unlock with a pending item across reload. Verify unlock, preview and equipment coverage for all planned appearances. In gameplay sample each distinct body type and both lead outfits across ages. Compare stats, hit behavior and permissions before and after a cosmetic change.

### Stage 5 · Six optional branches and 18 event placements

Provide six connected side routes with an entrance, objective, optional payoff and reliable return. Use existing geography where it works and add side rooms where necessary. Each branch must be playable without a particular recruit. Do not consume progression keys, replace an original check, skip a mandatory gate or strand the lead after a save or age change.

The locations below are proposed assignments for Stage 0 to check against actual layouts, collision, entrances and camera limits. Each placement is a separate playable space. Keep the three shipped placements and add 15. A different random roll in the same spot does not count as another location.

| Branch | Proposed entrance and return | Side objective | Distinct event locations on the branch |
| --- | --- | --- | --- |
| B1 · Forest | Forest Temple courtyard to a garden loop | Restore a safe passage for returning scouts | Garden wall rescue, gardener's cache, root shelter campsite |
| B2 · Foothills | Dodongo's Cavern to a disused freight passage | Clear an optional supply route | Cart track goblin, loading bay fight, injured delver at the lift |
| B3 · Mountain | Fire Temple to a cooled forge gallery | Recover a lost shipment without disturbing prison gates | Slag walkway goblin, forge vault cache |
| B4 · Water | Water Temple to a maintenance channel | Reach a landing and return at a valid water level | Dock rescue, dry ledge delver, spillway campsite |
| B5 · Village | Shadow Temple to a burial passage | Trace a missing patrol through a side crypt | Crypt fight, memorial cache |
| B6 · Desert | Spirit Temple to a caravan refuge | Reconnect two stops on a desert route | Refuge delver, lookout campsite |

| Event | Existing placement | Additional branches | Completion rule |
| --- | --- | --- | --- |
| Loot goblin | Forest Temple room 0 | B2, B3 | Resolve escape or capture once using the actual theft amount and existing payout limits. |
| Rescue under attack | Fire Temple room 0 | B1, B4 | Require help and survivor success for a payout. A loss leaves the main route open. |
| Fight already underway | Jabu-Jabu room 9 | B2, B5 | Distinguish intervention from watching another party win. |
| Cursed cache | New | B1, B3, B5 | Leave it sealed or win the ambush for one gear roll and event XP. |
| Stranded delver | New | B2, B4, B6 | Heal or escort to safety. Both routes resolve the same claim. |
| Wrong-era campsite | New | B1, B4, B6 | Follow a time-displaced clue to a cache with a contextual exchange. Provide a solo route. |

Keep the event offer and resolution stable for its seed, rules, cycle and location. Test each event independently of ordinary room clearance. An event actor and a scheduled adventurer representing the same party must agree about who is present, what happened and which reward is due.

**Exit evidence.** Check the identities, reset rules and claims for all 18 locations. Use short visits near the entrances to check physical access and safe return on each branch. Sample each event type in play, distributing success, failure, departure and reload cases across the sites. Demonstrate that rewards cannot be collected twice. Verify an old event save and an example on a shuffled route.

### Stage 6 · Six recurring adventurer parties and six regional markets

Use a local cast with recognizable duties, destinations, relationships, jobs and remembered outcomes. Let the player meet each party during travel, intervene in a job and find them again after the outcome. Time and completed events drive schedules within the campaign. Resolve departures and arrivals when the player revisits. No online service or real-world clock is required.

The following assignments are a design starting point. They tie the same six branches to specific needs, contacts and consequences. The adventuring groups are separate from the 46 recruit slots.

| Market | Recurring party and route | Job and consequence |
| --- | --- | --- |
| Forest | Scouts between the forest paths and B1 | Reopen a route. The scouts can offer a later lead and improve local remedy supply. |
| Ranch and field | Carters between the ranch and B2 | Protect a delivery. A loss increases demand for provisions until the next delivery. |
| Mountain | Forge crew between the settlement and B3 | Recover a shipment. Local metal goods become easier to obtain. |
| Lake and river | Divers between the lakeside and B4 | Return salvaged supplies. The next visit reflects the change in restorative stock. |
| Village | Night watch between the village and B5 | Assist a patrol. A later shift remembers the result and adjusts demand for protective supplies. |
| Desert | Caravan guards between the fortress and B6 | Reopen a trade stop. The next caravan can replenish travel supplies. |

Give each party a returning contact, a reason to move, a visible job state and a later encounter reflecting help, refusal or failure. Record outcomes once even if a job and a dungeon event share a scene. Keep relationships consequential through dialogue and job availability. Prevent simultaneous appearances, crossed age states, permanently missing essential vendors and story interruptions. Run any urgent encounter on gameplay time and suspend it with normal pauses and transitions.

Regional stock, demand, shortages and prices respond to quests, local trade and adventurer outcomes. Show the relevant cause, current quantity, total price and expected restock conditions before confirmation. Apply changes to eligible optional trade. Preserve progression-shop prices, wallet checks, the existing nine-digit purse, quest sale minimums and the exact rolled equipment listings already presented. Keep all six markets useful after a shortage. Bound price changes and check that immediate buyback or repeated room entry cannot manufacture profit or duplicate stock.

**Exit evidence.** For each party compare two outcomes and their regional effects in focused checks. In gameplay, follow a party through departure, return and reload. Exercise a purchase and sale, a shortage and replenishment, cancellation and insufficient funds across representative markets. Confirm unaffected regions stay independent unless a route explicitly connects them. Recheck an old offer and an ordinary progression shop.

### Stage 7 · Contextual dialogue and campaign UI

Give each new recruit an exploration observation, a useful combat call and a deliberate Talk exchange. Use witnessed events to choose lines, respecting the current age, identity reveals, actual party, active quest, encounter state and events remembered from a previous run. Give each region a party exchange involving two companions and a reaction to meeting someone out of the ordinary timeline. Include reactions to returning adventurers and changed market conditions. The original Navi hint collection stays separate.

Prioritize warnings over casual chatter. Display one readable bubble at a time. Interrupt stale lines at doors, cutscenes, story conversations or a party change. Keep the ordinary Talk target and exit interactions accessible. Avoid revealing a hidden recruit through a relationship, a filter, a saved preset or a vendor preview.

Connect roster, rumors, objectives, tactics, presets, statistics, trials, appearance, gear, market offers, jobs and seed details through consistent controls. Support fast navigation across all 46 entries, a clear return path, readable locked conditions and an empty state on a fresh file. Preserve selection when the player inspects an item and returns. Reuse the [existing UI examples](tesseract-ui-mockups.pdf) for presentation where applicable.

**Exit evidence.** Use a controller from a fresh file and from a full roster. Find a rumor, follow its objective, assemble a party, edit tactics, compare a reward, find an active job and inspect a changed price. Exercise dialogue before and after a reveal, during active combat, on cancellation and after changing age. Test the longest entries and the last recruit in both 4:3 and widescreen. Check that speech and focus text follow the same unlock rules.

### Stage 8 · Clear history, campaign continuity and New Game+

Preserve UTESS generated seeds and OTESS player-entered seeds, including cancellation and error handling. Keep the authored story route for the first cycle. In New Game+, the lead must be able to complete the shuffled progression route without any optional recruit, job, purchase or branch. Keep optional rolls independent of progression placement. Reproduce content with the same seed, cycle, rules version and relevant settings. A saved outcome always takes precedence over a fresh roll.

#### Clear history belongs to the save

Show **clears**, **current cycle** and **rank** separately in File Select. In campaign details, show the completed cycles in order, including the lead, mode, seed and rank for each recorded finish. Count the original story clear as the first. Beating the finale again on the same cycle, reloading the ending, settling a pending reward, copying the file or starting New Game+ never adds another clear.

Record the first successful completion of a cycle together with its completion state. A New Game+ slot inherits the source's record and starts its own next cycle unfinished. Two descendants keep independent results. No global total is shared across saves. A clear cannot change a rank or unlock an easier ruleset. For legacy files, preserve the clear count supported by the saved cycle and completion state. Label prior history as Legacy and leave unknown details unspecified.

| Example | Current cycle | Completed clears | Rank |
| --- | --- | --- | --- |
| New default campaign | Original, in progress | 0 | Hero |
| Original ending saved | Original, complete | 1 | Hero |
| New slot created from that ending | NG+1, in progress | 1 | Hero |
| New slot cleared twice at the same finale | NG+1, complete | 2 | Hero |
| Original source reopened | Original, complete | 1 | Hero |

#### Carryover by feature

| State | Reload and age change | New Game+ in a separate slot |
| --- | --- | --- |
| Clears | Keep completed cycles and the current completion flag | Inherit the record and start the next cycle incomplete. |
| Earned recruits and counterpart | Preserve ownership and valid party assignments | Carry earned identities, including an earlier counterpart. Reflect the chosen lead. |
| Campaign rules | Show the locked choices and tier or Legacy | Inherit unchanged for every descendant. Choose the next seed under the existing seed mode. |
| Fighter development | Preserve current levels, XP, Power, permanent bonuses and abilities | Start at level 1 with fresh XP and empty Power. Carry Rebirth points, trial upgrades and mastery. |
| Tactics, presets, appearance and Navi | Preserve choices, ownership and partial hint progress | Carry choices, learned options, unlocked looks and Navi progress. Keep level-locked orders dormant. |
| Wallet and gear | Preserve actual balance, inventory, pending choices and prices | Carry the full balance. Apply existing gear reset rules and start the new cycle with usable joining kits. |
| Quests, encounters, branches and markets | Resume the actual objective, job, claims, stock and event outcomes | Start fresh run objectives, stock, offers, jobs and encounter claims. Keep earned unlocks without issuing duplicate recruitment rewards. |
| Party memories | Respect witnesses, identity reveals and current age | Acknowledge past events where appropriate. Do not let memories bypass current story checks. |

**Exit evidence.** Compare old and new files, both seed modes and both lead choices. Load saves just before an age change, a recruitment, a pending reward and the finale. Play the transitions. Repeat the ending and verify one clear. Open a completed file, create a second slot with the other lead, play the opening, confirm a reachable shuffled check and reload both slots. Exercise a later cycle and confirm the source file retains its original state. Compare clear counts and locked rules after a copy, a repeated finale and two independent descendants.

### Stage 9 · Integrated verification and release readiness

Use targeted campaign coverage on Windows. Routine builds compile, link, package and run focused checks for changed behavior. A continuous automated playthrough from the opening to the credits is outside the target. Use existing disposable saves near important decisions. Set up the prerequisite, then perform the action being tested through the actual game. A prepared reward or pre-set completion flag cannot prove that its trigger works.

| Windows checkpoint | Observe in the game |
| --- | --- |
| Fresh and upgraded files | Create, cancel and reopen. Check both seed modes, lead selection, old earned state and a locked counterpart. |
| Recruitment and party | Follow a clue, finish a quest, retry after interruption, switch presets and check the 44 to 45 to 46 transition. |
| Exploration and combat | Cross a doorway with an unusual companion, enter a named fight, use a tactic and a Burst, lose a target and recover. Verify contact and actual effects. |
| Progression | Award XP, reach a technique threshold, complete a personal trial and mastery, then use Rebirth and reload. |
| Rewards and appearance | Resolve a full inventory, buy and sell, preview and equip a look, change age and reopen the file. |
| Optional routes and society | Visit a branch, help or pass a party, revisit a contact, observe a market change and continue the main route. |
| Endgame and carryover | Play from a late save through the finale transition, open New Game+, enter a shuffled area and reload both files. |
| Unaffected modes | Start a Classic file and spot-check the ordinary randomizer for unexpected campaign state. |

Use focused checks for complete lists, masks, formulas, saved identities, unlock conditions and reward uniqueness. Spread short in-game checks across the stages as content lands. At integration, select examples from each region, combat role, movement type and high-risk boundary, including the first and last added IDs. Reuse applicable earlier evidence. Repeat changed paths and the features that depend on them. Never present a sampled interaction as proof of every permutation.

**Linux.** Build the Linux package from the same revision as Windows. On native Linux, launch the packaged build with supported user-supplied data, create or open a Tesseract file, enter gameplay, move, issue an ally command in combat, save, quit and reopen. Check input and essential UI. A successful build alone leaves the Linux smoke test open.

**Release decision.** Verify both packages start from clean locations and contain the required port resources without original game data, personal saves or settings. Distinguish build success, focused checks, gameplay observations and unresolved gaps. Keep delivery of the earlier Windows candidate separate from this milestone. Publishing packages or tags is a separate action.
