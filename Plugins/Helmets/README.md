# Helmets

Football helmet set for any scene. Assets mount at `/Helmets/`. Depends on `venue4DMaterial`, whose `M_Substance_Helmet` masters the shells, facemask and pads are built on.

| Path | What it holds |
|---|---|
| `Meshes/SM_FootballHelmet_v3` | The helmet mesh, with three slots: shell, facemask, pads |
| `Materials` | `MI_Helmet_Shell_Team1`, `MI_Helmet_Shell_Team2`, `MI_Helmet_Facemask`, `MI_Helmet_Pads` |
| `Textures` | Base colour, normal and ORM maps for the shell, facemask and pads. `LQU_V1_2DS_1x` is the team logo chip the shells' `LogoTexture` uses. |

To place a helmet, drop `SM_FootballHelmet_v3` in a level and set its three materials. There's no blueprint. The shells take their team colour through the venue4DMaterial team-colour setup (`TeamIndex`, `UseDataDrivenColor`).

**History:** from venue4d-eco's `/Game/_Prefabs/Football_Helmet`, brought in with Pulse on 2026-11-27. Eco's `BP_Football_Helmet_NoLogic` wasn't brought: it held only the mesh and materials, plus a link to a scene-state interface that no longer exists. The logo chip came from venue4d-ue-next, because eco's shells pointed at a copy that was missing, so eco rendered them without it.
