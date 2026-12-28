**ValidateAllAssets** is a configurable, AAA-grade Editor Utility plugin for **Unreal Engine 5.8+** that audits `/Game` and project-owned `Plugins/` for corrupt assets, broken dependencies, circular dependencies, leftover `UObjectRedirector` assets, and multi-convention naming violations — with **incremental changed-assets-only caching** enabled by default and explicit batched `IAssetTools` rename + redirector fixup chaining.

### Key Features
- **Multi-Convention Naming Rules (`TArray<FAssetNamingRule>`)**: Configure multiple rules per `EAssetType` with `RuleName`, `bEnabled`, `ClassNameFilter` (takes priority over `EAssetType`), `FolderPathFilter`, `AllowedPrefixes`, `AllowedSuffixes`, `DefaultPrefix`, `DefaultSuffix`, `bCaseSensitive`, `OptionalRegexPattern`, and `Severity`. Pre-seeded with standard Unreal defaults (`BP_`, `WBP_`, `ABP_`, `M_`/`MI_`/`MF_`, `SM_`, `SK_`, `T_`, `S_`, `NS_`, `P_`, `F_`, `E_`).
- **Incremental Changed-Only Mode (Default ON)**: `bValidateChangedAssetsOnly = true` skips unchanged clean assets using `Saved/ValidateAllAssets/ValidationCache.json` and automatically invalidates transitive reverse dependents via cycle-guarded BFS.
- **Project `Plugins/` Scope & Exclusions**: Scans `/Game` plus enabled `EPluginLoadedFrom::Project` content plugins only (never `/Engine` or read-only Marketplace plugins). Supports `AdditionalScanPaths`, `ExcludedPaths`, and wildcard `ExcludedAssetNames`.
- **Full Integrity Auditing**: Detects corrupt/unloadable assets, broken project-owned dependencies, circular/self-referential dependencies (cycle-guarded BFS), leftover `UObjectRedirector` assets, and naming mismatches.
- **Safe Audit + Opt-In Fixup Chain**: `bAllowAutoRename = false` by default so validation is read-only. Enable `bAllowAutoRename` or click **Apply Naming & Fixup Redirectors** to batch renames via a single `IAssetTools::RenameAssets` call (collision-guarded) and chain `IAssetTools::FixupReferencers`.
- **3 Editor Actions**: **Validate Assets**, **Full Rescan (Ignore Cache)**, and **Apply Naming & Fixup Redirectors**.
- **Headless & CI Ready**: All diagnostics log to `LogValidateAllAssets`, `FMessageDialog` is suppressed when `FApp::IsUnattended() || GIsAutomationTesting`, and optional JSON reports export to `Saved/ValidateAllAssets/LatestReport.json`.

### Breaking Changes (v1.0.0)
- Removed legacy `AssetTypeToPrefix` and `AssetTypeToSuffix` config maps completely; `NamingRules` is now the single source of truth.
- Unified at repository root for **Unreal Engine 5.8+** (`5.3/`, `5.4/`, `5.5/` folders removed).

### Technical Specs
- **Engine Version**: Unreal Engine 5.8+ (root plugin layout)
- **Platform**: Win64 Pre-Compiled (`.dll` + `.modules` included; zero `.pdb` bloat)
- **Verified Tests**: `11/11` headless automation tests passing on UE 5.8.4 (`EXIT CODE: 0`)
- **License**: MIT

### Quick Installation
1. Download `ValidateAllAssets-UE5.8-v1.0.0.zip` below.
2. Extract the `ValidateAllAssets` folder into `<YourProject>/Plugins/`.
3. Open Unreal Editor and confirm **ValidateAllAssets** is enabled under **Edit > Plugins > Editor**.

---

Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) — [Live Web Portal & Docs](https://1shamay1.github.io/Unreal-Essential-Suite/)
