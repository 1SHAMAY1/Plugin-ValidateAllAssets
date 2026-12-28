# Validate All Assets for Unreal Engine 5

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8%2B-blue?logo=unrealengine&logoColor=white)](https://www.unrealengine.com/)
[![Tests](https://img.shields.io/badge/Automation%20Tests-11%2F11%20Passing-brightgreen)](#verified-automation-tests)
[![Pre-Compiled](https://img.shields.io/badge/Binaries-Win64%20Pre--Compiled%20Included-brightgreen)](README.md)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Author](https://img.shields.io/badge/Author-Shankharaj%20Datta-blue?logo=linkedin)](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)
[![Category](https://img.shields.io/badge/Category-Editor%20Utility-orange)](#features--capabilities)

A configurable, AAA-grade Editor Utility plugin for **Unreal Engine 5.8+** that audits `/Game` and project-owned `Plugins/` for corrupt assets, broken dependencies, circular dependencies, redirectors, and multi-convention naming violations — with **incremental changed-assets-only caching** enabled by default and explicit batched `IAssetTools` rename + redirector fixup chaining.

> [!TIP]
> **Zero Compilation Required for Blueprint Users**: Pre-compiled Win64 editor binaries (`.dll` + `.modules`) for Unreal Engine 5.8 are included at the repository root.

---

## Features & Capabilities

- **Multi-Convention Naming Rules (`TArray<FAssetNamingRule>`)**:
  - Define multiple rules per `EAssetType` (e.g., `M_`, `MI_`, `MF_` for `Material`).
  - Optional exact `ClassNameFilter` (evaluated before `EAssetType` fallback), `FolderPathFilter`, `bEnabled` toggle, `bCaseSensitive`, `OptionalRegexPattern` (`FRegexPattern`), and `EValidationSeverity` (`Info` / `Warning` / `Error`).
  - Pre-seeded with standard Unreal defaults (`WBP_`, `BP_`, `ABP_`, `A_`/`AS_`/`AM_`, `MI_`, `MF_`, `M_`, `SM_`, `SK_`/`SKM_`, `T_`, `S_`/`SW_`/`SC_`, `NS_`/`NE_`, `P_`/`PS_`, `F_`/`S_`, `E_`).
- **Incremental Changed-Only Validation (Default `true`)**:
  - Skips unchanged clean assets via `Saved/ValidateAllAssets/ValidationCache.json` (timestamp & size manifest).
  - Automatically invalidates transitive reverse dependents using cycle-guarded BFS.
  - Includes a **Full Rescan (Ignore Cache)** command for clean sweeps.
- **Project `Plugins/` Scope & Exclusions**:
  - Scans `/Game` plus enabled `EPluginLoadedFrom::Project` content plugins only (skips `/Engine` and read-only Marketplace plugins).
  - Configurable `AdditionalScanPaths`, `ExcludedPaths`, and wildcard `ExcludedAssetNames`.
- **Integrity & Dependency Auditing**:
  - Flags corrupt/unloadable assets, broken project-owned dependencies, circular/self-referential dependencies, and leftover `UObjectRedirector` assets.
- **Safe Read-Only Audit + Explicit Fixup Chaining**:
  - `bAllowAutoRename = false` by default (never mutates assets unexpectedly).
  - **Apply Naming & Fixup Redirectors** batches collision-safe renames into a single `IAssetTools::RenameAssets` call and chains `IAssetTools::FixupReferencers`.
- **Structured Output & Headless Safety**:
  - Dedicated `LogValidateAllAssets` log category, interactive summary dialog (suppressed when unattended or in automation tests), and optional JSON export (`Saved/ValidateAllAssets/LatestReport.json`).

---

## Editor Commands

- **Play Toolbar / Window Menu → Validate Assets**: Runs incremental audit (or full if `bValidateChangedAssetsOnly = false`); auto-renames only if `bAllowAutoRename = true`.
- **Window Menu → Full Rescan (Ignore Cache)**: Clears the cache manifest and audits all assets in scope.
- **Window Menu → Apply Naming & Fixup Redirectors**: Runs a full audit and applies collision-safe batched renames + `FixupReferencers`.

---

## Installation & Quickstart

Clone or extract the repository directly into your project's `Plugins/` folder:
```text
YourProject/
└── Plugins/
    └── ValidateAllAssets/
        ├── ValidateAllAssets.uplugin
        ├── Binaries/Win64/
        ├── Resources/
        └── Source/
```
Configure rules under **Edit > Project Settings > Editor > Validate All Assets**.

---

## Verified Automation Tests

All **11/11** headless automation tests pass on **Unreal Engine 5.8.4** (`EXIT CODE: 0`):
- `ValidateAllAssets.Classification.PrecedenceOrder`
- `ValidateAllAssets.Settings.DefaultRulesAndRegexValidation`
- `ValidateAllAssets.Naming.MultipleConventionsAndClassFilter`
- `ValidateAllAssets.Naming.FolderFilterCaseAndRegex`
- `ValidateAllAssets.Scope.ProjectPluginsAndExclusions`
- `ValidateAllAssets.Edge.EmptyRulesNoDoublePrefixAndCollision`
- `ValidateAllAssets.Edge.CircularAndSelfDependencyTermination`
- `ValidateAllAssets.Audit.ReadOnlyVsAutoRenameAndRedirectors`
- `ValidateAllAssets.Audit.IncrementalCacheInvalidatesDependents`
- `ValidateAllAssets.Optimization.DiamondGraphSingleVisit`
- `ValidateAllAssets.Optimization.ChangedOnlySkipsUnchangedBatch`

---

## License & Attribution

Distributed under the **MIT License**. See [LICENSE](LICENSE) for details.

Created by **[Shankharaj Datta](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)**.

---

> Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) — [Live Web Portal & Docs](https://1shamay1.github.io/Unreal-Essential-Suite/)
