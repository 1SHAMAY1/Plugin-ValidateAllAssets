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
- Trigger **Validate All Assets** from the Level Editor toolbar button.
- Audits **`/Game`** and **project-owned `Plugins/`** (`EPluginLoadedFrom::Project` — Engine and Marketplace plugins are excluded so you never receive read-only noise).
- Detects:
  - Corrupt / unloadable assets
  - Broken and missing references
  - Circular dependency chains
  - Leftover `UObjectRedirector` assets
  - Naming convention mismatches (prefix / suffix rules)
- Outputs a structured summary report and saves cache state for subsequent runs.

---

## 4. Configuration & Multi-Convention Naming Rules
Configure rules in **Project Settings → Plugins → Validate All Assets** (`UValidateAllAssetsSettings`):
- Supports **multiple naming rules per asset type** (e.g., allowing both `T_` and `TEX_` prefixes for `UTexture2D`, or different conventions per content folder).
- Toggle individual checks (corrupt assets, redirectors, dependencies, naming rules).
- Configure optional scan paths (automatically normalized and deduplicated).

---

## 5. Incremental Validation Cache
- Enabled by default (`bValidateChangedAssetsOnly = true`).
- Stores asset timestamps and file sizes in `Saved/ValidateAllAssets/ValidationCache.json`.
- Unchanged clean assets are skipped on subsequent audits.
- When an asset changes, its reverse dependents are automatically invalidated and re-audited.

---

## 6. Rename & Redirector Fixup Chaining
- Optional opt-in fixup pass uses batched `IAssetTools` renaming when naming rules are enabled.
- Chains redirector fixups after renaming so hard/soft references stay consistent without leaving stray `UObjectRedirector` assets behind.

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

## Complete C++ API Reference (Extracted from Headers)

> Editor-only C++ plugin — accessed via C++ includes, Editor toolbar, or `UnrealEditor-Cmd.exe` commandlet (no Blueprint UFUNCTION nodes exposed).

### `ValidateAllAssets` (`Source\ValidateAllAssets\Public\ValidateAllAssets.h`)

| Signature | Access |
| :--- | :---: |
| `virtual void StartupModule() override` | C++ |
| `virtual void ShutdownModule() override` | C++ |
| `void PluginButtonClicked()` | C++ |
| `void FullRescanButtonClicked()` | C++ |
| `void ApplyFixupButtonClicked()` | C++ |
| `static FString NormalizePackagePath(const FString& Path)` | C++ |
| `static TArray<FString> CollectScanPackagePaths(bool bIncludeProjectPlugins, const TArray<FString>& AdditionalPaths)` | C++ |
| `static bool IsProjectOwnedPackagePath(const FString& PackagePath, const TArray<FString>& ValidRoots)` | C++ |
| `static FString GetDefaultCacheFilePath()` | C++ |
| `static FString GetDefaultReportFilePath()` | C++ |
| `static bool LoadValidationCache(const FString& FilePath, TMap<FName, FValidateAllAssetsCacheEntry>& OutCache)` | C++ |
| `static bool SaveValidationCache(const FString& FilePath, const TMap<FName, FValidateAllAssetsCacheEntry>& Cache)` | C++ |
| `static bool WriteReportJson(const FString& FilePath, const FValidateAllAssetsReport& Report)` | C++ |
| `static FString FormatReportSummary(const FValidateAllAssetsReport& Report)` | C++ |
| `void RegisterMenus()` | C++ |
| `void LogReportAndNotify(const FValidateAllAssetsReport& Report, const UValidateAllAssetsSettings* InSettings)` | C++ |

### `ValidateAllAssetsCommands` (`Source\ValidateAllAssets\Public\ValidateAllAssetsCommands.h`)

| Signature | Access |
| :--- | :---: |
| `virtual void RegisterCommands() override` | C++ |

### `ValidateAllAssetsSettings` (`Source\ValidateAllAssets\Public\ValidateAllAssetsSettings.h`)

| Signature | Access |
| :--- | :---: |
| `virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override` | C++ |
| `void SanitizeAndValidateRules(TArray<FString>* OutWarnings = nullptr)` | C++ |
| `static TArray<FAssetNamingRule> BuildDefaultNamingRules()` | C++ |

### `ValidateAllAssetsStyle` (`Source\ValidateAllAssets\Public\ValidateAllAssetsStyle.h`)

| Signature | Access |
| :--- | :---: |
| `static void Initialize()` | C++ |
| `static void Shutdown()` | C++ |
| `static void ReloadTextures()` | C++ |
| `static const ISlateStyle& Get()` | C++ |
