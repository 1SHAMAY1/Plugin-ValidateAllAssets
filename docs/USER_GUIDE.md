# Validate All Assets — User Guide & Developer Manual

> **Plugin Version:** 1.0.0  
> **Target Engine:** Unreal Engine 5.8+  
> **Module Type:** Editor-only (`ValidateAllAssets`)  
> **Verified Tests:** `11/11` headless automation tests passing on UE 5.8.4  
> **Author:** Shankharaj Datta · **License:** MIT

---

## Table of Contents
1. [Installation](#1-installation)
2. [Directory Structure](#2-directory-structure)
3. [Running Asset Validation](#3-running-asset-validation)
4. [Configuration & Multi-Convention Naming Rules](#4-configuration--multi-convention-naming-rules)
5. [Incremental Validation Cache](#5-incremental-validation-cache)
6. [Rename & Redirector Fixup Chaining](#6-rename--redirector-fixup-chaining)
7. [Automated Verification](#7-automated-verification)

---

## 1. Installation
1. Download `ValidateAllAssets-UE5.8-v1.0.0.zip` or clone into `<YourProject>/Plugins/ValidateAllAssets/`.
2. Launch Unreal Editor and enable **ValidateAllAssets** under **Edit → Plugins → Editor**.
3. The toolbar action registers automatically via `ValidateAllAssetsCommands` and `ValidateAllAssetsStyle`.

---

## 2. Directory Structure

```text
Plugin-ValidateAllAssets/
├── docs/
│   ├── ARCHITECTURE.md
│   └── USER_GUIDE.md
├── Resources/
│   ├── Icon128.png
│   ├── social-preview.png
│   ├── social-preview.svg
│   └── ValidateAllAssetsIcon.svg
├── Source/
│   └── ValidateAllAssets/
│       ├── Private/
│       │   ├── Tests/
│       │   │   └── ValidateAllAssetsTests.cpp
│       │   ├── ValidateAllAssets.cpp
│       │   ├── ValidateAllAssetsCommands.cpp
│       │   ├── ValidateAllAssetsSettings.cpp
│       │   └── ValidateAllAssetsStyle.cpp
│       ├── Public/
│       │   ├── ValidateAllAssets.h
│       │   ├── ValidateAllAssetsCommands.h
│       │   ├── ValidateAllAssetsSettings.h
│       │   └── ValidateAllAssetsStyle.h
│       └── ValidateAllAssets.Build.cs
├── .gitattributes
├── .gitignore
├── CHANGELOG.md
├── CODE_OF_CONDUCT.md
├── CONTRIBUTING.md
├── LICENSE
├── README.md
├── RELEASE_NOTES.md
├── SECURITY.md
└── ValidateAllAssets.uplugin
```

---

## 3. Running Asset Validation

The module registers three toolbar actions in `ValidateAllAssetsCommands`:

| Action | Method | Behavior |
| :--- | :--- | :--- |
| **Validate All Assets** | `PluginButtonClicked()` | Incremental audit (`bValidateChangedAssetsOnly = true`). Skips unchanged clean assets using `Saved/ValidateAllAssets/ValidationCache.json`, and re-audits modified assets plus their reverse dependents. |
| **Full Rescan** | `FullRescanButtonClicked()` | Ignores the incremental cache and audits every asset inside the configured scan roots. |
| **Apply Fixup** | `ApplyFixupButtonClicked()` | Opt-in rename + redirector fixup pass using batched `IAssetTools` renaming for assets violating enabled `NamingRules`. |

### Scope Rules (`CollectScanPackagePaths` / `IsProjectOwnedPackagePath`)
- Always scans **`/Game`**.
- When `bScanProjectPlugins = true`, also scans enabled **project-owned plugins** (`EPluginLoadedFrom::Project`) that can contain content.
- **Never** scans `/Engine` or read-only Marketplace plugins.
- Normalizes and deduplicates any `AdditionalScanPaths`, and skips anything matching `ExcludedPaths` (e.g., `/Game/Developers`, `/Game/ThirdParty`) or `ExcludedAssetNames` (exact names or `*` wildcards).

### Checks Performed
Each check is independently toggled in Project Settings with its own severity (`Info`, `Warning`, or `Error`):
1. **Corrupt / Unloadable Assets** (`bCheckCorruptAssets`, default `Error`) — catches assets that fail to load or resolve to null.
2. **Broken Dependencies** (`bCheckBrokenDependencies`, default `Error`) — flags package dependencies pointing to missing project-owned assets.
3. **Circular Dependencies** (`bCheckCircularDependencies`, default `Warning`) — detects dependency cycles using cycle-guarded traversal.
4. **Leftover Redirectors** (`bCheckRedirectors`, default `Warning`) — reports `UObjectRedirector` assets waiting to be cleaned up.
5. **Naming Conventions** (`bCheckNamingConventions`) — validates asset names against enabled `FAssetNamingRule` entries.

### Output Artifacts
- **Summary notification / log** formatted by `FormatReportSummary(Report)`.
- **JSON report** written via `WriteReportJson()` to the default report path (`GetDefaultReportFilePath()`).
- **Incremental cache manifest** persisted via `SaveValidationCache()` to `GetDefaultCacheFilePath()` (`Saved/ValidateAllAssets/ValidationCache.json`).

---

## 4. Configuration & Multi-Convention Naming Rules

Open **Project Settings → Plugins → Validate All Assets** (`UValidateAllAssetsSettings`, saved to `Config = Editor, DefaultConfig`).

### `FAssetNamingRule` Fields

| Field | Type | Default | Purpose |
| :--- | :---: | :---: | :--- |
| `bEnabled` | `bool` | `true` | Toggle a rule without deleting it. |
| `RuleName` | `FString` | `""` | Human-readable label shown in Project Settings. |
| `AssetType` | `EAssetType` | `Other` | Target category (`BP`, `Material`, `Animation`, `StaticMesh`, `SkeletalMesh`, `Texture`, `Sound`, `Particle`, `Niagara`, `Structure`, `Enum`, `Other`). Multiple rules may share the same `AssetType`. |
| `ClassNameFilter` | `FString` | `""` | Optional exact class name (e.g., `MaterialInstanceConstant`, `WidgetBlueprint`). Evaluated **before** `EAssetType` fallback. |
| `FolderPathFilter` | `FString` | `""` | Optional mounted path restriction (e.g., `/Game/Characters`). Empty applies everywhere. |
| `AllowedPrefixes` | `TArray<FString>` | `[]` | Any one prefix satisfies the rule (e.g., `["T_", "TEX_"]`). Empty disables prefix checks. |
| `AllowedSuffixes` | `TArray<FString>` | `[]` | Any one suffix satisfies the rule (e.g., `["_D", "_N", "_ORM"]`). Empty disables suffix checks. |
| `DefaultPrefix` | `FString` | `""` | Prefix used when proposing a rename. Falls back to `AllowedPrefixes[0]` when empty. |
| `DefaultSuffix` | `FString` | `""` | Optional suffix used when proposing a rename. Empty avoids forcing a suffix. |
| `bCaseSensitive` | `bool` | `true` | Case-sensitive prefix/suffix matching. |
| `OptionalRegexPattern` | `FString` | `""` | Optional `FRegexPattern` that the full asset name must match. Empty disables regex checks. |
| `Severity` | `EValidationSeverity` | `Warning` | Diagnostic severity (`Info`, `Warning`, `Error`). |

### Example: Multiple Rules for the Same Asset Type
- Rule 1: `RuleName = "UI Textures"`, `AssetType = Texture`, `FolderPathFilter = "/Game/UI"`, `AllowedPrefixes = ["T_UI_"]`, `DefaultPrefix = "T_UI_"`.
- Rule 2: `RuleName = "World Textures"`, `AssetType = Texture`, `FolderPathFilter = "/Game/Environment"`, `AllowedPrefixes = ["T_", "TEX_"]`, `DefaultPrefix = "T_"`.

---

## 5. Incremental Validation Cache
- Controlled by `bValidateChangedAssetsOnly` (**default: `true`**).
- Stored at `Saved/ValidateAllAssets/ValidationCache.json` via `LoadValidationCache` / `SaveValidationCache`.
- Tracks each asset's modification timestamp and file size:
  1. Clean, unchanged assets are skipped on the next audit.
  2. Modified or newly added assets are re-validated.
  3. Any asset that depends on a modified asset (reverse dependents) is automatically invalidated and re-checked.
- Use **Full Rescan** (`FullRescanButtonClicked()`) anytime you want to rebuild results from scratch (e.g., after editing `NamingRules` or in CI).

---

## 6. Rename & Redirector Fixup Chaining
1. Run validation first so mismatched asset names are identified against your enabled `NamingRules`.
2. Click **Apply Fixup** (`ApplyFixupButtonClicked()`).
3. Suggested target names are generated using `FAssetNamingRule::GetEffectiveDefaultPrefix()` (uses `DefaultPrefix`, or `AllowedPrefixes[0]` if empty) plus optional `DefaultSuffix`.
4. Renames are batched through Unreal's `IAssetTools`, followed by redirector fixup chaining so hard and soft references stay valid without leaving stray `UObjectRedirector` assets behind.

---

## 7. Automated Verification
Run all **11** headless automation tests in UE 5.8+:
```powershell
UnrealEditor-Cmd.exe "<YourProject>.uproject" `
  -ExecCmds="Automation RunTests ValidateAllAssets; Quit" `
  -unattended -nopause -nullrhi -nosplash -NoSound
```
Test suite location: `Source/ValidateAllAssets/Private/Tests/ValidateAllAssetsTests.cpp`.

---

## Complete C++ & Blueprint API Reference

> Verified directly from `Source/**/Public/*.h`. Every signature, access flag, and description below matches the actual header declarations.

### `FValidateAllAssetsModule` (`Source/ValidateAllAssets/Public/ValidateAllAssets.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `virtual void StartupModule() override` | C++ (Editor) | IModuleInterface implementation |
| `virtual void ShutdownModule() override` | C++ (Editor) | — |
| `void PluginButtonClicked()` | C++ (Editor) | Editor toolbar/menu commands |
| `void FullRescanButtonClicked()` | C++ (Editor) | — |
| `void ApplyFixupButtonClicked()` | C++ (Editor) | — |
| `static FString NormalizePackagePath(const FString& Path)` | C++ (Editor) | Normalizes a mounted package root path (leading slash, no trailing slash). |
| `static TArray<FString> CollectScanPackagePaths(bool bIncludeProjectPlugins, const TArray<FString>& AdditionalPaths)` | C++ (Editor) | Collects /Game plus optional enabled project-owned content plugins and additional scan paths. |
| `static bool IsProjectOwnedPackagePath(const FString& PackagePath, const TArray<FString>& ValidRoots)` | C++ (Editor) | Returns true when a package path belongs to one of the given mounted roots. |
| `static bool IsAssetExcluded(const FString& PackagePath, const FString& AssetName, const TArray<FString>& ExcludedPaths, const TArray<FString>& ExcludedAssetNames)` | C++ (Editor) | Returns true when a package path or asset name matches any exclusion entry (supports simple wildcards). |
| `static void EvaluateNamingRules(const FString& AssetName, const FString& AssetClass, const FString& PackagePath, EAssetType AssetType, const TArray<FAssetNamingRule>& Rules, bool& bOutMatches, FString& OutSuggestedName, FString& OutMatchedRuleName, EValidationSeverity& OutSeverity, bool& bOutMissingPrefix, bool& bOutMissingSuffix, bool& bOutFailedRegex)` | C++ (Editor) | Evaluates all enabled naming rules against an asset. Exact ClassNameFilter rules take priority over EAssetType rules. Multiple rules for the same type are OR-combined (asset passes if any matching rule passes). |
| `static FString ComputeExpectedAssetName(const FString& AssetName, const FString& ExpectedPrefix, const FString& ExpectedSuffix, bool bCaseSensitive, bool& bOutMissingPrefix, bool& bOutMissingSuffix)` | C++ (Editor) | Computes expected asset name from a single prefix/suffix pair without double-applying. |
| `static TArray<FValidateAllAssetsCycle> DetectCircularDependencies(const TMap<FName, TArray<FName>>& ForwardDependencyGraph, EValidationSeverity Severity, int32* OutVisitedCount = nullptr)` | C++ (Editor) | Cycle-guarded traversal detecting circular package dependency edges (A -> B -> A or A -> A). |
| `static FString GetDefaultCacheFilePath()` | C++ (Editor) | Cache helpers (stored under Saved/ValidateAllAssets/ValidationCache.json by default). |
| `static FString GetDefaultReportFilePath()` | C++ (Editor) | — |
| `static bool LoadValidationCache(const FString& FilePath, TMap<FName, FValidateAllAssetsCacheEntry>& OutCache)` | C++ (Editor) | — |
| `static bool SaveValidationCache(const FString& FilePath, const TMap<FName, FValidateAllAssetsCacheEntry>& Cache)` | C++ (Editor) | — |
| `static bool ClearValidationCache(const FString& FilePath = FString())` | C++ (Editor) | — |
| `static bool WriteReportJson(const FString& FilePath, const FValidateAllAssetsReport& Report)` | C++ (Editor) | — |
| `static FString FormatReportSummary(const FValidateAllAssetsReport& Report)` | C++ (Editor) | Formats a concise human-readable summary of an audit report. |

### `FValidateAllAssetsCommands` (`Source/ValidateAllAssets/Public/ValidateAllAssetsCommands.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `virtual void RegisterCommands() override` | C++ (Editor) | — |

### `FAssetNamingRule` (`Source/ValidateAllAssets/Public/ValidateAllAssetsSettings.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `FString GetEffectiveDefaultPrefix() const` | C++ (Editor) | Returns the effective prefix to use when proposing a rename. |

### `UValidateAllAssetsSettings` (`Source/ValidateAllAssets/Public/ValidateAllAssetsSettings.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `virtual FName GetCategoryName() const override` | C++ (Editor) | — |
| `virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override` | C++ (Editor) | — |
| `void SanitizeAndValidateRules(TArray<FString>* OutWarnings = nullptr)` | C++ (Editor) | Trims whitespace from rules/paths and checks regex syntax. Exposed for headless testing. |
| `static TArray<FAssetNamingRule> BuildDefaultNamingRules()` | C++ (Editor) | Seeds default Unreal naming convention rules. |

### `FValidateAllAssetsStyle` (`Source/ValidateAllAssets/Public/ValidateAllAssetsStyle.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `static void Initialize()` | C++ (Editor) | — |
| `static void Shutdown()` | C++ (Editor) | — |
| `static void ReloadTextures()` | C++ (Editor) | reloads textures used by slate renderer |
| `static FName GetStyleSetName()` | C++ (Editor) | — |
