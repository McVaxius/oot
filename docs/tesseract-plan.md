# Tesseract design and build plan

Implementation plan for the Windows Codex CLI run. The [starter prompt](tesseract-cli-prompt.md) is ready to paste after approval. The [execution checkpoint](#execution-checkpoint) is the single record of implementation progress.

## The game

Play Ocarina of Time as Link in real time, with two allies you select from your recruited roster. Zelda supplies the movement, targeting, shields, dungeon tools, music, and puzzles. FF12 supplies companions you can give standing orders, spells and items with a purpose, and enemies whose resistances matter. The Diablo influence comes through readable fights, distinctive drops, and gear that changes which tactics you bring.

Play the first campaign on the authored route. Recruit sages through their story milestones and discover other allies through optional quests. Experiment with different teams and unlock combat help from Navi through dialogue. Clearing the story opens a seeded New Game+ that starts with the recruits earned on the selected clear file. The randomizer changes where Link finds progression items, while encounter and loot variation give the same room different tactical answers. Companions notice when people, places, and events meet out of the original order.

**Release target.** One local single-player mode on the Windows build of Ship of Harkinian 9.3.1. The initial release includes the approved opening presentation, Link and Linkle selection and starter outfits, party combat and tactics, the confirmed roster, contextual dialogue, progression, loot and economy, the three selected dungeon events, and a New Game+ route through Shipwright's randomizer. The sections below define their acceptance checks. Use native Windows on the machine running Codex CLI for every build and test. Keep game rules portable and preserve existing build targets.

The initial roster is the six sages, Sheik, Biggoron, Navi's secret combat unlock, and the opposite hero as the final recruit. Link and Linkle are appearances for the player lead. Malon, Dampé, the Cucco Lady, and the other recruit candidates remain design references. The general companion wardrobe and the three additional dungeon event concepts are later features. Navi's two looks and the player's appearance menu are part of the initial release.

### Title and opening sequence

Use **Tesseract** for external project materials and **Ocarina of Tesseract** as the title shown when the game opens.

Layer a portrait of an older Link behind the running horse on the title screen and carry his face through the opening cinematic. Keep the face broad and faint in wide shots, with eyes and scars coming through as the lighting changes. Let the horse, title, and original camera movement stay readable in front. Use a placement that works in both 4:3 and widescreen and let the backdrop fade with the opening sequence. The portrait can suggest a possible future without explaining that future in the intro.

**Approved face concept.** [Older Link face study](tesseract-title-older-link-concept.png), generated with the built-in image tool. The brief uses an original, nearly frontal portrait of a late-40s forest swordsman with a powerful square jaw, muscular neck, heavy unhappy brow, tired blue eyes, disheveled graying blond hair, stubble, and healed eyebrow and cheek scars. Painterly dusk light and a dark green wrap let his silhouette read when faded behind the horse.

**Title screen mockup.** [Ocarina of Tesseract title screen](tesseract-title-screen.png) uses a 4:3 frame captured from the local Shipwright opening before the original logo appears. The original in-game Epona, rider, moon, and hillside remain visible, with the approved portrait softly blended into the sky and the new title and **Press Start** on the slope. The still shows the look to aim for during the opening animation.

**Timing study.** The [4.6-second animated preview](tesseract-title-preview.webp) reuses the saved Shipwright frames. Older Link is visible while Epona crosses the hill. The title fades in first, with **Press Start** following after it settles. Use the still for layout and the preview for timing. The running game uses its opening scene and renders the portrait and title as layers.

**Opening check.** During the Windows release pass, verify the face is present as a backdrop during the horse sequence and across the whole cinematic. Check the framing and title readability in 4:3 and widescreen, replay and skip transitions, and ordinary return to the title.

### Character select and player outfits

Offer **Link** and **Linkle**, the female version of Link, when creating a Tesseract save. Both are the same playable lead with the same stats, growth, techniques, equipment permissions, animations, timings, hitboxes, and story progression at both ages. Use one gameplay profile and animation rig with two appearances. Linkle uses higher-pitched versions of the same player vocal sounds. Resample the effort calls, yells, and other voiced cues with a common pitch setting while keeping their gameplay trigger frames. Use the chosen name in character labels. In this plan, Link's gameplay rules apply to either appearance.

Give **Linkle** an original, N64-era low-poly model with paired blond braids, a short green hooded mantle on her starter outfit, simple color blocks, and proportions that read in the same camera framing as Link. Design her own face, closures, and outfit details for both ages. Fit the braids and outfit to the shared rig so cuts, poses, and gameplay timing stay consistent across the two appearances.

**Approved age concept.** [Child and adult Linkle](tesseract-linkle-age-concept-v4.png), generated with the built-in image tool. Compare both ages in the same full-body stance on one ground line. The child has a round face, a larger head relative to her body, and a compact torso and limbs. The adult has a longer face with softer jaw planes, a smaller head relative to her height, longer limbs, gently sloped shoulders, and relaxed arms. Her tunic follows a natural adult bust, waist, and hip line. The paired blond braids and green hood carry across both ages, and the adult wears one brass hoop earring. Use visible polygon planes and simple painted textures for the late-1990s N64 look. The adult silhouette and earring are appearance details on the shared player rig. [First age study](tesseract-linkle-age-concept.png).

**Character select mockup.** [Adult Link and Linkle side by side](tesseract-character-select.png). The menu uses the approved adult Linkle artwork and a matching adult Link concept generated with the built-in image tool. Link's art brief uses low-poly shapes and painted textures, blond hair, a pointed green cap, a practical green tunic, and a brass hoop. The gold outline shows which character has controller focus.

Offer a small set of cosmetic outfits at character select and let the player preview and change them at safe moments through **Appearance**. Link and Linkle share the same unlocks and outfit choices. Fit each outfit to their child and adult appearances. Keep combat armor, tunic abilities, scripted disguises, and equipment bonuses governed by the normal gameplay selection. Show the gameplay equipment separately when a scene or tool requires its functional outfit. Later outfits can use the same purchase, quest, level, and Rebirth rewards planned for the companion wardrobe.

Save the chosen lead, owned outfits, and current look with the file. In New Game+ show the same selection with the source character and look preselected. Either choice uses the same carried progress and wardrobe. Existing Tesseract saves without an appearance choice use Link and the starting outfit.

**Player appearance test.** Create a file with each choice and exercise child and adult movement, attacks, combat gear, and a scripted traversal check. Verify matching stats, animation timing, and hit results with the same equipment, and compare the player vocal pitch. Switch outfits, reload, and start a New Game+ file to verify the preview and wardrobe ownership agree with the save and that cosmetic changes leave combat stats and tunic functions intact.

## Real-time combat and party orders

- The standard active party is **Link plus two selected recruits**. Navi always accompanies Link in her usual role. Her dialogue unlock adds her as a secret fourth combat member while both ally slots stay available. Link keeps player control, Z-targeting, blocking, dodging, and timing attacks. Leave either ally slot empty if you want to travel with a smaller party. Manage the roster and equipment at safe moments.
- Each recruit comes with a useful default behavior and a short editable list of **ordered tactics**. An order pairs a visible condition and target selector with an action. On each decision tick, the companion picks its first legal, affordable action. A short cooldown, stable target choice, and a fallback behavior keep the party readable under pressure.
- Start with conditions the player can recognize. Use Link's target, an enemy with its guard up, an enemy weak to an available element, and a wounded ally. Useful actions include attack, cast, protect, heal, and retreat. In combat, give Link quick commands to focus on his target or call the party back. Check the port's controller bindings before choosing inputs.
- Keep enemy telegraphs and the player's timing relevant. An ally's hammer strike can open a guard, an archer can pressure a target outside sword range, and a spell can exploit a weakness. Use a small shared vocabulary for physical attacks, elements, guard, stagger, resistance, and immunity. Show useful feedback at the point of impact.
- Use windups, costs, and cooldowns on a simulation clock. Recheck the target and resource availability when an action resolves. Cancel a queued action when its target disappears or the player leaves the room. Reserve automatic item use for explicitly enabled orders and an assigned combat pouch.
- Keep party positioning out of puzzle logic. Companions follow and fight in supported areas, make room for Link, and regroup at safe anchors after falls, long traversals, and scene changes. Suspend control and combat during cutscenes, room loads, and unsupported traversal. Link supplies switches, keys, songs, age transitions, and dungeon tool checks.

**First playable encounter.** In an existing Forest Temple combat room, play as Link with Saria against a small encounter based on existing enemy actors. Link holds an enemy's attention while Saria chooses a clear bow shot. Give her a first-priority interrupt order and a fallback attack. Verify that she responds to a new target, cancels when line of sight breaks, and leaves doors and room-clear flow working. Add a second companion and an armored enemy once that works. Darunia opens the guard, Saria exploits the opening, and Link decides when to close in.

### Learning new tactics options

Start with a small tactics library that lets every recruit use their joining kit effectively. Complete some quests and challenges to discover additional conditions and target selectors. The chooser lists those options after they are learned. At the quest reward, show the new option and an example of how it can be used. Use the two confirmed recruitment quests as the first opportunities to earn orders.

| Unlock source | Learned option | Example order |
| --- | --- | --- |
| Sheik's recruitment trial | **Enemy is casting** | Interrupt an eligible caster. |
| Biggoron's recruitment trial | **Two or more enemies close together** | A wide cleave or Ground Slam on the closest valid group. |

Malon's **Ally is slowed** and Dampé's **Enemy is concealed** remain examples for their proposed quests. The library uses the same save and reuse rules for all earned options.

Treat the learned options as a saved library for the run. Every compatible recruit can use a learned condition or target selector. Each recruit's action list still follows their own permanent unlocks, current level, equipment, and resources. For example, learning **Ally is slowed** gives the player a reusable condition, and Malon's healing action still has its own level and item requirements.

Save a newly learned option with the event that awarded it. Carry the library and saved tactics through Rebirth and from the selected completed file into New Game+. Keep the same behavior for a saved tactic whose action has a current level requirement. The rule waits for that action to become usable again, and the evaluator continues to the next eligible rule in the meantime.

**Tactics library test.** Complete the two trial routes through their normal entry points. Check the chooser before and after the awards, then assign an earned condition and exercise the configured rule in an actual fight. Reload and repeat the award trigger to check single ownership. Carry the source file into New Game+ and verify the conditions, target selection, and rule order are present on the new file.

### Power Meter Burst

Give Link and each combat companion an individual **Power Meter**. An active fighter builds their own meter through meaningful combat contributions. Credit landed attacks, timely guards and interrupts, and support effects that protect, heal, or reposition an ally in danger. Give periodic damage and multi-hit actions credit based on the action or outcome so a single animation cannot fill a bar by itself. Empty swings, idle time, and healing someone already at full health give no charge. Let several useful exchanges build toward a full bar. Tune the exact rate during playtests.

At full charge, that fighter's ordinary basic attack gains a small role-specific boost for as long as the meter stays full. The player may bank it across fights or spend the entire bar on that fighter's **Burst**. Give Link and each currently active companion a clearly named Burst in the quick party commands. The player chooses the fighter and confirms the action, and regular orders resume after it. Offer a distinct full-meter icon and keep the bar separate from health and mana. A failed command before the move starts leaves the charge available. Once the move commits, it spends only its user's meter and resolves under ordinary targeting, collision, and encounter rules.

Track charge per recruit through room changes, reserve swaps, and save/load. Start new recruits and each New Game+ cycle with empty meters. Link retains direct control and aims his Burst through normal targeting. Each fighter's joining kit supports their Burst. Other gear works when it can execute the move. Apply a modest basic damage bonus if the usual full-meter effect does not suit the equipped basic attack. Navi gains a meter when she joins combat, and her two later looks use the same Burst. Personal-trial upgrades stay permanent. Spending a bar leaves those upgrades available.

| Fighter | Basic attack while full | Proposed Burst |
| --- | --- | --- |
| Link | Normal sword hits build more stagger. | **Hero's Sweep** follows a deliberate windup with a broad slash that can stagger an exposed group. |
| Rauru | Basic light bolts deal slightly more light damage. | **Daybreak** bursts around the selected enemy with light damage and dispels one eligible spell ward per foe hit. |
| Saria | Basic arrows build more stagger against an exposed target. | **Canopy Volley** fans arrows through a small group and briefly pins eligible enemies on clear lines of sight. |
| Darunia | Ordinary hammer hits build more stagger against guarded enemies. | **Fault Line** sends one ground tremor in a line and breaks eligible heavy guards. |
| Ruto | Her basic thrust carries a little extra water damage. | **Undertow** draws eligible foes toward a valid tether point and slows them briefly. |
| Impa | Her basic flank hits add more stagger. | **Shadow Pass** slips through a clear flank route and cuts across two eligible threats along the way. |
| Nabooru | Ordinary scimitar cuts pressure a guard more. | **Sun Mirror** plants a short shield arc for nearby allies and reflects the first eligible spell projectile to hit it. |
| Navi | Her basic light spark deals slightly more light damage. | **Fairy Flare** lights up nearby foes and marks their eligible weaknesses for party follow-up. Both looks use the same effect. |
| Sheik | Her basic needle throws do slightly more damage. | **Vanishing Act** draws enemy attention to a smoke decoy and follows up with a strike on an exposed target. |
| Biggoron | Ordinary sweeps add stagger. | **Forge Splitter** winds up a wide greatblade swing that exposes armor on targets whose guard it breaks. |
| Opposite hero | Normal sword hits build more stagger. | **Hero's Sweep** uses the same sword sweep as the lead, issued through the companion's separate meter and the party command. |
| Malon | Basic crook jabs add a little stagger to enemies closing on her. | **Back to the Gate** swings the crook to make space, clears Slow from nearby allies, and briefly steadies them against a follow-up. |
| Dampé | Basic spade hits add stagger to foes his lantern revealed. | **Graveyard Procession** trails lantern light that draws eligible foes along a short route, then ends in a wide shovel swing. |

**Burst test.** Fill two meters through different roles in an actual Windows fight. Check a basic attack before and at full charge, then spend one meter through quick commands and verify the other fighter stays full. With full charge, test an invalid target and a valid burst that later misses. Verify that a reserved recruit keeps their charge through a swap, a saved full meter reloads correctly, and a new cycle starts empty. Test an upgraded Navi in both looks and check that an earned permanent technique still works immediately after a Burst.

## Recruitment and roster

Recruit each sage when the corresponding story milestone is satisfied. Use the [recruit roster and quest leads](tesseract-recruit-roster.md) for the additional roster, suggested quest roles, and secret unlocks. Zelda joins as Sheik through an adult-story secret. The candidate list includes drafted quests and combat kits for Malon and Dampé for review. Impa remains her own Shadow Sage recruit, and both can be active when recruited. Use story completion as the ordinary campaign signal, with a single roster interface for selection and loadouts. Recruit records survive save/load and time travel. When a story scene needs the original cast, temporarily remove active companions and restore their roster state afterward.

| Recruit | Unlock |
| --- | --- |
| Rauru | Light Sage story milestone |
| Saria | Forest Sage awakening |
| Darunia | Fire Sage awakening |
| Ruto | Water Sage awakening |
| Impa | Shadow Sage awakening |
| Nabooru | Spirit Sage awakening |

Only reveal a recruit's name and identifiable portrait in the menus after the player earns the unlock. Before that, use the anonymous Rumors view for discovered clues, region, and progress. Re-use the player's existing game data and supported actor animations for the pilot. Verify each kit's visuals and hit timing before adding scope to its animation work. The companion versions of the bow, tether, and Mirror Shield have combat effects. Zelda's dungeon checks continue to read Link's abilities.

Navi accompanies Link from the start and gives her usual guidance. Hearing every entry in a finite checklist of unique optional Navi conversations unlocks her as a **secret fourth combat member**. Define that checklist against the target version and award credit on completed dialogue. Provide a count and an in-game way to replay missed eligible conversations as their story checkpoints become known. Verify repeat lines, dismissed text, child and adult visits, and save/load so the unlock is achievable in a normal run. Her combat kit can start with a brief mark that exposes an enemy's weakness to the party. Give it a visible cue and a cooldown so the player can act on it. Regular encounters remain completable with the standard party.

### The final recruit in the Temple of Time

Once the player has unlocked every other playable companion, their opposite hero appears in the **Temple of Time**. Link finds Linkle. Linkle finds Link. The launch requirements are all six sages, Sheik, Biggoron, and Navi's combat unlock. Count earned recruits whether active or in reserve. The roster definition supplies the requirement set for the shipped content. Talk to the opposite hero in free play to recruit them at level 1. Keep the encounter out of scripted Temple of Time scenes. The opposite hero occupies one of the two normal companion slots and uses the existing follower, Gear, and tactics controls. Link or Linkle remains under direct player control.

Save the unlock and the companion's own stats and loadout under a stable counterpart identity. Use the same age-appropriate appearances, animation rig, base growth, gear eligibility, and voice rules as the lead. Give the ally an AI version of the hero's combat kit and its own Power Meter. Story abilities, puzzle tools, progression flags, and the player's inventory and loadout remain owned by the lead. On a New Game+ file, an earned counterpart is available at level 1 under the usual carryover rules. If the player chooses the other lead for the new run, display and voice the companion as the new lead's opposite. Its saved tactics and permanent progression follow that companion record.

**Final recruit test.** Visit the Temple of Time with one required recruit missing, then with everyone else unlocked, including Navi's combat role. Talk to the counterpart and verify exactly one level-1 recruitment through reload and repeat conversation. Verify Link finds Linkle and Linkle finds Link. Play with the counterpart in a normal ally slot and confirm the lead controls puzzles and a separately earned Navi still uses her secret slot. Start New Game+ from that save with the other lead selected and verify the counterpart changes appearance and voice while preserving companion carryover and leaving the source save intact.

**Roster test.** Exercise every story unlock once, reload across it, and repeat the trigger with a full party. Check both ages, incapacitation, cutscenes, and the return to active control. With both ally slots filled, verify Navi travels with Link before the unlock, then joins their next eligible fight as the fourth member after the final dialogue. Check that her mark affects the encounter and both allies retain their slots after save/load. Test one optional quest reveal and load a party with Sheik and Impa as separate active recruits. On a randomizer file, test reordered medallions separately. A shuffled reward and a sage's story completion are distinct events.

### Contextual party dialogue

Give active companions short, optional comments during exploration and fights, plus a **Talk** interaction for longer reactions when it is safe. Use a brief bubble above the speaker so Link can keep moving and fighting. Approaching or focusing a companion outside combat can offer the normal **Talk** action when it will not take priority over a story NPC, door, or other world interaction. Use Shipwright's existing message box for that conversation. The companion can repeat the gist of a missed comment while its context still applies.

Shipwright's [actor name tags](../soh/soh/Enhancements/nametag.cpp) already render multiline, camera-facing text above an actor. Start there for the in-world label. Tesseract supplies the speech styling, duration, line wrapping, event selection, and display rules. Use the existing [message system](../soh/src/code/z_message_PAL.c) and [custom message manager](../soh/soh/Enhancements/custom-message/CustomMessageManager.h) for deliberate conversations. Verify placement with the real game font, HUD, targeting reticle, and supported aspect ratios before settling on the renderer.

Author short lines with explicit requirements about who is present, where the party actually is, Link's current age, what just happened, and what the speaker has seen or remembers. Track the current room and world state separately from ordinary story order and from randomized item ownership. Read actual events such as a cavern opening, a visible threat, or a guard breaking before mentioning them. Carryover companions can remember events already established on the selected completed file. They can also see that this run's world has changed back. Before a reveal, use the identity Link knows in the current run. Ordinary comments and conversations leave puzzle, quest, reward, and Navi unlock flags alone. Only an explicitly designated Navi checklist entry can count toward her combat unlock.

When an encounter or arrival matches a specific unusual situation, give that reaction priority over a generic room line. Make meeting someone at the wrong age or returning before their own story milestone part of the companions' experience. Write a few distinctive scenes and pair exchanges, then let each recruit fall back to a line grounded in the current event, or stay quiet. Start with an exploration observation, a useful combat call, and a longer Talk exchange for each release recruit. Add authored variations for the age and party combinations the modes actually allow.

- **Quest scenes.** Remember which active companions could witness an authored quest beat. Let them react in the first quiet moment after control returns, or at an authored pause in a scene that explicitly supports a bubble. Let the original dialogue and camera finish their beats. Clear a pending remark if its speaker leaves or the next event makes it stale.
- **Packs and affixes.** React to a pack entering the fight, an enemy behavior the companion actually saw, or a named lead whose affix has been revealed. Write specific lines for the mechanic. A fast lead can prompt a warning about getting surrounded, and an oversized lead can earn a remark about its reach. Keep the affix label and telegraph available independently of chatter.
- **Seeing themselves.** Match a recruited companion to a distinct story actor by character identity and confirm they can actually see one another. Author some scenes where both versions can be present. The NPC keeps the original quest role and the companion owns the reaction. Trigger the exchange once at the authored meeting, even if the player can revisit it from two entrances. Respect current identity reveals and existing rules for scenes that need to clear the party.

| Actual situation | Example line |
| --- | --- |
| Child Link brings a carried-over Darunia to Death Mountain before that run's cavern entrance is opened. The party is in sight of the blocked entrance. | **Darunia** “Back here already, brother? The cavern's still sealed.” |
| A companion Darunia can see his story counterpart in Goron City in an authored New Game+ scene. | **Darunia** “That's me all right. I know that scowl.” |
| Impa and Sheik are active together. A visible threat approaches from Sheik's left and Link has yet to learn Sheik's identity. | **Impa** “Sheik. On your left.” |
| Saria sees the target's guard break. | **Saria** “Now, Link!” |
| Saria sees a named lead with Super Speed rush past Link while the rest of its pack catches up. | **Saria** “It's already behind us!” |

Keep one bubble visible at a time, with a short readable line and a per-event repeat limit. Favor useful combat calls while fighting. Let short exchanges take turns. Keep bubbles out of the way of enemy tells, targeting, and core HUD information. Clear or skip a bubble when the speaker leaves the scene, is no longer visible, or a cutscene or ordinary textbox takes over. Before a queued line is shown, check that its speaker and referenced event still apply.

**Dialogue test.** In normal Windows play, trigger a room observation, a quest-scene reaction, and a named-pack call once its affix is visible, then Talk during a safe moment. Compare the named fight with an ordinary pack. Confirm that movement and combat continue during the bubble, that transitions clear stale comments, and that story dialogue takes precedence. On a seeded New Game+ save, take carried-over Darunia to the sealed cavern as child Link and meet his story counterpart in Goron City. Compare the lines with the cavern open, the counterpart absent, and Darunia out of the party. Check that the original Goron City quest interaction still works. With Impa and Sheik active before the identity reveal, address Sheik by the name Link knows. Try a shuffled progression reward that leaves the local story state untouched and verify the same local story reaction.

## Leveling and unlockable abilities

Each fighter has their own level and XP from **level 1 through level 100**. Every sage starts at level 1 on first recruitment, regardless of how far Link and the others have progressed. Navi likewise starts at level 1 when her combat role unlocks. A reserve member retains their level and XP when selected again.

- Award XP for completing quests, opening chests for the first time, and defeating bosses. Tie quest, chest, and boss XP to the normal completion, opening, or victory event for that run.
- Give respawnable trash enemies a very small repeatable XP reward per legitimate defeat. Named monster packs award a modest XP bonus. Keep meaningful progress centered on quests, exploration, and bosses.
- Award XP to eligible active fighters. Combat credit uses the roster that began the encounter. Quest and chest credit uses the active roster when the event happens. If a boss or quest recruits someone in the same sequence, finish crediting the existing party before adding the new level-1 recruit.

The level 1–100 curve provides combat growth and unlocks character-specific techniques. Keep Link's heart containers, magic capacity, and traversal tools tied to the original adventure. A technique can take a place in a sage's ordered tactics or a compatible direct command. Link can earn techniques of his own, such as a timed shield counter, while retaining direct player control.

### Individual stat sheets

The player lead and all combat companions have their own level, XP, level-1 base attributes, growth curves through level 100, and base resistances. Navi gets a combat sheet when she earns combat access. Each character grows according to their role. Darunia can gain Strength and Stamina faster, Saria can favor Dexterity, and Rauru can favor Intelligence and Wisdom. Show base, level growth, permanent Rebirth points, gear, and current total as separate columns.

| Attribute | Combat effects |
| --- | --- |
| **Strength** | Melee damage and resistance to slows, snares, and other effects that impede movement. |
| **Dexterity** | A slight movement speed bonus and tighter shot accuracy while Z-targeting. |
| **Intelligence** | Magic damage and general resistance to incoming magic. |
| **Wisdom** | Maximum mana. |
| **Stamina** | Maximum HP and poison resistance. |

Show derived HP, mana, melee damage, and spell power beside the attributes. Keep original quest upgrades as the base of Link's heart and magic progression. Stamina and Wisdom add effective combat capacity, and Link's story still determines when magic becomes available. Keep Dexterity's speed bonus small enough that jumps, doors, and routes keep their expected timings. Z-target accuracy affects the targeted shot behavior while preserving the player's manual aim controls.

Show innate and effective resistances on a separate view. Start with physical and elemental affinities used by the launch roster and enemy packs, plus status protection for slow and poison. Equipment and abilities can modify those values and may also affect **armor** and **stagger power** as secondary stats. Base resistances and role strengths come from the fighter and enemy data. Tune mitigation limits at combat resolution so the stat sheet can retain every permanent point earned.

Use a **virtual level** in the name header computed as 100 × completed Rebirths plus actual level. Six Rebirths and actual level 66 display as **Link (666)**. Show actual level and Rebirth count below the name. Combat scaling and Rebirth eligibility use actual level.

**Stat test.** Level two fighters with different growth profiles and compare their stat sheets. Check melee, magic, mana, HP, Z-target accuracy, slow, and poison against in-game results. Verify the virtual level, gear modifiers, and base and effective resistance values across save/load.

### Rebirth at Great Fairy fountains

A Great Fairy offers **Rebirth** for a fighter at **level 100**. Choose the fighter and one of Strength, Dexterity, Intelligence, Wisdom, or Stamina, then confirm the change. The chosen stat gains exactly **+1 permanently**. The fighter returns to level 1 with fresh XP and their own base stats, plus that new point and all earlier Rebirth points. Their level-derived stat gains start over. Gear bonuses are calculated separately from the fighter's base and permanent stats.

Record the stat increase, increment of that fighter's Rebirth count, and level reset together as one save operation. Other fighters keep their own levels and stats. Earned major upgrades stay available, while ordinary techniques follow the fighter's new level. A fighter may Rebirth again each time they reach level 100. Carry the permanent bonuses and Rebirth count per fighter into New Game+.

**Rebirth test.** Open the real Great Fairy menu with a level-99 and a level-100 fighter. Confirm eligibility only at level 100. Choose a stat, check exactly +1 over that fighter's base and earlier Rebirth bonuses, and confirm their level, XP, and level-derived growth reset. Check the virtual level display of 700 at actual level 100 with six Rebirths and 701 after the next Rebirth. Verify that other fighters are unaffected, a cancelled or repeated confirmation leaves stats consistent, and save/load and New Game+ preserve the permanent bonus. Start a new fight and verify scaling uses the active average after the reset.

### Sage techniques by individual level

A sage joins at level 1 with the signature action in the first column. Regular techniques use that sage's own level. Levels 10 and 25 are proposed first thresholds. Each sage's major upgrade requires both a late-game active-party average and their own trial. An active average of 50 is the proposed threshold for the first balance pass. Once earned, the upgrade permanently changes a signature action or adds a new capability to that sage's kit. Its effects apply through normal actions and their ordinary cooldowns.

| Sage and item inspiration | At recruitment | Proposed level 10 | Proposed level 25 | Permanent upgrade after the personal trial |
| --- | --- | --- | --- | --- |
| **Rauru · Temple of Time Light Arrows** | Light Shot damages foes weak to light. | Ward protects a vulnerable ally from the next spell hit. | Dispelling Shot removes a temporary enemy spell buff. | **Radiant Shot** permanently upgrades Light Shot. It cracks one layer of an eligible magical guard and opens the target for a party follow-up. |
| **Saria · Forest Temple Fairy Bow** | Cover Shot attacks Link's target from clear range. | Pinning Arrow briefly roots an eligible moving enemy. | Interrupt Shot stops a susceptible windup and gives Saria a priority reaction. | **Split Shot** adds a second arrow to Cover Shot when a second eligible target is visible. It pressures two enemies while Link handles the one in front. |
| **Darunia · Fire Temple Megaton Hammer** | Hammer Strike builds stagger against armored enemies. | Ground Slam staggers susceptible enemies in a short arc. | Brace steadies Darunia before a heavy hit and lets him hold the front. | **Megaton Strike** strengthens the signature hammer hit. It breaks an eligible heavy guard and sends a short shockwave through enemies immediately beside it. |
| **Ruto · Water Temple Longshot** | Tether checks the movement of one eligible enemy. | Rescue Line draws a sage from a danger area to a valid nearby position. | Water Burst hits a tethered target and interrupts an eligible ranged windup. | **Double Tether** gives the signature tether a second line to an eligible target nearby. Both lines help Link group enemies for a follow-up. |
| **Impa · Shadow Temple Hover Boots** | Hover Step crosses a short, valid stretch of dangerous ground to reach a flank. | Flank Strike rewards reaching an exposed side. | Feint baits a committed attack and gives Impa room to evade. | **Hover Counter** gives her a quick counter whenever her signature Hover Step cleanly evades a committed hit. |
| **Nabooru · Spirit Temple Mirror Shield and Silver Gauntlets** | Mirror Guard blocks in front of Nabooru and sets up a scimitar counter. | Reflect turns an eligible magical projectile back at its source. | Gauntlet Counter staggers an enemy after a successful heavy block. | **Mirror Bastion** extends her signature guard to one nearby ally and reflects an eligible projectile through the upgraded guard. |

Rauru's Light Arrow kit draws on the Temple of Time story reward. The five dungeon kits use their own dungeon items as combat inspiration. Each upgraded signature action works with the sage's joining kit, including at level 1 when carried into New Game+.

| Other confirmed fighter | Starting combat kit | Proposed level 10 | Proposed level 25 | Permanent personal upgrade |
| --- | --- | --- | --- | --- |
| Link/Linkle | Direct sword, guard, and dodge controls. | Shield Counter rewards a well-timed manual block. | A focused strike follows a clean opening. | Use the player's level-85 mastery and its challenge. |
| Navi | Light spark and a short-lived weakness mark. | Brief warning before an eligible incoming hit. | Focus the mark on a valid nearby enemy threatening an ally. | **Great Fairy upgrade** strengthens the mark and adds her ward. |
| Sheik | Quick needles and a smoke feint. | Follow a foe that commits to a feint. | Delay a caster with a prepared needle. | **Sure Feint** opens a follow-up after a successfully baited attack. |
| Biggoron | A wide, deliberate **Forge Cleave**. | Set Feet prepares him to withstand a heavy hit. | Sweep a vulnerable group away from a threatened ally. | **Forge Follow-through** gives a clean cleave an armor-breaking follow-up. |
| Opposite hero | Hero sword, shield, and dodge actions controlled through party tactics. | A timed shield counter. | Follow up on a guard the party has opened. | **Knight's Counter** strengthens the joining-kit shield counter after a well-timed block. |

### Techniques through level 100

Keep the ordered tactics editor as the way to tell each companion when to use their learned skills. Level-only techniques become usable at the recruit's current level and become usable again as they relevel after Rebirth. Permanent techniques, once earned, stay usable through Rebirth and from the start of New Game+. The game keeps saved tactic orders through a reset. It marks an unavailable action with its required level and moves on to the next legal rule.

The proposal gives every recruit early techniques, late techniques, and a level-100 payoff. The joining kit and the level 10 and 25 steps above establish the role. Levels 40, 55, and 70 extend it. Keep the permanent companion personal-trial upgrade tied to its active-party threshold. Offer a second permanent mastery at individual level 85 after the personal upgrade and a short mastery challenge. The player lead earns their level-85 mastery with their own short challenge. Level 100 grants a powerful level-only move that the player can use before choosing when to Rebirth.

| Fighter | Level 40 | Level 55 | Level 70 | Level 85 permanent mastery | Level 100 technique |
| --- | --- | --- | --- | --- | --- |
| Link | Dodge counter after a clean evade | Follow-up strike against a broken guard | Focus shot on a target selected by the player | A clean block opens a faster manual recovery | Shield-break combination |
| Rauru | Ward against a telegraphed spell | Light follow-up on a dispelled enemy | Briefly suppress a supported enemy buff | A successful Light Shot weakens a fresh magical guard | A light circle that dispels eligible buffs nearby |
| Saria | Longer pin on an exposed target | Cover shot that slows a charging enemy | Overwatch aimed at telegraphed attacks | A rescue shot can interrupt an eligible threat to a wounded ally | A volley against up to three visible targets |
| Darunia | Guard tremor after a solid hammer hit | Heavy check that pushes an eligible attacker back | Counter slam after a successful Brace | A signature hammer hit steadies one adjacent ally | **Hammer Line**, a short line of stagger from a heavy strike |
| Ruto | Longer movement check on a tethered target | Water guard against a projectile aimed at an ally | Water follow-up after a successful tether | Her signature tether creates a clearer opening for Link's next hit | A current sweep against tethered nearby foes |
| Impa | Safer pivot after a successful flank | A feint that draws attention from a wounded ally | A quick counter that can interrupt a thrust | A clean Hover Step gives Impa a reliable recovery on landing | A two-part intercept through valid combat positions |
| Nabooru | Aim an eligible reflected shot back at an attacker | Scimitar riposte after a heavy block | A brief shield stance covering two close allies | A successful reflection strengthens her next guard | A narrow reflected strike powered by an eligible incoming attack |
| Navi | Inspect a target to reveal its weakness | Warn Link just before a supported heavy attack | Strengthen a ward on a low-health ally | Earlier warnings give the party more reaction time | A stronger ward against one dangerous hit per ally |
| Sheik | Strike after a successful feint | Interrupt an exposed caster | Pull attention off a wounded ally through a smoke feint | The signature feint creates a reliable opening for Link | A fast two-step strike against exposed enemies |
| Biggoron | Recover faster from a cleave that hits a guard | Retaliate after a successful Set Feet | Press an exposed armor seam after the follow-through | A clean cleave leaves him steadier against the next hit | **Quarry Break**, a focused overhead blow against exposed armor |
| Opposite hero | Dodge counter after a clean evade | Follow-up strike against a broken guard | Focus a shot on the lead's selected target | A clean block opens a faster recovery | Shield-break combination on an eligible target |

These are proposed techniques. Each optional quest recruit needs one comparable path to level 100, based on their own combat role. Choose that path when selecting the recruit from the candidate pool. Keep late techniques within the same costs, targeting, and encounter restrictions as the joining kits.

**Technique retention test.** Learn and use a level-100 technique, a personal-trial upgrade, and a level-85 mastery through normal entry points on a disposable file. Rebirth the fighter and load the save. Check that the permanent actions remain usable, the level-only action shows its requirement and is skipped by its saved tactic, and the same rule starts using it again at level 100.

### Personal trials

These trial pitches use each character's joining kit in an isolated challenge so an eligible party can attempt a trial even with a new level-1 recruit. A clear records the upgrade once, then makes it available in ordinary play.

- **Rauru.** Time a light hit through the opening of a spell-warded foe.
- **Saria.** Interrupt a susceptible windup from a clear firing position and land Cover Shot on a moving target during Link's attack.
- **Darunia.** Break a heavy guard with hammer stagger and survive the counterattack that follows.
- **Ruto.** Tether a moving enemy to give an ally time to reach a safe position.
- **Impa.** Cross a hazardous strip with Hover Step, evade a telegraphed strike, and land a flank attack.
- **Nabooru.** Cover Link against an eligible projectile and answer a heavy melee strike with a block and scimitar counter.
- **Sheik.** Draw an enemy into a smoke feint and interrupt a separate caster within the same drill.
- **Biggoron.** Use a deliberate cleave to break the guard of an armored practice opponent, then recover before the counterattack.
- **Opposite hero.** Block a telegraphed blow and counter through the opening with their joining sword and shield.

### Navi's Great Fairy upgrade

Complete the dialogue collection to unlock Navi's basic fourth-member kit. Later, reach the major-upgrade active-party average and finish her own fairy trial to **permanently upgrade Navi**. Her enhanced kit strengthens the weakness mark and adds a party ward she can use through an ordinary tactic. The menu offers two cosmetic looks after the upgrade, a compact winged fairy and a taller humanoid fairy. Both have original Navi-specific features, a distinct silhouette and outfit, and blue-white wing effects. Use the Great Fairy base model only as a rig or prototype reference. Both menu choices keep the upgraded abilities and the same combat behavior. Save the chosen look with the profile.

### New Game+ and progression checks

New Game+ carries earned permanent techniques into active use from the start, including Navi's fourth-member combat unlock, Great Fairy upgrade, and preferred look. It also carries each fighter's permanent Rebirth stat bonuses and Rebirth count. Every fighter starts the new run at level 1 with fresh XP and their own base stats plus earned Rebirth points. Ordinary learned techniques become usable again as each fighter reaches their own level requirement. Keep the major upgraded action usable with the character's starting kit. The world placement solver continues to use Link's dungeon capabilities.

In a real game, earn XP through a quest, a chest, a boss kill, and a respawnable trash kill. Verify the small trash reward and one-time credit for completed quest, chest, and boss events. Take a new level-1 sage into combat with higher-level fighters, reach an individual technique threshold, then swap a sage out of reserve and complete an eligible personal trial. Test the trial and level prerequisites in both orders. Verify that each upgrade changes its signature action, survives fights, scenes, and save/load, and works from the start of a New Game+ file. Verify that Navi's menu changes her appearance while preserving the same mark and ward in both looks.

## Combat stats and monster scaling

Resolve outgoing damage, mitigation, hit behavior, resources, and affinities through each fighter's individual attributes and resistances. Dungeon abilities continue to come from Link's adventure.

Scale monster stats with three inputs.

1. **Story progress.** Early story encounters start weaker. The baseline rises through the middle of the story and is highest toward the finale. Use recorded story milestones for the curve, and give enemy types their own base stats so a small field enemy and a boss retain distinct roles.
2. **Average active level.** Take the arithmetic mean of the individual levels of the fighters in the encounter. Link counts, the selected allies count when they can join the fight, and Navi counts once her combat unlock is active. Use only the active fighters. For example, Link at 18 with sages at 14 and 1 gives an average of 11. Use that average to raise or lower the scaled combat stats relative to the current story baseline.
3. **New Game+ cycle.** Use the completed run count as the difficulty factor. The first story run is 0, New Game+1 is 1, New Game+2 is 2, and each subsequent completed cycle increases it by one. Each unit adds a very small amount to the difficulty modifier. Tune that amount in gameplay tests and keep the cycle count uncapped. The character level cap of 100 is independent of the cycle count.

Take the active composition and level snapshot when an encounter starts. Keep the rating stable through incapacitation and level-ups during that fight. Recompute it for the next encounter. Preserve the rating when a saved encounter resumes. Apply scaling to the health, attack, and defense of eligible enemies. Keep original telegraphs, vulnerability windows, scripted boss phases, and progression checks. Treat story phase, active average, and the cycle as combat inputs while the randomizer uses its existing world-placement and reachability rules.

**Scaling test.** Compare early and late story encounters at the same active average, and then change one selected sage's level in the same phase. Verify that an unused reserve member's level leaves the rating unchanged. Test Navi before and after her combat unlock, snapshot a fight across a mid-battle level-up, and verify a scripted boss's phase transitions. Compare cycles 0, 1, and 2 at the same phase and levels, then confirm a higher cycle number still increments and survives save/load.

### Fixed encounter density

Increase the number of monsters in supported combat encounters to **2× or 3× their original count**, with 2× proposed as the normal authored count and 3× for rooms that can support a larger pack. The spawn count is a fixed property of the encounter. Solo Link, Link plus two allies, and a party with Navi all face the same number of monsters in the same encounter. Story progress, average active level, and New Game+ cycle continue to scale enemy stats independently. Preserve scripted boss actors, puzzle triggers, entrances, and camera space when authoring denser packs.

### Rare named monster packs

Eligible encounters occasionally roll a named pack with a monster affix such as **Super Speed** or **Extra Large**. Give the named lead a readable name and affix label, with the pack's ordinary enemies around it. Start with one affix per named lead. Speed variants move faster within encounter limits and retain readable attack tells. Extra Large variants use room-appropriate collision, camera, and reach bounds.

Show the name and affix on targeting and in the post-fight rewards. Give named fights a separate roll for eligible combat loot and a modest XP bonus relative to that ordinary pack. Use a stable encounter identity and a separate encounter roll for repeatable seed results. Preserve the rolled pack and award it once per eligible defeat across retries or reloads.

**Encounter test.** Verify fixed 2× and 3× room counts across all party sizes and clear flows. Force each rare affix with a test seed and verify its label, effect, reward, and ordinary door and puzzle behavior.

### Random dungeon events

Roll occasional optional events in authored spaces inside dungeons. Use the stored run seed, cycle, dungeon, and event slot so reentering the room or reloading returns the same offer or outcome. Pick spaces with usable routes, clear camera sightlines, and a safe way to walk past an event. Briefly identify what's happening in the HUD, with a separate event state from ordinary room clearance. Keep event rewards optional and let all entry and exit routes work with Link alone. A companion can warn the player when they actually see a theft, an escape windup, or someone under attack.

| Event | What the player can do | Outcome |
| --- | --- | --- |
| **Loot goblin** | A goblin darts at Link and can steal once if it gets close enough to land the theft. Pursue it through the room and catch it before its visible smoke escape finishes. A hit can interrupt an eligible windup. | Catch it after a theft and receive **5× the amount actually stolen**, including the money recovered. If it escapes, lose the stolen amount. Catching it before it steals grants its ordinary encounter reward. |
| **Rescue under attack** | A friendly traveler is cornered by monsters. Draw the attackers away, protect the traveler, and clear the threat before they fall. | Rupees and XP if the traveler survives. A failed rescue resolves the event. Use event NPCs whose survival leaves the world route playable. |
| **Fight already underway** | Find another adventurer or guard trading blows with a pack. Join the fight and help them win, or move on. | If the NPC survives and the party helped defeat the threat, they share rupees and grant event XP. A fight that ends without the party's help awards no rescue payout. |
| **Cursed cache** | Choose to open a sealed side chest. Break its curse by winning a short ambush or leave the cache unopened. | One optional gear roll and event XP on a clear. Keep the cache away from true dungeon keys and progression pickups. |
| **Stranded delver** | Find a wounded explorer during a lull. Give them a healing item or, where the room supports it, escort them to shelter. | A small rupee and XP reward, with either route completing the same event. |
| **Wrong-era campsite** | Discover a traveler who recognizes someone in the party from another time. Follow their clue to a hidden cache inside the dungeon. | A small loot reward and a tailored companion exchange about the timeline. |

Start with the goblin, rescue, and underway fight. Keep other entries as candidates for more authored spaces. For first balance, let the goblin aim for **20 + 5 × New Game+ cycle** rupees, with cycle zero on the first campaign. Cap the actual theft at the available purse and about **1%** of it, with one rupee as the minimum if the purse is nonempty. Example with enough rupees gives a 20 theft and 100 payout on the first run, 25 and 125 in New Game+1, and 45 and 225 in New Game+5. Use wide arithmetic and show the actual wallet credit if the 999,999,999 cap cuts the payout short. With an empty purse the goblin can still be caught for its ordinary reward.

Record the theft, escape or capture, and any payout so they can resolve only once. A player who walks out after being robbed lets the goblin escape. The NPC rescue starts when the player can enter the encounter, with readable health and the option to leave. Preserve authored encounters, progression checks, and dungeon puzzles. Fit events to the existing room budget and give a named fight or major story encounter its own space where the two would interfere.

**Dungeon event test.** Force a goblin and each NPC encounter in an eligible Windows room. Check a successful theft and 5× capture payout, interruption during smoke, an escape, an empty purse, loading or leaving mid-event, and saving after the reward. Compare theft and payout in at least two cycle fixtures. In the NPC encounters, test success, failure, leaving, and victory without assistance. Confirm a reward cannot be claimed twice and the dungeon exit and puzzle state still work.

## Loot and reasons to revisit

Start with region-specific combat drops and a small merchant exchange that gives surplus gear or materials a use. A Forest encounter may yield an interrupt-focused accessory while a Fire encounter favors guard-break and resistance gear. Make different regions useful to different builds. Use fixed reward roles and configurable weights during balance testing.

- Roll individual copies of eligible combat gear from drops and quest rewards, including weapons and shields. Keep the item's original abilities, equipment identity, and quest function alongside its rolled bonuses and penalties. Use the FF12 plan's affix tiers in order, **Basic, Common, Uncommon, Magic, Rare, Legendary, Artifact**. Give the first milestone a small pool and use deterministic fixtures to exercise the rare outcomes.
- A negative affix grants a compensation roll one tier higher. If that roll is also negative, retain both drawbacks and finish with a positive affix one more tier up. Only choose paths that can finish on that base item. Artifact affixes are positive and use a restricted base-item allowlist. Exclude combinations with a trivial drawback and an outsized free benefit.
- Some quest rewards give one roll per story run or New Game+ cycle. Reveal the rolled item when the quest reward is granted. Save the instance and claim together using the run and reward identity, so a reload shows the same roll. A later cycle can roll a fresh copy. If the gear cap requires comparison, keep the reward pending while crediting any original quest or progression effect.
- Use a combat equipment pool with separate identity from Link's quest inventory. Keys, songs, traversal tools, story rewards, and standard quest drops keep their existing ownership and progression rules. Common item and magic effects should be legible enough that the player can predict a tactic before equipping it.

**Loot test.** Exercise both compensation paths, Artifact eligibility, original ability preservation, quest gear that still satisfies its progression checks, lock protection at shops, identical base items with different rolls, and a replacement interrupted by save/load. Claim a one-per-run quest reward, reload to check the saved roll, and earn that reward in the next cycle to verify a fresh roll opportunity. Compare fixture results across fresh launches of the local Windows build. Check that rewards are awarded once per eligible event and close the save/reload loop that could repeatedly reroll one drop.

### Shared inventory and the ten-copy cap

Give the player a searchable inventory grouped by base item. Show counts, individual rolls, equipped wearer, locks, and whether the base has a quest sale minimum. Expand a base group to compare copies side by side and filter by slot, eligible fighter, affix or tier, and equipped or locked status. Sort by base, recency, or affix tier. Use the same item details and compare view in Gear, pending loot, and stores so the player can find the same copy anywhere. Let a player lock an individual copy against sale and discard.

Cap each **affixable item base at ten owned copies** across the whole party, including equipped and locked copies and any unrolled copies of that affixable base. At ten, show the incoming roll next to the owned copies. The player can discard the incoming copy, or discard one unlocked and unequipped copy of that base to keep the incoming one. The count stays at ten after either choice. Let the player inspect each copy and see why a protected one is unavailable. A pending rolled reward keeps its exact roll through a reload. Save the claim and selected discard together. For a purchase, preview the replacement first and charge only when the player confirms a valid acquisition.

When a quest grants an item base, record that **base** as quest-acquired. The last owned copy of that base cannot be sold to an NPC. The player chooses which roll to keep and can sell the original quest roll after getting a better copy. Ordinary bases can be sold down to zero. A locked or equipped copy needs to be unlocked or unequipped before it can be sold. Shop previews show the quantity owned, the sale minimum, and how many copies will remain if the sale goes through. Treat ordinary progression items and the separate quest inventory under their existing rules.

**Inventory test.** Give the party ten rolls of one base, including a copy equipped by a reserve member and a locked copy. Exercise both incoming-item decisions and reload before and after confirmation. At a shop, sell a quest-acquired base from two copies to one, confirm that the last copy is protected, then sell an ordinary base down to zero. Repeat with the quest roll already replaced by a drop of the same base and the original quest state intact. Check that a canceled or failed purchase leaves both the wallet and owned copies intact.

### Who can equip what

Use the same **eight combat equipment slots** on every fighter's sheet, including Navi once her combat role is unlocked. Each slot accepts gear that fits the fighter. A body slot can hold armor, clothing, or a fairy mantle, and an off-hand slot can hold a shield, parrying tool, or casting focus depending on the fighter.

| Slot | What it holds |
| --- | --- |
| Main hand | The main weapon or casting implement, such as a sword, bow, hammer, shovel, or fairy focus. |
| Off hand | A shield, parrying tool, secondary implement, or focus. A two-handed weapon occupies both hand slots while equipped. |
| Head | Helmets, hoods, headbands, and circlets. |
| Body | Armor, robes, tunics, and protective mantles. |
| Hands | Gloves, gauntlets, and wrist wraps. |
| Feet | Boots, sandals, and other fitted movement gear. |
| Accessory 1 | A ring, pendant, guard charm, or other combat trinket. |
| Accessory 2 | A second item from the same accessory pool. |

The combat slots are separate from cosmetic outfits. A wearable model or visual swap is optional for a piece of combat gear. If an optional recruit has a nonhuman body, use fitted counterparts where appropriate and keep unavailable slots visible with a reason. Core joining equipment is available when someone joins, so an empty slot leaves the fighter playable.

Let a few signature items belong to one fighter. Let most ordinary gear be shared across overlapping groups. Choose eligible wearers per base item, using its combat role, fit, handling, and supported animations. A light counter shield can fit both Impa and Nabooru. A charm can cut across roles and fit a caster, an archer, and a right-in-the-middle defender. A few simple accessories can fit everyone. The goal is for a good drop to make the player consider two or three loadouts, including allies in reserve. Each rolled copy inherits the base item's eligibility. Its affixes determine which of those wearers will get the most out of it.

Link and Linkle have the broadest selection and can use most ordinary shared equipment, including shared light and heavy armor, bows, common melee weapons, shields, and accessories. Companion signatures and gear fitted to unusual bodies can remain specific to their owners. Expand equipment as its handling and animations are approved for the shared player rig.

| Example item | Eligible wearers |
| --- | --- |
| Thorn Guard · guard charm | Link/Linkle, Darunia, Nabooru, Biggoron |
| Quicksilver Wrap · movement accessory | Link/Linkle, Saria, Ruto, Impa, Sheik |
| Stillwater Band · magic and recovery accessory | Link/Linkle, Saria, Rauru, Ruto, Navi |
| Trailkeeper Shield · light counter shield | Link/Linkle, Impa, Nabooru |
| Echo Pendant · spell resistance accessory | Link/Linkle, Saria, Rauru, Impa, Nabooru, Navi |
| Forge Plate · heavy armor | Link/Linkle, Darunia, Nabooru, Biggoron |
| Spirit Mirror · personal companion shield | Nabooru |
| Forge Greatblade · personal two-handed sword | Biggoron |

#### Proposed equipment by fighter

The tables define a first fitting pass for the confirmed party, plus Malon and Dampé. Repeated names identify the same eligible base item and the same affix pool. Items marked **2H** occupy both hand slots. Each listed off-hand item remains an option when the fighter switches to a compatible one-handed implement. A companion's kit can supply signature moves with its joining implement. For Link, preserve normal item buttons, age restrictions, and dungeon tool checks alongside the combat loadout.

| Fighter | Main hand | Off hand | Head | Body |
| --- | --- | --- | --- | --- |
| Link/Linkle | Field Sword, Scout Blade, Scout Bow (2H), Guard Hammer, Scout Spear | Trailkeeper Shield, Kite Shield, Reed Buckler, Parry Knife, Prism Focus | Traveler Hood, Forge Helm, Spirit Circlet | Field Coat, Forge Plate, Ward Mantle |
| Rauru | Channeling Rod | Prism Focus, Star Lens | Spirit Circlet | Ward Mantle |
| Saria | Fairy Bow (2H), Scout Bow (2H), Scout Blade | Parry Knife | Traveler Hood | Field Coat |
| Darunia | Forge Hammer (2H), Guard Hammer | Kite Shield | Forge Helm | Forge Plate |
| Ruto | Water Tether, Scout Spear | Prism Focus, Reed Buckler | Spirit Circlet | Ward Mantle |
| Impa | Scout Blade, Field Sword | Trailkeeper Shield, Parry Knife | Traveler Hood | Field Coat, Ward Mantle |
| Nabooru | Dune Scimitar, Field Sword | Spirit Mirror, Trailkeeper Shield, Kite Shield | Forge Helm | Forge Plate |
| Navi | Fairy Focus | Star Lens | Spirit Circlet | Ward Mantle |
| Sheik | Needle Set, Scout Blade | Parry Knife, Smoke Kit | Traveler Hood | Field Coat |
| Biggoron | Forge Greatblade (2H), Guard Hammer | Kite Shield | Forge Helm | Forge Plate |
| Malon | Ranch Crook, Scout Spear | Reed Buckler | Traveler Hood | Field Coat |
| Dampé | Grave Spade | Grave Lantern, Reed Buckler | Spirit Circlet | Ward Mantle |

| Fighter | Hands | Feet | Accessory 1 or 2 |
| --- | --- | --- | --- |
| Link/Linkle | Leather Wraps, Focus Bands, Forge Gauntlets | Trail Boots, Surestep Greaves, Reed Sandals | Thorn Guard, Quicksilver Wrap, Stillwater Band, Echo Pendant, Ranch Bell, Iron Knot |
| Rauru | Focus Bands | Reed Sandals | Stillwater Band, Echo Pendant |
| Saria | Leather Wraps, Focus Bands | Trail Boots | Quicksilver Wrap, Stillwater Band, Echo Pendant, Ranch Bell |
| Darunia | Forge Gauntlets | Surestep Greaves | Thorn Guard, Iron Knot |
| Ruto | Focus Bands | Reed Sandals | Quicksilver Wrap, Stillwater Band |
| Impa | Leather Wraps | Trail Boots, Shadow Treads | Quicksilver Wrap, Echo Pendant |
| Nabooru | Forge Gauntlets | Surestep Greaves | Thorn Guard, Echo Pendant |
| Navi | Focus Bands | Fairy Anklets | Stillwater Band, Echo Pendant |
| Sheik | Leather Wraps | Trail Boots | Quicksilver Wrap, Iron Knot |
| Biggoron | Leather Wraps, Forge Gauntlets | Surestep Greaves | Thorn Guard |
| Malon | Leather Wraps | Trail Boots, Reed Sandals | Ranch Bell |
| Dampé | Focus Bands, Leather Wraps | Reed Sandals | Ranch Bell, Iron Knot |

Both accessory slots accept the same items. All listed fighters can use a **Field Bead** as an entry-level option. The opposite hero uses the same item eligibility as Link and Linkle in every slot, with a separate loadout and normal ownership checks. Fit matters across sets. Rauru and Navi can share a Star Lens, while Rauru shares Prism Focus with Ruto. Malon and Dampé share Reed Buckler, Leather Wraps, Reed Sandals, and Ranch Bell. Saria shares Scout Bow with Link, Scout Blade with Link, Impa, and Sheik, and several magic accessories with Rauru and Navi. The armors and shields thus give different overlapping groups even where two characters share a basic weapon.

In Gear, compare a copy against the selected fighter's loadout and filter by what they can use or see the shared inventory. On gear details, drop rewards, and vendor offers, show eligible recruited wearers before the player equips, claims, or buys. When a fighter cannot use the copy, show the incompatibility in context and keep the equip action disabled. Include recruited reserves in the wearer list. Unrecruited identities stay behind the same reveal as the party roster. Keep one wearer per item copy. A confirmed transfer between compatible fighters updates both loadouts together. Each recruit keeps a usable joining kit, including after a reset or if a saved loadout contains a copy they can no longer equip. Keep Link's story equipment and puzzle permissions governed by their existing rules.

**Eligibility test.** Pick up two copies of the same rolled base item and verify that their eligible wearers match while their affixes differ. Compare a shared item for two eligible fighters and an ineligible third, then transfer it and check that both sheets and combat modifiers update. Exercise a personal item, both accessory slots, two-handed and off-hand occupancy in both directions, a reserve fighter, a shop preview, and save/load. Verify that the preview never reveals an unrecruited name and the player always has a working joining kit after a reset.

### Rupees and vendor gear

Give Tesseract a shared party purse with a **999,999,999-rupee cap**. Fund optional gear purchases with ordinary pickups, quest rewards, proceeds from gear sales, and meaningful bonuses from harder encounters. Retain ordinary supplies and material trades so the player can decide what to spend. Keep high-end gear as a rupee sink and tune actual prices against playtest earnings. **New Game+ carries the full rupee balance forward** from the selected completed save. This lets the player save over several cycles and spend those savings when vendors roll desirable gear.

Use one authoritative balance for Tesseract pickups, awards, sales, and purchases. Shipwright's [legacy balance and accumulator](../soh/include/z64save.h) are signed 16-bit fields, and its [rupee HUD](../soh/src/code/z_parameter.c) uses wallet-tier digit counts. Audit the original shop and quest payment paths before routing them through the wider balance. Store the balance in a versioned save section, with a one-time fallback to the valid legacy balance for an older Tesseract save. Use sufficiently wide arithmetic for prices, additions, and intermediate calculations, clamp grants at the cap, and reject a purchase with insufficient funds. Display up to nine digits in the HUD and use grouped full amounts in shop prices and confirmations. Keep the original wallet-tier and price checks that Shipwright's randomizer uses for progression shops, including in its reachability solver. The wider purse funds Tesseract gear without making optional rolls progression requirements.

Selected vendors offer combat gear with visible affixes. Roll each eligible listing **once per playthrough**, using stable merchant and listing identities with the saved run seed, cycle, and rules version. Record the rolled item and price before presenting the offer. Return the same exact offer on a repeat visit, restock, save/load, or before and after another item is purchased. A later New Game+ cycle gets a fresh roll opportunity. Start with one copy for each featured rolled offer, then show it as sold for that run. Ordinary supplies can retain their existing restock behavior.

Show the rolled benefits and drawbacks, base price, affix premium, total, and available rupees before confirmation. Stronger rolls command higher premiums. Keep pricing stable for the run and make a successful purchase record the charge, item, and sold state together. If the player cancels or cannot afford or receive the item, let them return to the same offer with the same balance. Keep regional drops and quest rewards as other ways to build a party. Progression items and randomized shop checks keep their authored or seed-assigned prices and placement rules.

Give some NPC buyers preferences for specific bases or base families, and others preferences for particular affixes on the copy being sold. A Goron smith might pay extra for hammers and for guard-breaking affixes. A scholar might pay extra for spell resistance. A matching base premium and matching affix premium can both apply to one sale. Show the ordinary sale value, the buyer's exact premiums and what earned them, and the total rupees offered. Give the current buyer visible preferences so the player can decide whether a better price elsewhere is worth the trip. Apply the quest minimum, sale eligibility, and wallet credit together on confirmation.

**Economy test.** Award and spend rupees above 32,767 and at the cap through actual Windows gameplay. Confirm that a full wallet saturates, a nine-digit amount fits the HUD and shop, and save/load returns the exact balance. Test an expensive purchase, an insufficient balance, cancel and retry, inventory capacity, and a completed sale. Compare quotes for the same hammer with two buyers, then compare two hammers with different affixes at the same buyer. Check both premiums on the same sale and the exact payout after reload. Revisit before and after fast travel and restart, then use carried rupees on a fresh vendor roll in the next cycle. Check that the source save still holds its original balance. Verify that a shop progression check still agrees with the randomizer's wallet logic and that the original mode keeps its own wallet behavior.

## New Game+ and seeded exploration

Offer New Game+ from a separate save slot after the normal finale has marked a source file complete. Mark completion at a verified normal game event. Preserve the original ending and reload behavior. As soon as Link gains control and the roster can open safely, make every recruit earned by that source file available, with the player's saved tactics presets. Carry Navi's secret combat unlock if the source file earned it. Her usual presence and guidance are available from the start on every file. Copy the selected source's exact rupee balance into the new slot and show that amount in the setup preview. Each slot has its own purse after creation. The new run starts with fresh age, story flags, individual XP, inventory, consumables, and equipment rewards. Each fighter retains their permanent Rebirth points and recorded Rebirth count. Persist its cycle as the selected completed source file's cycle plus one. Creating multiple slots from that same source gives each slot the same next cycle. Earned permanent techniques work from the start, and level-only techniques follow their level requirements.

Use Shipwright's existing randomizer seed entry, progression pool, placement, and reachability checks. Add a preset and the smallest integration needed for the new game mode. Start with item placement under existing logic and authored dungeon layouts. Water Temple water levels, keys, traversal, and locks continue to form the puzzle, with the seed changing the path to the tools that open it. Optional loot and combat variants can give cleared rooms a second reason to visit.

Keep seeded combat rewards independent of progression placement. Use stable encounter or reward identities and an explicit seed and rules version for repeatable outcomes. The placement solver uses the same Link capabilities whether the carried roster is empty or full. Preserve the source save when creating, failing to create, or deleting the new file. Store enough seed metadata to reload the exact layout and expose the seed to the player.

**New Game+ test.** Complete a normal finale path on a disposable file and create a new seeded slot through the regular UI. Confirm the exact rupee balance in both setup and the new save, plus carried recruits, the learned tactics library and order presets, technique unlocks, and Navi's earned fourth-member combat unlock. Check that each carried fighter starts at level 1 with fresh XP, their own base stats plus Rebirth points, their Rebirth count, and their earned major upgrade active. Finish a New Game+ cycle and start the next one to verify that its saved difficulty factor increases by one and that it inherits the latest purse balance. Use both Navi appearances and verify the same upgraded effects. Verify the same placement and initial combat rewards across separate Windows runs using the same seed, settings, and rules version, and a different placement for a different seed. Exercise the solver on a fixed suite and play a critical progression segment with an empty roster and a full one. Include a Water Temple progression fixture and a reload partway through it.

## Staged implementation and acceptance

Apply the plan on the pinned upstream Shipwright 9.3.1 source, commit `f0599f96f8d442f26d0fa1c5cedafddacd56633f`. Stock release binaries and the supported USA N64 v1.2 dump are the runtime reference. A clean source build of the feature branch is its own verification step. Keep release ROMs, extracted game archives, and saves in local ignored data.

| Stage | Implementation scope | Acceptance evidence |
| --- | --- | --- |
| 0. Build and regression baseline | Verify the pinned source and submodules. Follow the Windows section of the local build guide, including `GenerateSohOtr`, and use the ignored NTSC-U v1.2 dump. Establish the opt-in integration boundary, a separate Windows build and test profile, and a way to exercise the actual game entry points. | Record compiler, platform, source commit, archive generation or compatibility, executable launch, and old-save checks. Run an ordinary control test in classic mode and the upstream randomizer from the source build. |
| 1. One playable fight | Link, Saria, one encounter room, ordered tactics, a direct command, hit feedback, and actor cleanup. Add Darunia and the second slot once the first pairing works. | Show the player issuing a command through the game, both allies making distinguishable decisions, successful room clear, and safe exit and re-entry. Repeat with an unavailable target, cutscene, pause, and an alternate render frame rate. |
| 2. Campaign party | Add Link and Linkle selection and the starter player outfits. Add persistent roster and tactics editing, the six sages, Navi's combat unlock, the Sheik and Biggoron quests and their tactics rewards, and the final counterpart encounter in the Temple of Time. Add contextual companion bubbles and direct Talk. | Verify matching gameplay for Link and Linkle, the vocal and outfit choices, every recruitment through its normal entry point, anonymous hints before reveal, persistence across reloading and age changes, an earned tactic in actual combat, Impa and Sheik together, Biggoron at both sizes, the counterpart eligibility and both identities, accurate party dialogue and safe interruption, and the classic route with no party present. |
| 3. Progression and combat rewards | Add individual XP, five-attribute stat sheets, base resistances and growth through level 100, Great Fairy Rebirth, monster scaling, level-only and permanent techniques through level 100, personal trials, and Navi's two menu appearances. Add individual Power Meters and manual Bursts, magic, affinity and consumable policies, fixed 2× or 3× encounters, rare named packs with companion reactions, regional drops, quest and vendor affixes, affix compensation, equipment eligibility, the shared inventory and ten-copy rule, NPC sale preferences, and the expanded rupee purse. | Play from encounter reward and level-up through a personal trial and use the upgraded action in a second fight. Verify the level-100 Rebirth transaction, persistent and relearned techniques, virtual level, story, active-party, and cycle scaling, fixed encounter counts and named pack rewards, each permanent upgrade, Navi's matching effects in both appearances, separate Power Meters and valid spending, shared gear eligibility, both cap choices, quest sale minimums, and key item progression. At a vendor, verify the nine-digit balance, price premiums in both directions, atomic payment and claim, and a stable stock roll after reload. |
| 4. Seeded New Game+ | Add completion handling, new-slot creation and the specified carryover, the randomizer preset, and a small set of compatible seeded encounter and reward variations. Add the first three optional dungeon events and authored reactions to unusual age, party, and story combinations, including meeting a companion's story counterpart. | Verify the complete finish-to-new-slot flow, solver evidence and Water Temple route, deterministic placement and loot, a fresh offer roll purchasable with carried rupees, empty Power Meters at cycle start, both saves surviving independently, the counterpart still opposite after a lead change, and accurate banter when a carried companion meets their story version. Play a dungeon event success and failure without affecting the route, and verify the goblin's cycle-scaled theft and fivefold payout. |
| 5. Release candidate | Add the approved older Link portrait to the title and opening sequence and test the release candidate locally on Windows. Fix demonstrated failures in saves, combat, routing, and Windows behavior. Keep original-mode play and the normal upstream randomizer available. | Run the opening check and an integrated combat-to-loot loop, reload, complete the finale transition, and start and progress a seeded run. Separate results from actual runtime runs and targeted progression fixtures. Record any Windows gameplay behavior still unverified. |

A stage can use disposable save snapshots to reach late scenes efficiently. Exercise the actual gameplay or menu transition under test after loading a snapshot. Keep these snapshots and test assets local. Any stage that needs an engine limitation decision stays marked as blocked while other ready work continues.

Integrate stage 3 in three slices. First establish individual progression, Rebirth, techniques, and Power Meters. Then exercise scaling, density, and rare packs through a real encounter. Finally integrate drops, gear, shared inventory, and the wider economy through quest rewards and shops. In stage 4, prove the finale, new-slot carryover, and seeded route first, then exercise dungeon events and the unusual companion encounters. Use the relevant section checks at each slice and the stage table for the final acceptance of each stage.

### Existing code and areas to audit

- Follow [Shipwright's build instructions](BUILDING.md) and [code modding guide](MODDING.md). Integrate through the existing enhancement, save, and randomizer paths where those paths fit.
- Inspect [GameInteractor's hook table](../soh/soh/Enhancements/game-interactor/GameInteractor_HookTable.h) for load, scene, frame, actor, and dialogue hooks. Read the actual call sites and lifetimes before choosing a hook. Bind party actors to the current scene and invalidate targeting when actors unload.
- Check [the save manager](../soh/soh/SaveManager.h) for a compatible named, versioned data section. Test loading older files with defaults and preserve unknown data across failure paths. Validate old-mode loading with the overhaul disabled.
- Reuse [the randomizer menu](../soh/soh/SohGui/SohMenuRandomizer.cpp) and [seed context](../soh/soh/Enhancements/randomizer/SeedContext.h). Identify the correct generation and save boundaries before binding carryover or custom seed metadata. Keep seed logic and scene effects testable independently.

### Evidence and finish conditions

Use a few focused pure-rule tests for tactics, reward rolls, save transitions, and seed behavior, then run the actual executable for gameplay and UI. Reuse the repo's checks and available local game test tools first. Reproduce failures with a named stage, save state, seed or fixture, expected behavior, and actual result. Keep build, launch, and gameplay evidence distinct. The source checkout, generated build, test profiles, and normal user install have distinct locations.

The finite finish is a playable opt-in Windows release candidate that passes stages 0–5 and the applicable feature checks above. Verify both player appearances, the confirmed roster, the gameplay and economy loop, the normal finale and seeded New Game+ flow, and the approved opening presentation on the CLI host. Keep the latest stage status and evidence in this file. Record the executable and test profile locations, commit, and any material gaps. Mark a feature verified after its required Windows runtime check passes. Ready source changes may continue while a required local runtime check is blocked.

### Later expansion

**Companion outfits and accessories.** Add a cosmetic wardrobe after the initial release. Buy some appearances with rupees, earn others in personal quests, and award a few for reaching a character level or completing a Rebirth milestone. For example, Saria could earn a travel cloak from a forest quest, Darunia could buy a forge sash, and a Rebirth could award a character-specific keepsake. Show unlock requirements for discovered looks and preview them on the companion. Save unlocked looks and equipped choices through Rebirth and New Game+. A level milestone awards lasting ownership. Outfits and visual accessories have their own slots, with combat stats and affixes still coming from gear. Fit the appearances to each companion's field model and leave story versions in their authored outfit unless a scene explicitly calls for a change.

FF12's deeper living economy and offline adventurer society fit as later layers. An initial expansion could add one returning quest giver, one local roaming NPC party that can receive assistance, and an optional branch reached through a known dungeon. Make supplies and fights change over time and keep these characters and their dialogue local. Consider fuller adventurer schedules, fictional contacts, and connected new routes after this mode's party persistence, encounter placement, and progression contracts are proven.

## UI mockups

Use the [UI mockup packet](tesseract-ui-mockups.pdf) to review the new screens and their states before implementing the menus. The sample characters, stat values, affix rolls, and XP amounts illustrate the layout. Use the existing roster, Talk, gear, and tactics layouts for the opposite hero. The initial release and feature checks in this plan determine what to implement from the packet.

## Execution checkpoint

### Resume rule

Astra is the coordinator and one `gpt-6.2-sol` worker at `xhigh` owns implementation. Use the existing codex-lb route and the [starter prompt's launch settings](tesseract-cli-prompt.md#cli-launch-settings). Reconcile any worker left by the interrupted session, then dispatch one worker for the next unfinished slice and record its ID and requested model and effort. If the CLI cannot start that worker with both settings, preserve the working tree, record the blocker, and stop. Astra reviews and integrates worker changes, runs shared Windows tests, and makes the verified local milestone commits.

The CLI host's TOML was checked with `codex-lb`, `gpt-6.2-astra` at `xhigh` for the coordinator, and a one-thread worker limit with Sol at `xhigh` as the default. Record the actual worker dispatch when the session resumes.

This Markdown section is the living record for the CLI run. Update it at meaningful transitions and before pausing or handing off. Record settled decisions, the current owner and milestone, the tested source state, what actually passed, any open blocker, and the next runnable check. Reread it before resuming.

After each stage or independently verified slice passes its required Windows checks, update this checkpoint with the evidence and commit the relevant changes and checkpoint together on the local feature branch. A verified baseline can land as a checkpoint-only commit. The coordinator records the resulting commit ID in the next update or final report.

| Stage | Status | Owner and evidence |
| --- | --- | --- |
| 0. Build and regression baseline | Passed on native Windows | Release x64 build, Classic, upstream Randomizer, base-v2 compatibility and per-file Tesseract opt-in exercised through the actual game. See the evidence below. |
| 1. One playable fight | Passed on native Windows | Link, Saria and Darunia cleared the lower Forest Temple Stalfos encounter at both 20 and 60 FPS settings. Verified direct commands, line-of-sight cancellation and reacquisition, shield break and follow-up, pause, shutter cutscene, small-key chest, exit and re-entry. |
| 2. Campaign party | Pending | Depends on stage 1 combat and actor lifecycle. |
| 3. Progression and combat rewards | Pending | Can develop focused XP, ability, and loot rules alongside stable party interfaces after stage 1. |
| 4. Seeded New Game+ | Pending | Depends on recruitment persistence, combat rewards, and an audited seed flow. |
| 5. Release candidate | Pending | Depends on stages 0 through 4. |

### Stage 0 on the Windows CLI host · 2026-11-29

- **Source and ownership.** The coordinator created local branch `feature/tesseract-windows` in `Z:\oot` at Shipwright 9.3.1, `f0599f96f8d442f26d0fa1c5cedafddacd56633f`. Recursive Git inspection matched the pinned libultraship revision `da6daf1a50a5e46d6641408d52227e31e85e46df` and Torch revision `2ab12fe9660aec04e02ee89fe81baed304a1a1d6`. The planning documents, artwork and existing ignore edits were present on arrival. Current thread metadata reported provider `codex-lb`, model `gpt-6.2-astra`, effort `xhigh`. The starter recommends `high`. This run used its existing session settings.
- **Native toolchain and assets.** CMake 4.3.2 ran from the standard installation. The Visual Studio 2022 x64 generator selected SDK 10.0.26100.0 and MSVC 19.44.35226.0 from the v143 toolset. C and C++ ABI checks passed. The ignored 32 MiB `roms/oot-ntsc-u-1.2.z64` matched the project's NTSC 1.2 (US) entry in `docs/supportedHashes.json`.
- **Build attempt.** The coordinator configured `%TEMP%\tesseract-rc-931\build` with VS 2022, v143 and x64, with Git transports limited to local files and CMake fetches disconnected. Shipwright's Windows bootstrap called `git clone` for vcpkg and stopped at `CMake/automate-vcpkg.cmake` with `transport 'https' not allowed`. Of the 15 required vcpkg package names, the 14 local package archives contained only zlib, opus and nlohmann-json. The build has no generated solution or playable executable. `GenerateSohOtr` and `ExtractAssets` await successful configuration.
- **Opt-in implementation.** The file-select and save workers implemented an explicit Tesseract choice when the original game archive is available. The campaign uses normal quest rules with a separate version-1 JSON section. File select identifies the occupied campaign slot, including through speech. The coordinator reviewed the creation, save, reload, copy, legacy-conversion and speech paths. The source changes are in the working tree.
- **Focused native verification.** MSVC syntax-checked the complete `z_file_choose.c` and `z_sram.c` translation units. A disposable x64 fixture linked the production `Sram_InitSave` and called it with Tesseract, Classic, upstream Randomizer, Master Quest and both Speedrun choices. Only Tesseract set the campaign flag at save dispatch. All six retained their expected underlying quest IDs and reached the save wait. The fixture substituted file initialization, storage and seed callbacks.
- **Legacy slot regression.** A second MSVC fixture compiled the checkout's `StartupCheckAndInitMeta` and mode reader in isolation, with game services substituted. It read disposable JSON files from disk. The original metadata path hid a Classic slot without `sohStats` and one using the original `magicAcquired` and `doubleMagic` fields. The coordinator corrected the metadata defaults using the original base-v1 schema. On rerun all five fixtures passed, including current Classic, Tesseract v1 and an unknown future section. Only v1 enabled the campaign, the legacy magic flags were retained, and parsing preserved each file's JSON. The full executable still needs to open, play, save, copy and reload these slots. A future section stays opaque and the current build identifies its slot by the underlying quest.
- **Dependency decision and result.** The user selected **Include** for the existing build's declared downloads. With FetchContent enabled and the vcpkg checkout, downloads and package cache under `%TEMP%\tesseract-rc-931`, all 21 packages installed. CMake generated the x64 solution and the `GenerateSohOtr`, `ExtractAssets` and `soh` projects. The generated game project targets `Z:\oot\x64\Release\soh.exe`. The coordinator created `%LOCALAPPDATA%\Tesseract-rc-931\stage0` for disposable gameplay and started the Release `GenerateSohOtr` build.
- **Verified asset milestone.** Release `GenerateSohOtr` produced `soh.o2r`. The first `ExtractAssets` build failed with MSVC C2664 because the CLI passed a path to the extractor's ROM-byte API. The CLI now reads a supported-size ROM, uses the game's byte-order converter, and passes the bytes to Torch. The game and CLI share MQ debug padding normalization. On rerun the target compiled, identified the supplied NTSC-U 1.2 dump, and produced `oot.o2r` in the build's `soh` directory. Full ZIP integrity checks passed for both outputs. `soh.o2r` has 1,056 entries and 4,447,688 bytes. `oot.o2r` has 39,057 entries and 33,914,022 bytes, including the Saria skeleton and Forest Temple room 6 resources. Other ROM variants have no gameplay evidence in this run.
- **Native game build and launch.** All 1,178 game translation units compiled and the Release target linked at `Z:\oot\x64\Release\soh.exe` (27,124,736 bytes). The first executable launch in the disposable profile stopped on “Extractor assets not found.” Staging the build-generated `assets` directory allowed startup. The complete profile contains 20,353 extraction YAMLs, the game executable, both archives and the controller database. Launch `%LOCALAPPDATA%\Tesseract-rc-931\stage0\soh.exe` with its own folder as the working directory. The DirectX 11 window rendered the animated opening, original title and file selector at 640 × 480. This is the upstream opening. The Tesseract presentation is scheduled for Stage 5.
- **Classic and legacy controls.** With Link as the default name and the intro skip enabled in the disposable configuration, created File 1 as Classic, walked out of Link’s House into Kokiri Forest, saved via the pause menu and saw “Game saved.” Its JSON recorded scene 85, base v4 and no campaign section. A cold launch reopened it at Link’s House. A synthetic base-v2 copy in File 2 omitted `sohStats`, used the three older magic/defense keys and held 17 rupees. Opened the file, moved, and saved from the pause menu. It upgraded to base v4 with all three modern flags set to 1. Another cold launch showed 17 rupees and double defense. Captures include `classic-saved.png`, `classic-reopened.png` and `legacy-reopened.png` in the profile.
- **Upstream Randomizer.** Selected Randomizer on an empty slot, generated seed `3459885881` using its ordinary file menu, dismissed the presets prompt, created the named file and saw the RAND label. Played and moved in Link’s House, saved via pause, then cold-launched and moved again. The slot retained file type 1, its randomizer section, scene 52 and no Tesseract section. The profile contains the generated spoiler `Randomizer/34-26-49-50-71.json` and `randomizer-saved.png`.
- **Campaign isolation.** Explicitly selected Ocarina of Tesseract, created a TESS file, moved and saved in Link’s House. The file used the normal quest with `tesseract.version=1` and `data.enabled=true`. After a cold launch, the ordinary Copy command created an identical File 2. Opened the copy, moved and saved. After an in-process Ctrl+R reset, created a fresh Classic File 3 and saved it. Both campaign labels remained visible and File 3 had no campaign section or label. Captures include `tesseract-select.png`, `tesseract-copied.png` and `fresh-classic-created.png`.
- **Next runnable check.** Implement the Link and Saria pilot for the lower fight in original Forest Temple room 6. Use the room-4 shutter and the disposable opt-in slot to exercise targeting, arrow hits, native room clear and exit/re-entry before adding the second companion.

### Stage 1 on the Windows CLI host

- **Baseline and fixture.** Stage 0 passed at `c00685650`. Opened disposable Tesseract File 1 as adult Link with a Master Sword, Hylian Shield and 20 hearts. The existing Warp Points menu took him to the room-4 side of the lower shutter (entrance 361, X=119, Y=469, Z=−2978, yaw −32768). Used Open and walked into room 6. Both authored Stalfos appeared. The untouched encounter is shown in `fixture-baseline.png` in the disposable profile.
- **Additional compatibility check.** A disposable Classic slot carrying an unrecognized version-2 Tesseract object loaded and saved through the pause menu. Comparison after saving retained the full opaque object, including its test array.
- **Saria in the Windows game.** Tested the local Release executable built from `c00685650` plus the pilot actor, dedicated arrow, collision filter and player input changes. The disposable profile contains captures of Focus on each Stalfos, enemy health changing, Regroup, returning to Auto, and “No clear target.” The room cleared, the native chest awarded a Small Key, the pause screen confirmed a save, and Link exited and re-entered. See `saria-focus.png`, `saria-second-target.png`, `saria-hit.png`, `saria-regroup.png`, `saria-auto.png`, `saria-key.png`, `saria-clear-saved.png`, `saria-exit.png` and `saria-reentry.png` in the Stage 0 profile.
- **60 FPS fixture.** The disposable profile has interpolation set to 60 with refresh-rate matching off. File 1 is the adult 20-heart Tesseract file with the lower encounter and chest reset for replay. With debug mode disabled, File 1 opened at the Forest Temple. From the Dev Tools warp point in room 4, used Open and walked through the shutter. The barred-door cutscene gave way to normal combat with both Stalfos, and Start opened the normal pause screen during the fight. Captures include `saria-60-entry.png` and `saria-60-pause.png`. The 60 setting is a render target, not a measured frame rate.
- **Pilot handoff before the one-worker resume.** The coordinator owned the line-of-sight check, alternate-rate replay, shared builds and gameplay verification. The combat worker owned Darunia in the two-ally pilot. Campaign UI, save and appearance changes were underway.
- **Resumed Stage 1 with one implementation worker.** Reconciled the prior workers and preserved their staged and unstaged work. The coordinator is `gpt-6.2-astra` at `xhigh` on `codex-lb`. Dispatched `/root/sol_pilot`, worker ID `01a22a3d-474b-72a1-8af2-e0cf324b6888`, with explicit `model=gpt-6.2-sol`, `reasoning_effort=xhigh`, and `fork_turns=none`. Worker turn metadata confirmed the model, effort and provider. Sol owns Saria's line-of-sight cancellation review and any corresponding fix. Astra owns the Windows obstruction and clear-shot checks in the lower Forest Temple room. The isolated two-ally Release executable at `%TEMP%\tesseract-rc-931\pilot-release\soh.exe` (27,145,728 bytes) finished linking and was staged in the disposable Stage 0 profile. The previous single-ally replay at the 60 FPS setting reached the small-key chest (`saria-60-room-clear.png`). The fixed-size HUD and Darunia still await this build's gameplay checks.

- **Obstructed shot and positive control.** In the staged two-ally executable, File 1 at the 60 FPS setting, used the native Frame Advance and Actor Viewer controls. At simulation frame 686 Saria was aiming at a live lower Stalfos with seven ticks remaining. Moved only Saria from (155.6, 467, −3221.6) to the room-4 side of the shutter (100, 467, −2960). Both enemies were still within her 450-unit range. On frame 687 her target cleared, windup and cooldown were zero, and the arrow count stayed at one. Restored her to (155, 467, −3222). On frame 688 she reacquired the same Stalfos with eight ticks left. On frame 696 her cooldown became 28 and the arrow actor count rose from one to two. Values were read from the running disposable game using the matching pilot PDB. Captures include `pilot-los-windup.png`, `pilot-los-blocked-fixture.png`, `pilot-los-cancelled.png` and `pilot-los-restored-shot.png`.
- **Two-ally fight.** Returned to continuous simulation for hit tests. At the 60 FPS setting, Darunia broke a Stalfos guard on frame 858. Saria chose that same enemy for Cover shot on frame 869, and its native health fell from 10 to 8 on frame 877 while Link held his shield. Both enemies died. Focus after clearance gave “No clear target.” Both feedback lines disappeared on pause. The ordinary shutter removed both allies, and opening it from the room-4 fixture re-created both in the cleared arena with no enemies or arrows. The chest awarded one Small Key. The fixed HUD displayed both Regroup labels at the shutter. Captures include `pilot-two-regroup.png`, `pilot-two-action-869.png`, `pilot-two-exit.png`, `pilot-two-reentry.png` and `pilot-two-key.png`.
- **Independent rate replay.** Cold launched the same pilot at the 20 FPS render setting against both fresh lower Stalfos. During the barred-door cutscene both ally pointers were absent. After Link gained control, Regroup applied to both. Pause suppressed their feedback and a Focus command during pause left Regroup selected. After unpausing, the repeated Regroup command restored Auto. At frame 543 Darunia opened a guard, and at frame 558 Saria aimed at that enemy with Cover shot. Both enemies were gone on frame 910. Captures include `pilot-20-cutscene.png`, `pilot-20-pause.png`, `pilot-20-auto.png`, `pilot-20-558.png` and `pilot-20-fight.png`. These comparisons use configured render targets.
- **Milestone and next action.** The eight staged source files matched the isolated pilot build inputs byte-for-byte. The Sol worker completed its line-of-sight review without edits. Stage 2 starts with the current campaign build and the new-file character and outfit selection, then earned party placement and persistence. Later uncommitted source has separate acceptance checks. The worker identified a separate campaign-only shield-contact attribution issue for the next implementation pass.
