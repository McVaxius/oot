# Tesseract Milestone 3 · Models and movement

**Ready for the first review.** Watch [00a · All 45 representatives in 1:52](tesseract-milestone3/00a-Start-here.mp4) and [00b · 19 gameplay examples in 2:01](tesseract-milestone3/00b-Gameplay.mp4). Download the MP4s if the browser shows a file page. Both reels are silent. The numbers in the corner identify the longer studies below.

[All media](tesseract-milestone3/) · [Hero motions](tesseract-milestone3/01%20-%20Heroes/) · [Cast motions](tesseract-milestone3/02-45%20-%20Cast/) · [Before stills](tesseract-milestone3/Stills/) · [Group decisions](#one-review-for-the-whole-cast) · [Work order](#nine-stages)

## One review for the whole cast

The direction is **N64 proportions, more expressive faces, clearer silhouettes, better joints and readable motion**. Watch first at normal speed. A weapon should feel as heavy as it looks. A quick hand snap can still sell a powerful teleport if the hand rises and the body sets before release. Use the existing action window. Keep the moment of impact, attack speed, recovery and player input timing intact.

**The decision still needed** is which qualities to keep or change in each family. A single reply can cover the whole cast. Identify the group number and the motion label where a specific moment matters. An overall direction with named adjustments is enough. Start with these three decisions.

| Look at | Decide once | Carry through |
| --- | --- | --- |
| **01** · Linkle, adult and child | Face shape and expression, hood volume, shoulder seam, closed hands and sword grip | Both leads, both ages, all outfits and the opposite hero |
| **02** · Rolling Goron | How the body plants, stops and carries its weight into motion | Shared Goron sizes, with their individual equipment and roll transitions |
| **03** · Darunia | How far the shoulders turn and the hammer travels before and after impact | The first production attack, then the weight standard for other heavy weapons |

| Historical before · original Linkle | Released body · Forest Linkle |
| --- | --- |
| [![Original Linkle runtime reference](tesseract-linkle-runtime-reference.png)](tesseract-linkle-runtime-reference.png) | [![Adult and child Linkle in the movement study](tesseract-milestone3/Stills/01a-Linkle-Movement-1.png)](tesseract-milestone3/Stills/01a-Linkle-Movement-1.png) |

The historical screenshot stays unchanged. Use [v0.0.0.2](https://github.com/McVaxius/oot/releases/tag/v0.0.0.2) as the working baseline. [Adult field view](tesseract-stage6/forest-linkle/adult-full-body.webp) · [Forge swing in play](tesseract-stage6/canopy-and-hammers/darunia-forge.webp).

**Review status — pending.** Record the single consolidated decision here before changing visuals. An approved direction covers everyone in the group. Complete the remaining work independently. Keep the released version for any exception that needs another artistic decision and carry that case to Milestone 4. Functional defects still belong to this milestone.

## How to read the footage

- **01a–01k** show 573 player motion resources on adult and child Forest Linkle side by side. These include movement, melee, targeting, tools, swimming, riding, story actions and miscellaneous poses.
- **02–45** show 424 motion entries from 420 distinct resources. The studies reuse some clips on related bodies. Each reel shows the individual motions from its selected banks, including static poses, scripted actions and some unused clips. The counter identifies the action and source frame. Short movements get a labeled half-speed replay. Each motion ends with a brief hold.
- **00b** uses field recordings from Milestones 1 and 2. Use it for weapons, contact, equipment, effects and the normal gameplay camera. The numbered studies use offline skeleton playback with separate framing, neutral faces and some missing props. They cannot show all gameplay layers such as Saria’s bow, Darunia’s hammer, Epona’s kick, a Goron roll or Navi’s glow. A clip’s source speed can also differ from its speed in play.
- **Stills** contains one frame decoded from each full study and one from the gameplay reel. Keep the folders and numbers stable for matched after shots. The overview is a selection from the studies.

## Families and coverage

The first number in a row is the primary review example. Other numbers show related bodies whose joints, attachments or pose constraints differ. Reuse actual animation data only when the joint order, bind pose and scale agree. Carry the approved visual direction to other rigs through an individual fit.

| Family and examples | Companion coverage | What to watch |
| --- | --- | --- |
| [01](tesseract-milestone3/01%20-%20Heroes/) · Heroes | opposite hero | Link and Linkle in both ages, hands, sword and hood |
| [02](tesseract-milestone3/02-45%20-%20Cast/02-Gorons.mp4) · Gorons | Rolling Goron, Biggoron, Darunia’s son, Medigoron | Stance across sizes, feet, round silhouette and gear |
| [03](tesseract-milestone3/02-45%20-%20Cast/03-Darunia.mp4) · Heavy swing | Darunia | Hammer arc, supporting wrist and recovery |
| [04](tesseract-milestone3/02-45%20-%20Cast/04-Zora.mp4) · [28](tesseract-milestone3/02-45%20-%20Cast/28-Sages.mp4) · Zora | Zora shopkeeper, Zora diving instructor, Zora Domain courier, Ruto | Dry stride, fin clearance, spear, swimming and casting |
| [05](tesseract-milestone3/02-45%20-%20Cast/05-King-Zora.mp4) · [12](tesseract-milestone3/02-45%20-%20Cast/12-Ranch.mp4) · [35](tesseract-milestone3/02-45%20-%20Cast/35-Seated.mp4) · [43](tesseract-milestone3/02-45%20-%20Cast/43-Seated-vendor.mp4) · Broad and seated bodies | King Zora, Talon, Granny | Footing, seated turns and support gestures |
| [06](tesseract-milestone3/02-45%20-%20Cast/06-Gerudo.mp4) · [30](tesseract-milestone3/02-45%20-%20Cast/30-Guards-Gerudo.mp4) · Gerudo | Horseback archery attendant, Training Ground attendant, Gerudo fortress guard | Separate guard, archery and weapon clearances |
| [07](tesseract-milestone3/02-45%20-%20Cast/07-Kokiri.mp4) · [08](tesseract-milestone3/02-45%20-%20Cast/08-Saria.mp4) · [09](tesseract-milestone3/02-45%20-%20Cast/09-Mido.mp4) · [20](tesseract-milestone3/02-45%20-%20Cast/20-Masked.mp4) · Small bipeds | Fado, Know-It-All Brother, Saria, Mido, Skull Kid, Freed Skulltula family member | Short steps, expression, bow and instrument |
| [10](tesseract-milestone3/02-45%20-%20Cast/10-Carpenters.mp4) · [44](tesseract-milestone3/02-45%20-%20Cast/44-Foreman.mp4) · Carpenters | Rescued carpenter, Carpenter Boss | Shoulder swing, individual torso and tool fits |
| [11](tesseract-milestone3/02-45%20-%20Cast/11-Townsfolk.mp4) · [37](tesseract-milestone3/02-45%20-%20Cast/37-Market.mp4) · [33](tesseract-milestone3/02-45%20-%20Cast/33-Runners.mp4) · [41](tesseract-milestone3/02-45%20-%20Cast/41-Ingo.mp4) · Village and ranch | Cucco Lady, Ingo | Shared townsfolk gestures, travel and running |
| [13](tesseract-milestone3/02-45%20-%20Cast/13-Long-skirts.mp4) · [27](tesseract-milestone3/02-45%20-%20Cast/27-Court.mp4) · Long skirts and court | Malon | Malon and Zelda across ages, hems and stage gestures |
| [14](tesseract-milestone3/02-45%20-%20Cast/14-Merchants.mp4) · [42](tesseract-milestone3/02-45%20-%20Cast/42-Poe-seller.mp4) · [45](tesseract-milestone3/02-45%20-%20Cast/45-Fishing.mp4) · Merchants and proprietors | Happy Mask Salesman, Poe Collector, Fishing pond owner | Masks, props, posture behind counters |
| [15](tesseract-milestone3/02-45%20-%20Cast/15-Guards.mp4) · [17](tesseract-milestone3/02-45%20-%20Cast/17-Heavy-fighters.mp4) · Guards and armored fighters | Hyrule Guard, Stalfos challenger | Shield block, reach, feet and recoil |
| [16](tesseract-milestone3/02-45%20-%20Cast/16-Agile-fighters.mp4) · [39](tesseract-milestone3/02-45%20-%20Cast/39-Impa.mp4) · [40](tesseract-milestone3/02-45%20-%20Cast/40-Nabooru.mp4) · Agile fighters | Sheik, Impa, Nabooru | Throw, evasion, cast and landing |
| [18](tesseract-milestone3/02-45%20-%20Cast/18-Planted.mp4) · [19](tesseract-milestone3/02-45%20-%20Cast/19-Scrubs.mp4) · Planted or burrowing | Pierre, Business Scrub | Settle, anchor and release |
| [21](tesseract-milestone3/02-45%20-%20Cast/21-Horses.mp4) · [38](tesseract-milestone3/02-45%20-%20Cast/38-Riding.mp4) · [22](tesseract-milestone3/02-45%20-%20Cast/22-Dogs.mp4) · Four-legged travel | Epona, Richard | Hooves, mounted and young poses, dog cadence |
| [23](tesseract-milestone3/02-45%20-%20Cast/23-Owl.mp4) · [24](tesseract-milestone3/02-45%20-%20Cast/24-Birds.mp4) · Birds | Kaepora Gaebora | Bank, perch, takeoff and visible attachments |
| [25](tesseract-milestone3/02-45%20-%20Cast/25-Hover.mp4) · [36](tesseract-milestone3/02-45%20-%20Cast/36-Fairy-wings.mp4) · [26](tesseract-milestone3/02-45%20-%20Cast/26-Magic.mp4) · Floating and fairy forms | Wandering Poe, Navi | Hover height, both Navi forms, glow and fade |
| [29](tesseract-milestone3/02-45%20-%20Cast/29-Elders.mp4) · [31](tesseract-milestone3/02-45%20-%20Cast/31-Workers.mp4) · [32](tesseract-milestone3/02-45%20-%20Cast/32-Instruments.mp4) · [34](tesseract-milestone3/02-45%20-%20Cast/34-Bottles.mp4) · Sages, workers and specialists | Rauru, Dampé, Guru-Guru, Lakeside scientist | Weight transfer while casting, digging or handling props |

All 46 companions and both playable leads are covered. The direction extends to original story, town, shop, ranch, dungeon and cutscene appearances, including characters who never join the party. During integration, match each remaining variant by skeleton and body shape. Keep character-specific expressions, role, staging, native scale and story cues. A group reference is a style decision, and does not imply every actor was filmed separately.

## Nine stages

| Stage | Work and completion criteria |
| --- | --- |
| 1 · Baseline | **Prepared.** Keep the historical screenshot, 56 before stills, 55 full studies, two overview reels and the family map together. Identify the source of each comparison. |
| 2 · Creative review | **Pending.** Record one consolidated verdict for the families above. Freeze the direction for production. |
| 3 · Models and rigs | Fit faces, silhouettes, joint seams and grips. Compare both ages, the original actors and the party versions. Verify near and distant rendering. |
| 4 · Walk and run | Separate walking, running, starting, stopping, turning and catching up. Watch foot placement on flat ground and slopes, then check swimming, rolling, hovering and riding where relevant. |
| 5 · Idle and combat stance | Compare relaxed idle with drawn weapon, battle-ready, guard and recovery poses. Make entry and exit clear without changing target selection. |
| 6 · Attacks and gestures | Finish Darunia’s Forge swing first. Match windup, release, contact and recovery to real combat. Apply the approved weight standard to melee, ranged, magical, support and movement actions. |
| 7 · Transitions and equipment | Fit drawn and stowed weapons, shields, clothing, accessories and alternate forms through turns, actions, age changes, mounts and cutscenes. Preserve collision and equipment rules. |
| 8 · Group integration | Apply each direction across the family. Check companions, both hero identities, ordinary story scenes and shared models outside the campaign. Recheck saves, party changes, tactics and affected gameplay on Windows and Linux. |
| 9 · Evidence and handoff | Store matched after screenshots and silent clips in this repository with the same numbers, view, scale, action and speed. Pair them with the before links here. Record regressions, remaining limitations and any Milestone 4 exceptions. Release publication is a separate decision. |

## Party controls on the development branch

The released videos show the controls used when recorded. In development, allies evaluate **Tactics** from top to bottom on their own. Each fighter has six ordered rules. A Burst is a selectable action with three limits. **Any enemy** allows every eligible target, **Named+** includes the named lead and bosses, and **Boss only** requires an eligible boss. Ordinary pack members do not inherit the lead’s status. A full meter, a valid target and the ability to start the action are required. An unavailable Burst leaves the meter intact and lets lower rules run.

New campaigns put a Named+ Burst first. Existing saved rows and presets keep their order. To add it to an earlier file, open Party from Quest Status in a safe area, edit Tactics and put the Burst above the routine attack. Pick the nearest eligible enemy for independent targeting, or the leader’s target to follow lock-on. Link and Linkle remain player-controlled. A normal sword spin near a locked enemy can use full Power for Hero’s Sweep. Practice uses ordinary targeting and the training objective. Ship’s optional D-Pad Equips remain available.

Verify autonomous actions in play before crediting combat coverage. Watch a normal encounter, a named pack with ordinary companions and a boss. Check no-lock choices, leader-target rules, Power spent once, blocked actions and save/reload. The old Focus, Regroup and manual Burst footage remains visual evidence only.

## Technical scope and Milestone 4

[Milestone 2 results](tesseract-plan-2.md#windows-and-linux-verification-so-far) cover recruitment, progression, gear, markets, jobs, optional events, save rules, clear history and New Game+. The six branches use existing dungeon spaces. Regional parties move between scheduled encounters as visits and outcomes advance. Verification sampled important paths and did not cover every possible combination.

Carry forward the [remaining observations](../TESSERACT-ETA.md) when relevant. These include Pierre’s redirect, Rauru’s first contact on resume, simultaneous potion windups, Fado’s route, owl attachment visibility, audible speech, the earlier bow stall and Shared Torch claim 88. Hardware controller testing is deferred.

**Milestone 4 is reserved for exceptions.** A model that cannot take its group’s direction without a new creative decision keeps its working presentation. Record the actor, visual issue and evidence here for later review. No additional human review round is scheduled inside Milestone 3.
