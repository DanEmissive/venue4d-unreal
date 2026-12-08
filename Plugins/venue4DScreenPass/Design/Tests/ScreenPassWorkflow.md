# ScreenPass workflow validation — 2026-10-05

Working library: `Design/ScreenPass/ScreenPassTemplates.aep`. Exports: `Design/ScreenPass/Exports`. All 13 existing numbered masters were exported and updated in place in `/venue4DAssets/ScreenPass`.

## Verified

- Replaced 41 AE text layers with approved Barlow Condensed Black, Black Italic, Bold, Bold Italic or Regular. Source binaries, OFL licence, upstream URLs and SHA-256 hashes are in `Design/ScreenPass/Fonts/BarlowCondensed/manifest.json`. Corresponding UE FontFace assets embed the same five binaries; the existing 18-style family is preserved.
- Repaired the font assets and removed/consolidated six broken font entries after referencer checks. The referenced Comrade style now uses Barlow Condensed. Follow-up audit reports no missing embedded data entries; this does not approve licences of other families.
- All 13 exports imported with no missing fonts. BrandRoles and ImageSourceOverrides were explicitly compared before/after and preserved. Other protected fields were not directly readable in the Python audit; automation tests provide narrower coverage of those behaviors.
- All 13 repeated imports and all 13 copied-package preflights returned unchanged and resolved to the same assets. This is a same-machine relocation test, not a clean-host test.
- Unsupported Gaussian Blur rejected with `EXPORT STOPPED / Unsupported blur: effect Gaussian Blur`. A duplicate template GUID rejected with `Duplicate template identity. Use New Template for a new graphic, not a raw composition duplicate.` Both preserved sentinel output bytes. See `Saved/Validation/AE-Tests/NegativeExportResults.json`.
- AE export now reads static Source Text justification before glyph measurement. T13 VS exported centered; its other four text layers and T1 text exported left aligned, matching AE.
- Large-package hashing uses native Windows SHA-256 rather than a blocking ES3 loop. A 3,589,062-byte file hashed in 46 ms inside AE. Representative export and unchanged repeat completed in approximately 17 and 14 seconds.
- UE 5.8 editor build passed. 20 of 21 automation suites passed initially; the corrected embedded-font fixture passed its targeted rerun (21 suites passing across those runs).
- Isolated Windows asset/font cook passed: 32 packages, zero errors, four unrelated warnings. It excludes default maps/startup packages/global shaders and is not a packaged application playback test.

## Reference frames

Each reference is exact frame 240, approximately 4.004 seconds, rendered by Adobe aerender as 2048 × 2048 straight RGBA PNG. Rates below are AE-reported values; nominal library rate is 59.94. Detailed timing and paths: `Saved/Validation/AE-Tests/ReferenceFrames.json`.

| Template | AE fps | Reference relative to repository |
|---|---:|---|
| T00001_TitleSlam_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00001_00240.png` |
| T00002_BoxingMatchup_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00002_00240.png` |
| T00003_Heavyweight_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00003_00240.png` |
| T00004_Versus_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00004_00240.png` |
| T00005_UnitedKingdom_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00005_00240.png` |
| T00006_BreakingNews_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00006_00240.png` |
| T00007_AskAnalyst_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00007_00240.png` |
| T00008_IliaTopuria_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00008_00240.png` |
| T00009_FullThrottle_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00009_00240.png` |
| T00010_SeminolesTransition_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00010_00240.png` |
| T00011_MiamiTeamCard_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00011_00240.png` |
| T00012_OverlayDemo_MASTER_2048x2048_5994_v001 | 59.9400634765625 | `Saved/Validation/AE-Tests/Rendered/T00012_00240.png` |
| T00013_MatchupKickoff_MASTER_2048x2048_5994_v001 | 59.9400024414062 | `Saved/Validation/AE-Tests/Rendered/T00013_00240.png` |

Rendered references supersede earlier direct `saveFrameToPng` diagnostic images in the parent AE-Tests folder, which appeared dark in this 32-bpc project. No project color settings were changed to compensate. The AE reference shows the authored overlay, not the live Unreal 3D background or runtime team substitutions.

## Evidence and remaining acceptance

Machine-readable reports under `Saved/ScreenPass`: `FontMigration.json`, `FontAuditAfterRepair.json`, `FontAuditAfterCleanup.json`, `FontCleanup.json`, `TemplateImportResults.json`, and `ReimportPortabilityResults.json`. Automation reports: `WorkflowTests` and `FontTests`; isolated cook: `CookCheck`. Saved outputs are local validation artifacts and may be ignored by Git.

Still open: AE/UE visual equivalence across entrance/hold/exit and both screen-space/texture actors; packaged executable playback on a clean host; interactive artist acceptance of both new pickers; clean-machine font installer validation. Other project font families remain outside this licensing audit. Full original landscape/portrait/negative-profile test expansion was superseded by the user's square-template workflow work and is not claimed complete.

The live AE reference Render Queue operation temporarily stopped answering. Subsequent reads confirmed that the correct Templates AEP is open, AE responds, rendering is false and the render queue has zero items. The active composition is T00003 Heavyweight. The live project reports unsaved changes; these were left intact. Saved library exports and separate aerender outputs remain intact.

## Artist workflow

1. Open the saved Templates AEP. Use **New Template** for a unique graphic, preserving the numbered folders, 2048-square canvas and 1440 × 1200 guide. A normal AE duplicate retains identity and is rejected until assigned a new template identity.
2. Use **Export Templates…**, select the current template, several templates, or all. Keep the suggested `Design/ScreenPass/Exports` folder. Export saves the AE project and reports successes, unchanged items and failures.
3. In UE choose **Import / Update Templates…**, review New/Updated/Unchanged/Needs attention, and import selected items. Automatic import is off. Existing GUIDs update existing assets and preserve references; removed/recreated layers require review.
4. The AEP is the authoring source, V4DO plus adjacent resources is the portable interchange, and UE creates/updates its own UAsset. Keep all three in their intended locations. Ship the Barlow Condensed OFL notice with any distribution containing its font data.


## Typed bindings and output completion pass (2026-10-05)

Implemented actor-specific Graphic Bindings dropdowns for each assigned graphic, using the Wizard's StringPaths/TexturePaths and MPC vector parameters. Template-default and Unbound choices preserve inherited versus explicit selection. AE/asset defaults, actor selection overrides, explicit content precedence, undo and Overlay-change details refresh are implemented. Effective bindings and unknown-path/colour warnings are available on the asset and in changed-package import results.

T13 Matchup Kickoff revision 5 now exports 16 layers, including both team names, abbreviations, primary logos, TeamA/TeamB primary bars and text colours. Its frame-240 AE reference was rerendered in `Saved/Validation/AE-Tests/Rendered/T00013_00240.png` and inspected. Placeholder logos remain the supplied FSU image until data is staged. This reference is authored artwork, not a captured live-team Unreal comparison.

The final UE 5.8 editor build succeeded. `Saved/ScreenPass/BindingAcceptanceTests/index.json` reports **24 successful suites (18 clean, 6 with warnings), zero failed and zero unrun**. Coverage includes provider-to-hub resolution and matching Wizard choices; empty text; actor binding precedence; per-field errors; unchanged snapshot detection; game-world missing-logo hiding; GPU C8102E output within one byte per channel; roster-style transient PNG import followed by asynchronous prepared-logo cache reuse; existing importer, animation, clip, font, matte and texture regressions. Unrelated Figma2UMG startup diagnostics are still present in the editor logs.

Created and saved `/venue4DAssets/ScreenPass/Examples/LV_ScreenPassExamples`, its sequence and surface material/instance. Two mesh screens received temporary material instances driven by one texture actor. The level was saved and reloaded. Report: `Saved/ScreenPass/Examples.json`. The user's Chevron Matchup actor and sequence were inspected and preserved. Graded screen composition material compiled successfully; routing is tested, but production-grade visual comparison is not yet accepted.

Legacy TeamBrand assets/roles audit found zero users (`Saved/ScreenPass/LegacyBrandAudit.json`). A reviewed exact diff removed the old APIs and branches after automatic review rejected an earlier broad edit script. The generic atomic content API remains, with updated regression coverage. No remaining approval block applies to that cleanup.

`Tools/SetupScreenPass.ps1 -CheckOnly` passed. Its installation mode composes the existing approved-font and AE-panel installers; installation under another user/machine remains unverified. The updated venue-overlay skill routes ue-lite work to current repo documentation.

Still outstanding from the broader handoff: production AE/UE comparison across entrance/hold/exit and Graded on/off; interactive artist acceptance of the typed dropdowns and actual two-team take/scoreboard sequence; Profile Pack performance measurements; fresh AE regeneration of legacy OriginalCurves/TextAlignment fixtures; a blank-host/package playback run; and clean-machine installation. The new API has no supported unattended command-line AE entry point; the explicit panel remains the supported export path. These items are not claimed complete by the local build/tests.


## Force Uppercase (2026-10-05)

ScreenPass actors now expose Content > Force Uppercase, enabled by default. Screen-space, graded, texture, outlined text and text mattes share the same text resolver. Conversion occurs after content precedence and before shaping/measurement. Original AE, bound and override strings remain intact; disabling the actor property restores casing, and reimport preserves that choice.

Editor build passed. `Saved/ScreenPass/UppercaseTests/index.json`: 25 successful suites (18 clean, 7 with warnings), zero failures/unrun. The new test checks defaults, authored/asset/bound/manual values, empty text, preserved source strings, actor opt-out across reimport, and GPU equality with explicitly uppercase text, including a visible difference when toggled off.
