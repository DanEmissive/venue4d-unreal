# Arena Blockout

Content plugin for the arena venue blockout. Its assets mount at `/ArenaBlockout/` wherever the folder sits, but keep it directly under `Plugins/` so Unreal stores the mesh import paths relative to the plugin.

| Path | What it holds |
|---|---|
| `Content/Maps/LV_ArenaBlockout` | The arena level: 35 static mesh actors plus sun, sky light, sky atmosphere, height fog, volumetric clouds and a player start |
| `Content/Meshes/` | 35 static meshes and the 9 `BO_*` blockout materials |
| `Design/Source/Arena_Blockout.blend` | Current Blender source; `Versions/` keeps v001 to v005 |
| `Design/Exports/Current/` | The 35 FBX files the meshes import from, plus `manifest.json` |
| `Design/Reports`, `References`, `Preview`, `Archive` | Evidence from the eco build and the move, the reference image, an overview render, and the original import-session captures |

The Blender export helper is a text block inside the `.blend` (`Unreal_Export_Helper`). It writes to `Exports/Current` next to `Source/`, so keep those two folders together. The meshes store their FBX paths relative to this plugin, so a normal Unreal reimport finds them.

The one-off migration and import scripts from eco were removed on 2026-11-27, so agents don't pick up untracked helper code. Their originals stay in venue4d-eco and its archive.

The only dependencies outside the plugin are engine ones: the world-grid material, the simple volumetric cloud material, Interchange and NavigationSystem.

History: built in `venue4d-eco` (UE 5.8.1) under `/Game/ArenaBlockout`, moved here on 2026-11-27 with Unreal's rename so every reference was rewritten. The level's Motion Design viewport-data helper actor was dropped, because it only stores editor viewport guides. Six meshes still record `/Game/ArenaBlockout/Meshes` as their original import destination in their Interchange reimport settings. No asset references that path.
