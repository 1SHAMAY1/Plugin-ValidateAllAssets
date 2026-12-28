# ValidateAllAssets — C++ & Blueprint API Reference

> Part of the nested documentation for **ValidateAllAssets**: [README](../README.md) · [User Guide](USER_GUIDE.md) · [Architecture](ARCHITECTURE.md)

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
