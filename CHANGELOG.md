# Changelog

## [1.0.0] - 2026-12-28

### Added
- Configurable multi-convention `TArray<FAssetNamingRule>` schema (`bEnabled`, `RuleName`, `AssetType`, `ClassNameFilter`, `FolderPathFilter`, `AllowedPrefixes`, `AllowedSuffixes`, `DefaultPrefix`, `DefaultSuffix`, `bCaseSensitive`, `OptionalRegexPattern`, `Severity`) pre-seeded with standard Unreal defaults.
- Incremental changed-assets-only mode (`bValidateChangedAssetsOnly = true` by default) backed by `Saved/ValidateAllAssets/ValidationCache.json` with cycle-guarded reverse-dependent invalidation.
- Project-owned `Plugins/` scanning (`EPluginLoadedFrom::Project && CanContainContent()`), `AdditionalScanPaths`, `ExcludedPaths`, and wildcard `ExcludedAssetNames`.
- Integrity checks for corrupt/unloadable assets, broken project-owned dependencies, circular/self-referential dependencies, and `UObjectRedirector` assets.
- 3 Editor commands: **Validate Assets**, **Full Rescan (Ignore Cache)**, and **Apply Naming & Fixup Redirectors** (single batched `IAssetTools::RenameAssets` + `IAssetTools::FixupReferencers` chainup).
- Optional structured JSON report output (`Saved/ValidateAllAssets/LatestReport.json`) and dedicated `LogValidateAllAssets` category.
- **11/11** headless automation tests passing on UE 5.8.4 (`EXIT CODE: 0`) covering classification, defaults/regex validation, multi-convention/class filter, folder/case/regex, scope/exclusions, edge cases, circular/self-ref termination, read-only vs redirector audit, incremental cache invalidation, diamond-graph single-visit, and 1,000-asset unchanged skip optimization.
- Pure-vector 1280×640 `Resources/social-preview.png` banner and structured `RELEASE_NOTES.md`.

### Changed
- Unified plugin layout at repository root for **Unreal Engine 5.8+** (`EngineVersion: "5.8.0"`); removed legacy `5.3/`, `5.4/`, and `5.5/` folders.
- Removed legacy `AssetTypeToPrefix` and `AssetTypeToSuffix` config maps in favor of `NamingRules`.
- Guarded `FMessageDialog::Open` behind `bShowSummaryDialog && !FApp::IsUnattended() && !GIsAutomationTesting`.
