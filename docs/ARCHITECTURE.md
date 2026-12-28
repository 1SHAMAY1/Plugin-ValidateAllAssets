# ValidateAllAssets — Architecture

**Module Type:** `Editor`  
**Target Engine:** Unreal Engine 5.8+  
**Log Category:** `LogValidateAllAssets`

## Core Design
- **Settings (`UValidateAllAssetsSettings`)**: Single source of truth via `TArray<FAssetNamingRule>` (legacy `AssetTypeToPrefix`/`AssetTypeToSuffix` fallback maps removed). Validates trimmed prefixes/suffixes and `FRegexPattern` inside `PostEditChangeProperty`.
- **Scope Filtering**: Scans `/Game` plus enabled `EPluginLoadedFrom::Project` content plugins only (`CanContainContent()`), plus `AdditionalScanPaths`, `ExcludedPaths`, and wildcard `ExcludedAssetNames`.
- **Incremental Validation Cache**: `Saved/ValidateAllAssets/ValidationCache.json` stores file timestamps/sizes. When an asset changes, transitive reverse dependents are invalidated via cycle-guarded BFS.
- **Dependency Auditing**: Detects corrupt/unloadable assets, broken project-owned dependencies, circular/self-referential dependencies (cycle-guarded BFS), and leftover `UObjectRedirector` assets.
- **Fixup Chain**: `bAllowAutoRename = false` by default. Explicit fixup batches collision-guarded renames into a single `IAssetTools::RenameAssets` call and chains `IAssetTools::FixupReferencers`.
- **Headless Safety**: `FMessageDialog` is suppressed when `FApp::IsUnattended() || GIsAutomationTesting`; optional JSON report writes to `Saved/ValidateAllAssets/LatestReport.json`.
