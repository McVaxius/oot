# Tesseract Milestone 4 · The Great Deku Tree, misremembered

**Current milestone · Planning complete · January 2, 2027** · [Playable baseline v0.0.0.26](https://github.com/McVaxius/oot/releases/tag/v0.0.0.26) · [Milestone 3 closeout](tesseract-plan-3.md) · [Earlier design decisions](tesseract-plan-3.md#technical-scope-and-milestone-4)

> “You broke through the web and fell into the water? That's strange. I distinctly remember the water being above us.”

In **New Game+**, a suspicious stranger in Kokiri Forest offers to show you a place he remembers. The entrance is familiar. Inside, the rooms go farther than they should, the hazards follow different rules and three sub-bosses stand between your party and a super boss.

Milestone 4 opens an offline **raid series** with one complete, expanded version of the Great Deku Tree. The long-term goal is a reimagining of every dungeon, roughly in main-story order. Dodongo’s Cavern and Jabu-Jabu’s Belly would follow in later installments. Each raid can be cleared **once per New Game+ cycle**. The stranger’s line above, the encounter names and the tuning below are design proposals.

## Scope

| Area | Direction |
| --- | --- |
| Raid | Take the ordinary party through an expanded dungeon with three sub-bosses and a super boss. Each has a small selection of gear with higher-tier affixes. |
| Difficulty | Add dungeon boss affixes, larger packs and an optional restriction on cheat settings at file creation. Keep today’s behavior as the default. |
| Companions | Give recruited allies nicknames. Let them react to their story selves, unlikely company and places where their presence would raise eyebrows. |
| Appearance | Review adult Linkle, improve the four alternatives to Forest green and give both adult heroes a more muscular option earned together. |

**Build order** · Start with the New Game+ trip to and from the first room. Prove the first sub-boss, its reward and a fresh launch before building the other three fights. Settle the difficulty choices before balancing the full route. Review the adult silhouettes and draft the first companion exchanges early so outfit fitting and dialogue can proceed independently.

## 1. Protect the campaign and its history

### Entry, progress and return

| File or event | Expected behavior |
| --- | --- |
| Original campaign, including a cleared Original | Completing the story still unlocks New Game+. The stranger offers no raid on this file. |
| New or existing New Game+ file | Talk to the stranger in Kokiri village to enter. Show the dungeon and its status before travel. Declining leaves the party in the village. No second story clear or recruitment quota is required. |
| Defeat or voluntary exit | Let the player try again. Preserve completed sub-bosses and earned gear. Resume at a safe point before the first unfinished fight. |
| Super boss defeated | Record the raid clear and the reward together. Return safely to Kokiri Forest. The stranger acknowledges the win and cannot send the party back into that raid this cycle. |
| Next New Game+ cycle | Reopen each raid once in the new cycle. Starting a descendant never changes the source slot or another descendant. |

Keep story clears and raid clears separate. A raid never changes the seed, ordinary dungeon state, quest flags, keys, shuffled item locations or story rewards. Keep both the original dungeon and the main route playable before and after a raid. Classic and standalone Randomizer files retain their usual behavior.

### Save compatibility

The [save reader](../soh/soh/SaveManager.cpp) expects exactly five choices for the current rated format. Simply extending that list would turn valid rated files into Legacy files. Read each generation by its original rules, including the difficulty inside each clear record. Preserve Legacy as Legacy and a five-rule Hero as 9/14. A five-rule Grand Sage stays Grand Sage. New rules lock at creation and follow the file through New Game+.

Check an old unrated file, a five-rule file, an existing New Game+ file and a new file through File Select, Campaign, save, fresh launch and New Game+. Compare the source and descendant separately. Preserve earned recruits, six-row gambits, presets, equipped and locked copies, pending loot, outfit ownership and earlier clears under their existing inheritance rules.

## 2. Make the difficulty choices predictable

| New choice | Default | Higher settings | Change to difficulty score |
| --- | --- | --- | --- |
| Dungeon boss affixes | Off | On | +1 |
| Pack size | Normal | Hard ×1.5 or Gannon ×4 | +1 or +3 |
| Restrict cheats | Off | On | +5 |

New files have eight choices. The five original rules contribute up to 14 points. The three additions contribute up to 9, for **23 points total**. Keep the default at **Hero 9/23** with zero reserve XP. Reserve **Grand Sage 23/23** for every hardest option. Keep ranks cosmetic. Show the score before confirmation and the appropriate maximum for each file in File Select, Campaign, speech and clear history.

### Restricted runs

The optional [cheat restriction from issue #12](https://github.com/McVaxius/oot/issues/12) is a voluntary challenge rule. Identify the Ship settings that grant direct advantages, starting with invulnerability, unlimited resources and bypassing progression. Explain the affected options before the player confirms the file. Disable their controls and effects for that file, including shortcuts and settings already enabled before loading. Keep autosave, accessibility, input remapping and ordinary quality-of-life options available.

Switch between a normal file with a cheat enabled, a restricted file, and the normal file again. Repeat after restarting and in an inherited cycle. The restricted file must ignore the cheat while the other file keeps its preferences. No retroactive flags on older saves.

### Pack size

Multiply the **whole encounter**, including its original enemies. The [four supported locations](../soh/soh/Enhancements/Tesseract/Encounters.cpp) already change size when the first combat recruit joins. Benching that recruit does not reverse the increase. Each cell gives the total **before → after recruitment**.

| Location | Normal | Hard | Gannon |
| --- | ---: | ---: | ---: |
| Forest Temple entrance | 4 → 6 | 6 → 9 | 16 → 24 |
| Fire Temple entrance | 4 → 6 | 6 → 9 | 16 → 24 |
| Death Mountain Trail bend | 4 → 6 | 6 → 9 | 16 → 24 |
| Jabu-Jabu Boomerang room | 8 → 12 | 12 → 18 | 32 → 48 |

Proposed pacing keeps the current group on screen first and brings in reinforcements from clear positions as enemies fall. Never require 48 bodies at once. Keep one named leader and one named reward where applicable. The Trail remains open field combat. Leave unrelated enemies, puzzles, unsupported layouts and story spawns alone.

Test each location on both sides of recruitment. On Gannon, check a crowded spawn point, leaving mid-fight, returning, saving and reopening. Count real enemies defeated, check ordinary XP and prove that the final enemy releases any required room clear. Watch for an early unlock between waves and a stuck door if an enemy cannot spawn.

### Dungeon boss affixes

Start with the eight dungeon finals. Gohma and King Dodongo already have dedicated health scaling. Use them to verify that an affix can change a real attack without scaling damage twice. Then test **Phantom Ganon** across paintings and reflections, and **Twinrova** through the merge and shield discharge, before covering Barinade, Volvagia, Morpha and Bongo Bongo.

Choose one readable effect from a short list of compatible effects per boss. Keep it stable for the same seed and cycle, even when the boss changes form. Protect weak points, required items, stun windows, defeat scripts, warps and rewards. With affixes on, demonstrate the warning, effect and counterplay. With them off, compare the same attack. The proposed scope covers the eight dungeon finals. The story finale and the raid’s own mechanics stay separate. Raid loot keeps its higher-tier affixes with either setting.

## 3. Expand the Great Deku Tree

Build a connected route with new traversal and rooms between fights. The stranger gets one detail wrong each time. The web is a bridge, the trunk opens sideways into a hollow and the pool hangs overhead. Let the player see the next danger from a safe ledge before crossing it. After each sub-boss, give the party a safe spot to change gear and gambits or return to the village.

Control Link or Linkle as usual. Bring up to two chosen allies and the earned Navi slot. Allies follow their six ordered gambits, including Bursts. The D-pad stays available for item hotkeys. Make each mechanic solvable without a specific recruit, a manual ally command or an item that a shuffled cycle might place late.

| Proposed fight | What the player does | What proves the design works |
| --- | --- | --- |
| Sub-boss 1 · The Webcaller | Cross the woven bridge while the caller summons attackers from either end. Interrupt the call or dodge the rush. | Stopping the call buys breathing room. Missing it creates a recoverable fight. A Boss only gambit holds Power. |
| Sub-boss 2 · The Hollow Keeper | Follow a ward as it passes between the keeper and two root knots. Strike the exposed knot to open the keeper’s guard. | The ward has a visible direction and a clear opening. A Named+ gambit can spend here. |
| Sub-boss 3 · The Rainmaker | Watch the pool overhead. Step off trembling planks before water crashes down, then cross the drained lane to attack. | The warning works through movement and sound as well as color. Allies can reach safety and rejoin the attack. |
| Super boss · The Warden | Read the call and the moving ward while the falling water changes which routes are safe. Break the ward, evade the sweep and commit during the opening. | The three signals remain distinguishable together. A Boss only ally spends on the Warden. Both leads can finish with ordinary controls. |

### Gear and repeat visits

Give each of the four bosses a small, distinct selection of items with compatible higher-tier affixes. Start balance testing with two or three possibilities per boss and one awarded copy per victory. Use existing Rare and Legendary effects as the starting point. Keep the ordinary gear economy and story reward pool intact. There is no extra currency or separate completion chest.

Use the existing Gear comparison, lock and pending-reward behavior. At ten copies, protect equipped and locked items. Cancel, save and reopen to verify the exact pending roll. A full inventory must never trap the party, lose the award or let players reroll it by leaving. Test an earlier pending drop before granting another. Reopening the file, changing the party or repeating the conversation cannot award any boss twice in one cycle.

**Map feasibility** · Prototype one new room and the return trip with the current game archive before committing to the whole map. Credit [SoH: Unbound](https://preludeoflight.com/wiki/oot/guides/unbound) for pioneering larger scenes and expanded limits, as requested in [issue #17](https://github.com/McVaxius/oot/issues/17). Any runtime or archive change needs a separate compatibility decision.

## 4. Let the party react to the world

[Issue #8](https://github.com/McVaxius/oot/issues/8) builds on [seven location conversations and six existing meetings](../soh/soh/Enhancements/Tesseract/Story.cpp). Keep the original exchanges, including Darunia, Mido, Dampé, Nabooru, Ingo and King Zora meeting their story selves. Count new conversations separately.

- **Nicknames.** Offer rename and reset in Party for all 46 earned companions. Keep the original name alongside the nickname in Party and in quest guidance. A nickname changes display text only. Check duplicate names, the longest supported name, empty input, a form change, speech, saving and New Game+. Keep undiscovered recruits anonymous.
- **Meetings.** Use the active lineup that witnessed the scene. Let the story finish and control return before a short first reaction. Leave a longer response under ordinary Talk. Only mark a reaction seen when it appeared. A reserve, a blocked view or an interrupted transition cannot silently consume it.
- **Unexpected company.** Start with young Zelda in the Market and the Gerudo Guard alongside Nabooru after Twinrova. Compare both present, one present and neither present. Preserve the reveal order, the original speaker and the reward. Avoid combat prompts and repeated lines at every doorway.

The proposed target is six new meetings with a companion’s story self and six new party or location reactions, each with a distinct optional follow-up. Count by situation. Variants of one conversation count once. Check the first visit, a revisit, a changed party and an inherited cycle.

## 5. Review the adult heroes and outfits early

Start the visual review alongside the campaign work. Settle the face and silhouette before fitting every outfit. Use the same camera, light and pose to compare the current release with the proposed change.

| Review | Reference and acceptance |
| --- | --- |
| Adult Linkle | Match the [character selection art](tesseract-character-select.png) in face shape, hood, braids, mantle and proportions. Keep the [original runtime image](tesseract-linkle-runtime-reference.png) for history. Use v0.0.0.26 as the actual before view. |
| Alternate outfits | Compare Trail, Wayfarer, Crimson Mantle and Moonweave against Forest green, as requested in [issue #7](https://github.com/McVaxius/oot/issues/7). Keep each outfit distinct and the wearer recognizable at gameplay distance. Check both ages and leads. |
| Shared adult looks | Keep standard Link as the default. Use the selection portrait for broad-shouldered Link and the [adult on the right](tesseract-linkle-age-concept-v2.png) for Linkle. One unlock grants both. Keep child bodies unchanged. |

The earned option applies to the lead and the recruited opposite hero in either unlock order. The exact unlock condition remains open for the visual review. Keep it out of the raid loot tables. Preserve the choice through age changes, lead swaps and New Game+. Check the picker, the actual equipped outfit, sword and shield use, running, riding and a close conversation. Compare reach, damage and permissions before and after. Keep the N64 style. Spend at most three refinement rounds on small imperfections. Broken equipment, missing body parts or gameplay changes still need correction.

## 6. Prove the release

1. On Windows, verify access from an existing New Game+ save and a newly earned cycle. Complete the entire route. Exercise defeat, withdrawal, full gear storage and a fresh launch. Confirm four boss rewards, one raid clear and no change to the story clear count. Try to re-enter after victory, then enter successfully in the next New Game+ cycle.
2. Verify the packaged Windows x64 and Linux x86-64 builds from the same revision. On native Linux, enter the raid, play a real encounter, save and reopen. Retain pre-AVX compatibility. Check Classic and ordinary Randomizer for regressions in shared code.
3. Report progress separately for rules and saves, packs, bosses, raid encounters, reactions, appearances and platforms. Separate implemented behavior from observed gameplay. Recheck affected scenes without reopening the [465 unverified Classic contexts](tesseract-plan-3.md#what-the-465-unverified-contexts-represent) as a blanket requirement.
4. At publication, put the build and player-visible changes at the top of the README. Use actual gameplay screenshots and inline animated WebPs for the new features. Identify prepared demonstrations, unresolved limitations and the exact builds tested.
