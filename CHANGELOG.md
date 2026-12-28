# Changelog

## [1.0.0] - 2026-12-28

### Changed
- Unified plugin layout at repository root for **Unreal Engine 5.8+** (`EngineVersion: "5.8.0"`); removed legacy `5.3/`, `5.4/`, and `5.5/` folders.
- Updated `release.yml` to package a single clean `ValidateAllAssets-UE5.8-v1.0.0.zip` with structured release notes from `RELEASE_NOTES.md`.
- Updated `README.md` to accurately reflect `EAssetType::Material` classification and UE 5.8+ root installation.

### Fixed
- Called `LoadSettings()` at the start of `ValidateAllAssets()` so configured prefix/suffix maps apply.
- Migrated `FAssetData::AssetClass` and `FAssetData::ObjectPath` to UE 5.8 `AssetClassPath.GetAssetName()` and `GetObjectPathString()`.
- Fixed `GetAssetTypeFromClass` precedence so `AnimBlueprint` classifies as `EAssetType::Animation` instead of `EAssetType::BP`.
- Replaced raw `LoadedAsset->Rename()` with `IAssetTools::RenameAssets` with collision checks and accurate `FixedPrefixes`/`FixedSuffixes` counters.
- Guarded `FMessageDialog::Open` behind `!FApp::IsUnattended() && !GIsAutomationTesting` for headless/CI safety.

### Added
- 3 headless automation regression tests (`ValidateAllAssets.Classification.PrecedenceOrder`, `ValidateAllAssets.Naming.LoadSettingsAndNoDoublePrefix`, `ValidateAllAssets.Settings.TrimExceedingEnumCount`) — all **3/3 passing** on UE 5.8.4 (`EXIT CODE: 0`).
- Pure-vector 1280×640 `Resources/social-preview.png` banner embedding `Resources/Icon128.png`.
- `RELEASE_NOTES.md` and pre-compiled Win64 UE 5.8 editor binaries (`.dll` + `.modules` only, zero `.pdb`).
