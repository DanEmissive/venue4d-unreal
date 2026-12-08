# venue4D ScreenPass

Author 2D motion graphics in After Effects and play them in Unreal as editable overlays: drawn over the viewport in screen space, or rendered into a texture for a material (`AScreenPassTextureActor`). After Effects carries the motion only. Color grading belongs to the project's own post process, not to ScreenPass.

The plugin is self-contained: it depends on nothing in venue4D and can be copied into any UE 5.9 project.

In venue4d-unreal, ScreenPass is split in two so the tool stays light however many graphics exist:

- **This plugin is the tool:** the importer, the runtime, the AE panel scripts, the core materials, the approved Barlow Condensed fonts (`/venue4DScreenPass/Fonts`) and an example surface material.
- **Overlay packs are content plugins** that depend on this one. Each holds an AE library, its exports, and the imported `SP_` overlays. The first pack is `Plugins/ScreenPassLibrary`, which has the 13 templates and the older eco AE projects. A project turns on only the packs it needs.

No 3D scenes live in either; any level can host an overlay. Consolidated from venue4d-ue-lite and venue4d-eco on 2026-11-27.

## The flow

1. **After Effects:** open a pack's library, e.g. `Plugins/ScreenPassLibrary/Design/ScreenPassTemplates.aep`. Use **New Template** for a unique numbered composition, optionally starting from the current template. It receives its own identity. Keep existing template identities when revising artwork.
2. Choose **Export Templates�**. The current template is checked initially. Search and select one, several, or all templates; helper compositions are excluded. The suggested folder is `Design/Exports`, next to the library. Export saves the AE library and reports exported, unchanged, failed, and unprocessed templates.
3. **Unreal:** choose **Tools > ScreenPass: Import / Update Templates�**. Review the new, updated, unchanged, or needs-attention entries; import the selected packages. Importing is explicit. The folder watcher is off by default.
4. Each package creates or updates an Unreal `SP_<Template>` asset in the project's Asset Folder (`/ScreenPassLibrary/Templates` here). Drag that asset into a level, or use its **Add to current level** / **Add to open sequence at playhead** action.

The `.aep` is the editable design source. A `.v4do` and its adjacent resource folder are the interchange package. Unreal creates its own `.uasset`, embedding the imported animation and image data and referencing embedded Unreal fonts; packaged playback does not open the AE project or `.v4do` files. Retain all three in version control, including each package's adjacent resources and the font licence.

Updates match the template GUID rather than the filename. Existing local edits and asset references remain in place. The import picker flags removed/recreated layer IDs, conflicting template identities, missing images, and missing embedded fonts for review. Source paths inside the project are stored relative to the project, so a checkout can move. External package locations remain absolute.

Use one AE library author at a time. Do not make a raw composition duplicate into a new template: it copies the original identity. **New Template > Start from the current template** creates a distinct identity and the next `T00000` number. Default canvas is 2048�2048 at 59.94 fps, with a centered 1440�1200 guide. The guide is excluded from export.

## Setup

**After Effects panel.** From an administrator PowerShell:

```
powershell -ExecutionPolicy Bypass -File Plugins\venue4DScreenPass\Tools\SetupScreenPass.ps1
```

It installs into the newest After Effects found (or pass `-AfterEffectsPath "<...>/Support Files"`). Restart After Effects and open **Window > venue4D.jsx**. Enable **Edit > Preferences > Scripting & Expressions > Allow Scripts to Write Files and Access Network**. The installed panel runs the scripts straight from this checkout, so a pull only needs an After Effects restart; re-run the installer only if the checkout moves or After Effects is upgraded.

**Unreal.** Project Settings > Plugins > venue4D ScreenPass:

| Setting | Default | venue4D |
|---|---|---|
| Import Automatically | off | off |
| Export Folder (relative to the project) | `Design/ScreenPass/Exports` | `Plugins/ScreenPassLibrary/Design/Exports` |
| Asset Folder | `/Game/ScreenPass` | `/ScreenPassLibrary/Templates` |
| Font Folders | `/Game` | `/venue4DScreenPass/Fonts` |

These settings name one export folder and one asset folder, so the importer works on one pack at a time. To import into another pack, point both at that pack. Scanning every pack automatically would need a small change to the plugin.

Console: `ScreenPass.Sync` imports the whole export folder now. Auto import is off in commandlets, unattended runs and with `-ScreenPassNoAutoImport`.

## Per-graphic data bindings

Select the ScreenPass actor in a level. **Graphic Bindings** shows the fields of its assigned graphic. Each Text dropdown lists the same string paths as the Venue4D Wizard; Image / Logo lists texture paths; Color lists vector parameters from the configured team-color MPC. Choose **Template default** to inherit the asset/AE declaration, or **Unbound** to retain authored content. Choices belong to that actor and support undo. Changing the Overlay rebuilds the field list.

**Content > Force Uppercase** is enabled by default on screen and texture actors, including actors created for imported graphics. It formats all displayed text after resolving AE values, asset edits, live bindings and manual overrides. Source strings remain unchanged. Disable it per actor to preserve casing; reimport keeps that actor choice. Text is measured after conversion so alignment and fitting follow the displayed letters.

Turn **Preview Data** on to see staged data in the editor. Leave it off to see the AE design values. Game and PIE always resolve live data. Explicit content overrides win over bindings; bindings win over asset local edits, then AE defaults. Empty live text clears its field. A missing live logo hides its layer and dependent matte artwork; one failed field does not suppress other fields. Issues appear on the actor.

Declare defaults in AE layer names: `TEAM NAME [data.team1Context.shortName] [fill=TeamA_Text]`, `LOGO [data.team1logo.primary]`, `BAR [fill=TeamA_Primary]`. Asset TextBindings/ImageBindings/ColorBindings override those tokens by stable layer ID and survive reimport. Asset details show effective defaults; import/validation reports unknown provider paths and missing MPC parameters. Only main fill colour is bindable; stroke binding is reserved.

The host adapter uses Venue4D's existing hubs and `FVenue4DBindPaths`. Configure its class and the team-color MPC once under **Project Settings > Plugins > ScreenPass Playback**. In venue4d-unreal neither is set yet: the adapter (`Venue4DScreenPassProvider`) lives in ue-lite's Venue4DSystem plugin, and the MPC in venue4DMaterial. Until they're brought over, overlays show their AE design values. Runtime logo contour preparation happens asynchronously with a bounded cache; a plain logo appears until its effects are ready. No hand-maintained roster of prepared assets is needed. The old TeamBrand/BrandRoles system has been removed after a zero-user asset audit.

## Screen and surface output

**Graded** on the asset composites screen output before bloom/tonemapping, so the scene's processing affects it. Off retains display-space output. Graded shader compilation and output routing are tested; visual acceptance under the production grade remains open.

The texture actor's **Material Targets** selects material instances and texture parameter names. All matching mesh slots in that world receive transient instances sharing the actor's output texture. Original materials are restored before level save and when the actor is destroyed. Multiple actors have independent targets. A material consuming the linear render target must convert its display-encoded RGB at the scene boundary; see the example material.

`/venue4DScreenPass/Examples` keeps the example surface material (`M_ScreenPassSurface`, `MI_ScreenPassSurface`). The example level and sequence (`LV_ScreenPassExamples`, `LS_ScreenPassExamples`, which used the Chevron set) stayed in venue4d-ue-lite because they're 3D content.

## Fonts

The ScreenPass library uses **Barlow Condensed** Black, Black Italic, Bold, Bold Italic, and Regular. Approved static binaries, the SIL Open Font License, upstream URLs, and SHA-256 values live in `Design/Fonts/BarlowCondensed`. The same five binaries are installed for AE and embedded in the matching Unreal FontFace assets under `/venue4DScreenPass/Fonts`. The existing Barlow family retains its other styles and references.

Run `Tools/AfterEffects/InstallFonts.ps1` once on another Windows authoring machine, then restart AE. No Creative Cloud font sync is required for these templates. Font installation is for the current Windows user.

AE exports each face's PostScript name. The explicit Unreal import picker requires a matching Font asset with embedded font bytes. Legacy direct-import paths still report missing fonts on the asset; do not treat a machine-local editor fallback as packaged acceptance. A successful import is followed by visual comparison and packaged testing, not proof of equivalence by itself.

Other existing project font families are outside this approved ScreenPass set; their presence in Unreal is not evidence of an embedding licence. Do not copy additional commercial fonts into this library without checking their licence.

## Layout

| Path | Contents |
|---|---|
| `Source/Venue4DScreenPass` | Runtime: asset, document parser, screen-space actor, texture actor, Sequencer clip track |
| `Source/Venue4DScreenPassEditor` | Import (factory, folder watcher, settings), asset editor, Sequencer editors, tests |
| `Content/Materials` | Alpha matte and image effect materials (made by `Tools/Unreal/*.py`) |
| `Content/Fonts` | Barlow Condensed family and its 18 embedded faces, shared by every pack |
| `Content/Examples` | Example surface material for the texture actor |
| `Design/Fonts` | The approved Barlow Condensed binaries, licence and hashes that `SetupScreenPass.ps1` installs for AE |
| `Design/Tests/ScreenPassWorkflow.md` | Validation record for the workflow |
| `Tools/AfterEffects` | The AE panel and its scripts; `MigrateTemplatesProject.jsx` is the one-time eco migration |
| `Tools/Tests` | AE acceptance scripts and the fixtures the automation tests read |

## Tests

Session Frontend > Automation > `Venue4DScreenPass`, or:

```
UnrealEditor.exe <Project>.uproject -ExecCmds="Automation RunTests Venue4DScreenPass" -TestExit="Automation Test Queue Empty" -ScreenPassNoAutoImport
```

## Setup and acceptance notes

`Tools/SetupScreenPass.ps1 -CheckOnly` validates the approved font hashes, licence and library. Without that switch it runs the existing font and panel installers; the panel installation needs an administrator PowerShell. It does not alter Unreal project settings. Check-only passed on the development machine; another Windows user/machine still needs validation.

The AE panel remains the supported artist export workflow. Unattended command-line AE export is not yet a supported entry point; do not automate a live bridge. AEP files have one author at a time; coordinate ownership before editing, and use repository LFS locking if the remote supports it. V4DO stays ordinary text, with adjacent image resources versioned together.

Current validation and remaining cross-machine, packaged, grading and visual acceptance are recorded in `Design/Tests/ScreenPassWorkflow.md`.
