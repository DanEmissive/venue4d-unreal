# Pulse

The Pulse matchup scene: two helmets face off over team-coloured screens with a camera move. Assets mount at `/Pulse/`.

**To play it:** open `Maps/LV_Pulse`, then open `Sequences/LS_Pulse` (or double-click the `LS_Pulse` Level Sequence Actor in the level) and press play. To render, give Movie Render Queue `LV_Pulse` and `LS_Pulse`.

| Path | What it holds |
|---|---|
| `Maps/LV_Pulse` | The level: 60 actors. These are the CineCamera `CineCamera_Matchup`, lights, the post-process volume, Text3D names, the screens, both helmets, the `LS_Pulse` Level Sequence Actor, and the Motion Design null and shape actors listed below. |
| `Sequences/LS_Pulse` | A standard Level Sequence, 0 to 720 frames at 59.94 fps (tick resolution 60,000). It holds one camera cut to `CineCamera_Matchup` (frames -10 to 730), the camera move, its focal length, focus distance and aperture tracks, and the moves of the two helmet rigs `ActorLeft_Anim` and `ActorRight_Anim`. |
| `Props/Displays` | `Frame` and `Screen` meshes for the two screens |
| `Props/SM_1024cm_Plane` | The plane used by the left and right panels |
| `Materials` | The screens' team fills (`MI_Basic_Emissive_TeamA_Fill1`, `TeamB_Fill1`), the base material `M_Base_Opaque_Inst`, and `Symbols/` (`MI_Cross`, `M_Digibits`) |
| `Textures` | `TX_Geolines_101` and the cross and chevron symbols |

**Motion Design status (2026-11-27):** the level is no longer a Motion Design scene. Its `AvaScene` (which held the old Motion Design sequence) and Motion Design's viewport helper were removed. The camera is now a standard CineCamera, and the animation lives in the standard `LS_Pulse`.

Some actors are still Motion Design actors, which is why the plugin still depends on Motion Design (`Avalanche`):
- the empty parent actors (`Scene_Root`, `Camera_Animation`, `Text_Root` and others)
- the name plates and VS plates (rectangle shapes with Material Designer materials)

A converter will replace these later. The 3D team names are Text3D, a standalone engine plugin that isn't part of Motion Design.

**Depends on:** `Avalanche` (for the actors above), `DatasmithContent` (two Datasmith scene actors still hold the screen groups), `Helmets`, `venue4DFonts` and `venue4DMaterial`. Turning on Pulse turns those on.

**The grade** is the level's own Post Process Volume (unbound, manual exposure, bloom 0, Lumen GI and reflections). It isn't a shared asset.

**History:** this is the newest Pulse, from venue4d-eco (`/Game/Demo/Pulse/LV_Pulse`, September 2026). That scene was itself built from `Pack_Pulse/LV_Pulse_Matchup` in `C:\Dev\venue4d-ue-next`. It was brought in on 2026-11-27 with these changes:
- Stripped: the two After Effects overlay actors and their sequence bindings, and the overlay assets they used.
- Stripped: the `VDecal` and `VLights` blueprint components and the prompt/scene-state enums, structs and interfaces behind them. The lights keep the colours they were saved with.
- The helmet blueprint became two plain Static Mesh Actors (`Helmet_Left`, `Helmet_Right`) at the same transforms on the same rigs. The blueprint only held the mesh and three materials.
- The Motion Design camera became `CineCamera_Matchup`, with the same transform, parent, filmback (24×24), 30 mm lens, and focus and post-process settings.
- The Motion Design sequence became `LS_Pulse`. Every key matches the original: time, value, interpolation, tangents, defaults and extrapolation.

All other actors keep eco's exact world transforms.

Compared with ue-next's original, eco's version drops the lens-and-film post-process stack and the Digibits panner. It also sets the screens' team fills to emissive 0, metallic 0 and specular 1.0 (ue-next: 0.75, 0.8, 0.5).
