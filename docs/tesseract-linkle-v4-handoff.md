# Linkle v4 Windows handoff

## December 26, 2026 · Forest art pass closed

The user called both ages ready enough for now. Keep the child as reviewed and the adult with the revised face, hood, thighs and shoulders. **Leave modeling and voice work parked unless the user reopens them.** The [v4 age concept](tesseract-linkle-age-concept-v4.png) remains the sole design reference. The additional angles are projections of the model. Resume the current gameplay checkpoint. Full [Stage 6 acceptance](tesseract-plan.md#stage-6-presentation-and-weapon-handling) remains open.

### Current files

The Windows review root is `D:\temp\linkle-blender-1226`, visible to the CLI as `Z:\linkle-blender-1226`. Use the **adult-turnaround** subdirectory for both ages. The child files there match the reviewed child. The parent and `adult-depth` contain earlier adult attempts.

| Item | Location relative to the review root |
| --- | --- |
| Sealed handoff | `Linkle-Forest-2026-12-26.zip` contains the Blender projects, model sources, build scripts, 32 reviewed Linkle resources under `runtime/`, separate grip overlay, evidence and checks. Verify files against `SHA256SUMS`. The game, saves and build tools are external. |
| Blender and export | `adult-turnaround/Linkle-Child-Review.blend`, `adult-turnaround/Linkle-Adult-Review.blend`, `offline/` and `game-export/` under `adult-turnaround/` |
| Isolated Windows profile | `adult-turnaround/game/` with child in slot 1 and adult in slot 2. The last adult captures are in `adult-turnaround/captures/temple-fit/`. |
| Comparison sheets | `adult-turnaround/Review/` contains `Both-ages.png`, `Adult-angles.png`, `Adult-motion.png`, `Shoulders.png`, `Shoulder-angles.png` and `Thigh-in-game.png`. The thigh comparison predates the shoulder pass. The leg geometry stayed identical. |
| Editable design files | `Review/Turnaround.svg` compares the silhouettes. `Review/Head-sections.svg` and `Review/Face-depth.svg` supply the working curves to the Blender scripts. Keep the named paths and native units. |

The sealed ZIP has SHA-256 `3e184041a6e32d097fe4f0468c303d13c6d2ba3a09b3a9b3e1abede69b6a9dc5`. It passed a ZIP integrity check and all 180 payload hashes matched. The December 26 assets remain in the isolated profile and snapshot. The tracked [normal build inputs](../soh/assets/custom/objects/tesseract/linkle) still refer to the earlier pass.

### What changed and how it was checked

- Blender 4.5.9 used Link’s age-specific 21-joint rig and existing clips. `build.py` exports the body, hands, fists and sword grip with UVs and original matrix slots. `package.py` pages vertex loads within the existing 32,768-entry limit and 32-vertex draw buffer. Keep the earlier grip tools available for the packer. The review left the executable, engine, animations, audio and gameplay checkout unchanged.
- The adult face projects farther forward at the eyes, cheeks, nose, lips and chin. The sampled iris centers, nose tip and smile retained their frontal X/Y positions. The hood is shorter behind the skull. The user considered the face passable. Keep it as shown.
- `upper_leg.py` seats the tops of both thighs farther back inside the tunic. Each visible thigh follows its own upper-leg bone. This removed the fold in the sword lunge. `shoulder.py` connects both sleeve tops to the torso under the mantle, spaces the elbow weights and preserves the wrists, cuffs and grips.
- Checked idle, free run, fighter walk, fighter run, sword swing and recovery across 171 frames. Both sleeves stayed in contact with torso, cape and arms throughout. The outer hem cleared both legs and boots. The upper thighs held their shape across the 13 swing and recovery frames. The final review profile loaded the Temple of Time and recorded an eight-angle turn, running and sword attacks. See `checks/` for measurements. These checks cover the sampled clips only.
- The cape can fold tightly over a raised shoulder. Both the earlier and revised meshes showed leg overlap in five sampled walking or running frames. These observations are parked with this art pass.

### When Stage 6 reaches integration

Carry forward the December 26 assets. The review-only `game/mods/forest-grip-review.o2r` overrides shared Link resources for both ages. Keep it out of the normal mods folder. Scope the closed hands and Kokiri Sword and Master Sword grips to Linkle and verify ordinary Link retains his own hands. Compare the integrated Windows build against the saved views, including both ages, outfits, opposite hero, save/load, transformation, weapon timing and hitboxes. Keep the existing two-semitone voice setting. Follow the stage plan for the remaining roster, enemy and Classic checks.

---

## December 5, 2026 · Earlier production baseline

The notes below describe the earlier tracked baseline and its tooling. The December 26 snapshot supersedes these model paths for future integration.

### Earlier source and review files

`Z:\oot` on the Windows CLI host maps to `D:\temp\oot` on the review host. From that checkout, the model workspace is `build/linkle-v4-restart`. The final review directory is `build/linkle-v4-restart/focus-review/joint-review/grip-review/head-review`.

| Item | Location |
| --- | --- |
| Child Blender source and age turnarounds | `focus-review/Linkle-V4-Child.blend` and `references/` in the model workspace. The older file at the workspace root contains the discarded hands. |
| Final adult Blender source | `Linkle-V4-Adult.blend` in the final review directory |
| Both final meshes, UVs, weights and baked albedo | `game-export/` in the final review directory |
| Blender build and bake scripts | `build_blender_models.py` creates the original authoring meshes. The child bake is in `focus-review/bake_runtime_meshes.py`. The final adult refinement and bake are in `head-review/refine_adult_chin.py` and `head-review/bake_runtime_meshes.py` under `grip-review/`. |
| Reviewed native Windows profile, archives and disposable saves | `in-game-review/` in the final review directory. Use slot 1 for child Linkle and slot 2 for adult Linkle. |
| Final comparison images | `evidence/` in the final review directory. It includes both ages' angles, adult running and sword poses, and the adult chin in field and studio lighting. |
| Normal build inputs | [Child and adult Linkle display lists and textures](../soh/assets/custom/objects/tesseract/linkle) |

The native packer rebuilt all 32 reviewed base model resources on December 5. The packaged resources matched the approved review archive byte for byte, including the vertex pages and texture payloads. Commit `1f80a03a7` includes the base assets. Regenerate `soh.o2r` through `GenerateSohOtr` when building on the CLI host. Keep the separate review profile available as the visual baseline.

On December 26 the vertex coordinates in the child and adult Blender sources above matched the final pre-fit exports exactly (33,478 child vertices and 31,100 adult vertices). Preserve the arm fitting step in `arm_binding.py` when exporting again. The child file in the workspace root has 34,912 vertices and predates the hand correction.

### Original modeling workflow

1. Generate front, side and back turnaround references with ImageGen from the v4 concept. Use those views to build and inspect separate child and adult meshes in Blender. The compact child build and adult silhouette come from the age study. The face, hood, paired braids, mantle and clothing details are painted into the age-specific atlases.
2. Fit both Blender meshes to the native Link joint positions for their age. `arm_binding.py` reshapes the forearms around the socket, blends shoulders and elbows onto their native pivots, and binds the hand roots and cuff ends to the same wrist transform. Check the wrists at rest and in motion. `Appearance.c` and `LinkleBindPose.inc` use the original flex-skeleton matrices and age-specific inverse bind transforms. The base rig and clips supply the poses, weapon attachment, timing and hitboxes.
3. Bake the atlases and export the body and each open hand as separate display lists with `pack_runtime_preview.py`. Preserve UV seams, native matrix slots and draw order. Divide large vertex tables into pages of at most 32,768 vertices and rebase each load to its page. Each load stays inside its page and the existing 32-vertex draw buffer. The exporter checks the resulting sequence against the unsplit data. This resolved the duplicate-looking geometry and missing left legs within the current display-list limits.
4. For the adult running and sword poses, `write_v4_grips.py` in `grip-review/` derives fists and the Master Sword grip from the approved hands. It curls the fingers distal to the wrist, keeps the cuff and palm seated at the native socket, and retains the sword's blade commands. `in-game-review/mods/adult-v4-grip-review.o2r` carries that pass for near and far meshes. The pack overrides shared adult Link hand resources. Use it only in the isolated adult Linkle review profile. The integrated build still needs Linkle-scoped selection for those exact closed-hand and Master Sword meshes so a regular adult Link save keeps its native grips.
5. Refine the adult lower face in Blender by defining the chin and jaw, blending the neck and cheek tones and removing the skin-colored strips beside the ears. The accepted build uses baked shading. For the chin comparison, `lighting-review/` feeds normals to the existing lighting path in a disposable copy. A separate Blender comparison uses the same head mesh under three studio lights. A horizontal shading band above the mouth is still visible in some views. The user accepted the face for this pass.

### Existing voice

Use the existing Linkle voice. The game plays the same age-appropriate vocal samples at `1.122462×` frequency, two semitones above Link, at the existing trigger frames. [Appearance.c](../soh/soh/Enhancements/Tesseract/Appearance.c) selects the lead pitch. [Companions.cpp](../soh/soh/Enhancements/Tesseract/Companions.cpp) selects the counterpart pitch by identity. The [execution checkpoint](tesseract-plan.md#execution-checkpoint) already records native Windows comparisons of the lead and counterpart for both ages. The user closed this review with the existing tuning.
