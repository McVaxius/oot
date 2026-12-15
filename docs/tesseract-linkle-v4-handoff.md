# Linkle v4 Windows handoff

On December 5, 2026, the user accepted the current Forest outfit models for child and adult Linkle for this pass, including the adult chin after the lighting review. The [v4 age concept](tesseract-linkle-age-concept-v4.png) is the approved design reference. Use the approved meshes below when resuming Stage 6. The adult face can be revisited in a later art pass at the user's direction.

## Source and review files

`Z:\oot` on the Windows CLI host maps to `D:\temp\oot` on the review host. From that checkout, the model workspace is `build/linkle-v4-restart`. The final review directory is `build/linkle-v4-restart/focus-review/joint-review/grip-review/head-review`.

| Item | Location |
| --- | --- |
| Child Blender source and age turnarounds | `Linkle-V4-Child.blend` and `references/` in the model workspace |
| Final adult Blender source | `Linkle-V4-Adult.blend` in the final review directory |
| Both final meshes, UVs, weights and baked albedo | `game-export/` in the final review directory |
| Blender build and bake scripts | `build_blender_models.py` and `bake_runtime_meshes.py` in the model workspace, plus `refine_adult_chin.py` and `bake_runtime_meshes.py` in the final review directory |
| Reviewed native Windows profile, archives and disposable saves | `in-game-review/` in the final review directory. Use slot 1 for child Linkle and slot 2 for adult Linkle. |
| Final comparison images | `evidence/` in the final review directory. It includes both ages' angles, adult running and sword poses, and the adult chin in field and studio lighting. |
| Normal build inputs | [Child and adult Linkle display lists and textures](../soh/assets/custom/objects/tesseract/linkle) |

The native packer rebuilt all 32 reviewed base model resources from the current checkout on December 5. The packaged resources match the approved review archive byte for byte, including the vertex pages and texture payloads. Regenerate `soh.o2r` through `GenerateSohOtr` when building on the CLI host. Keep the separate review profile available as the visual baseline. The model inputs are present in the working tree and have no local milestone commit yet.

## How the models were made

1. Generate front, side and back turnaround references with ImageGen from the v4 concept. Use those views to build and inspect separate child and adult meshes in Blender. The compact child build and adult silhouette come from the age study. The face, hood, paired braids, mantle and clothing details are painted into the age-specific atlases.
2. Fit both Blender meshes to the native Link joint positions for their age. `arm_binding.py` reshapes the forearms around the socket, blends shoulders and elbows onto their native pivots, and binds the hand roots and cuff ends to the same wrist transform. Check the wrists at rest and in motion. `Appearance.c` and `LinkleBindPose.inc` use the original flex-skeleton matrices and age-specific inverse bind transforms. The base rig and clips supply the poses, weapon attachment, timing and hitboxes.
3. Bake the atlases and export the body and each open hand as separate display lists with `pack_runtime_preview.py`. Preserve UV seams, native matrix slots and draw order. Divide large vertex tables into pages of at most 32,768 vertices and rebase each load to its page. Each load stays inside its page and the existing 32-vertex draw buffer. The exporter checks the resulting sequence against the unsplit data. This resolved the duplicate-looking geometry and missing left legs within the current display-list limits.
4. For the adult running and sword poses, `write_v4_grips.py` in `grip-review/` derives fists and the Master Sword grip from the approved hands. It curls the fingers distal to the wrist, keeps the cuff and palm seated at the native socket, and retains the sword's blade commands. `in-game-review/mods/adult-v4-grip-review.o2r` carries that pass for near and far meshes. The pack overrides shared adult Link hand resources. Use it only in the isolated adult Linkle review profile. The integrated build still needs Linkle-scoped selection for those exact closed-hand and Master Sword meshes so a regular adult Link save keeps its native grips.
5. Refine the adult lower face in Blender by defining the chin and jaw, blending the neck and cheek tones and removing the skin-colored strips beside the ears. The accepted build uses baked shading. For the chin comparison, `lighting-review/` feeds normals to the existing lighting path in a disposable copy. A separate Blender comparison uses the same head mesh under three studio lights. A horizontal shading band above the mouth is still visible in some views. The user accepted the face for this pass.

## Voice and remaining acceptance

Use the existing Linkle voice. The game plays the same age-appropriate vocal samples at `1.122462×` frequency, two semitones above Link, at the existing trigger frames. [Appearance.c](../soh/soh/Enhancements/Tesseract/Appearance.c) selects the lead pitch. [Companions.cpp](../soh/soh/Enhancements/Tesseract/Companions.cpp) selects the counterpart pitch by identity. The [execution checkpoint](tesseract-plan.md#execution-checkpoint) already records native Windows comparisons of the lead and counterpart for both ages. The user closed this review with the existing tuning.

Continue from the [Stage 6 acceptance checks](tesseract-plan.md#stage-6-presentation-and-weapon-handling). Carry the accepted Forest meshes into the integrated Windows build. Scope and verify the reviewed adult grip assets, then cover other outfits, counterpart movement and grips, the age transition, and the remaining stage-wide checks there. The isolated Forest outfit review closes this art pass. Full integrated Stage 6 acceptance is still open.
