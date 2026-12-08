# ScreenPass Library

The first overlay pack for venue4D ScreenPass: 2D graphics authored in After Effects and played over any Unreal level. This pack holds content only. The importer, runtime, AE panel and fonts live in `Plugins/venue4DScreenPass`, which this pack depends on. Its assets mount at `/ScreenPassLibrary/`.

| Path | What it holds |
|---|---|
| `Content/Templates` | The imported overlays `SP_T00001_TitleSlam` to `SP_T00013_MatchupKickoff`. Drag one into any level, or add it to a sequence. |
| `Design/ScreenPassTemplates.aep` | The working AE library with all 13 templates. Open it in AE with the venue4D panel. One author at a time. |
| `Design/Exports` | One `.v4do` package per template, plus its image folder. The panel's Export writes here, and Unreal's **Tools > ScreenPass: Import / Update Templates** reads from here. |
| `Design/Logos`, `Design/Backgrounds` | Footage the AE library uses |
| `Design/Auto-Save`, `ScreenPassTemplates.aep Logs` | AE's own auto-saves and logs, carried over as they were |
| `Design/Legacy/venue4d-eco` | The original VenueOverlay-era AE projects from venue4d-eco: `AE/VenueOverlayTemplates.aep` (the library before grading was removed), the archive and test projects, and all their footage and exports. The folder layout is unchanged, so their links resolve. Reference only: Unreal doesn't import from here. |

Project settings (`Config/DefaultEditor.ini`) point the importer at this pack: Export Folder `Plugins/ScreenPassLibrary/Design/Exports`, Asset Folder `/ScreenPassLibrary/Templates`, Font Folders `/venue4DScreenPass/Fonts`.

**A new pack:** copy this layout to `Plugins/<PackName>` with its own `.uplugin` (content only, depending on `venue4DScreenPass`), give it its own `.aep` in `Design/`, and point the two settings at it while importing.

**Footage links in the AE library:** it was saved in venue4d-ue-lite, and one preview background still pointed into venue4d-eco. AE keeps using those old locations while they exist. To relink everything to this folder, open the library and run `Plugins/venue4DScreenPass/Tools/AfterEffects/MigrateTemplatesProject.jsx` once (File > Scripts > Run Script File).

History: consolidated on 2026-11-27 from venue4d-ue-lite (`Design/ScreenPass` and `/venue4DAssets/ScreenPass`) and venue4d-eco (`Design/`). Unreal's rename moved the overlays here and rewrote their references. Each overlay still records the old `Design/ScreenPass/Exports/...` path as its source until it's next re-exported. Imports match by template ID, so the import picker still finds them, but an asset's own right-click Reimport won't until then.
