// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "ValidateAllAssetsSettings.h"

DECLARE_LOG_CATEGORY_EXTERN(LogValidateAllAssets, Log, All);

struct VALIDATEALLASSETS_API FValidateAllAssetsCacheEntry
{
	int64 FileTimestampTicks = 0;
	int64 FileSizeBytes = 0;
	bool bWasClean = true;
};

struct VALIDATEALLASSETS_API FValidateAllAssetsNamingMismatch
{
	FString ObjectPath;
	FString PackagePath;
	FString AssetName;
	FString SuggestedName;
	FString RuleName;
	EAssetType AssetType = EAssetType::Other;
	EValidationSeverity Severity = EValidationSeverity::Warning;
	bool bMissingPrefix = false;
	bool bMissingSuffix = false;
	bool bFailedRegex = false;
};

struct VALIDATEALLASSETS_API FValidateAllAssetsBrokenDependency
{
	FString SourceObjectPath;
	FString MissingDependencyPackage;
	EValidationSeverity Severity = EValidationSeverity::Error;
};

struct VALIDATEALLASSETS_API FValidateAllAssetsCycle
{
	FName SourcePackage;
	FName TargetPackage;
	EValidationSeverity Severity = EValidationSeverity::Warning;
};

struct VALIDATEALLASSETS_API FValidateAllAssetsReport
{
	TArray<FString> ScannedPaths;
	int32 TotalAssetsInScope = 0;
	int32 AssetsScanned = 0;
	int32 AssetsSkippedByCache = 0;
	int32 ValidAssets = 0;
	TArray<FString> CorruptAssets;
	TArray<FValidateAllAssetsBrokenDependency> BrokenDependencies;
	TArray<FValidateAllAssetsCycle> CircularDependencies;
	TArray<FString> RedirectorAssets;
	TArray<FValidateAllAssetsNamingMismatch> NamingMismatches;
	int32 AppliedRenames = 0;
	int32 SkippedCollisions = 0;
	int32 FixedRedirectors = 0;
};

class VALIDATEALLASSETS_API FValidateAllAssetsModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Editor toolbar/menu commands */
	void PluginButtonClicked();
	void FullRescanButtonClicked();
	void ApplyFixupButtonClicked();

	/** Classifies an asset class name into its corresponding EAssetType. */
	static EAssetType GetAssetTypeFromClass(const FString& AssetClass);

	/** Normalizes a mounted package root path (leading slash, no trailing slash). */
	static FString NormalizePackagePath(const FString& Path);

	/** Collects /Game plus optional enabled project-owned content plugins and additional scan paths. */
	static TArray<FString> CollectScanPackagePaths(bool bIncludeProjectPlugins, const TArray<FString>& AdditionalPaths);

	/** Returns true when a package path belongs to one of the given mounted roots. */
	static bool IsProjectOwnedPackagePath(const FString& PackagePath, const TArray<FString>& ValidRoots);

	/** Returns true when a package path or asset name matches any exclusion entry (supports simple * wildcards). */
	static bool IsAssetExcluded(
		const FString& PackagePath,
		const FString& AssetName,
		const TArray<FString>& ExcludedPaths,
		const TArray<FString>& ExcludedAssetNames);

	/**
	 * Evaluates all enabled naming rules against an asset.
	 * Exact ClassNameFilter rules take priority over EAssetType rules.
	 * Multiple rules for the same type are OR-combined (asset passes if any matching rule passes).
	 */
	static void EvaluateNamingRules(
		const FString& AssetName,
		const FString& AssetClass,
		const FString& PackagePath,
		EAssetType AssetType,
		const TArray<FAssetNamingRule>& Rules,
		bool& bOutMatches,
		FString& OutSuggestedName,
		FString& OutMatchedRuleName,
		EValidationSeverity& OutSeverity,
		bool& bOutMissingPrefix,
		bool& bOutMissingSuffix,
		bool& bOutFailedRegex);

	/** Computes expected asset name from a single prefix/suffix pair without double-applying. */
	static FString ComputeExpectedAssetName(
		const FString& AssetName,
		const FString& ExpectedPrefix,
		const FString& ExpectedSuffix,
		bool bCaseSensitive,
		bool& bOutMissingPrefix,
		bool& bOutMissingSuffix);

	/**
	 * Cycle-guarded BFS collecting changed packages plus all transitive reverse referencers.
	 * Returns the unique set of packages requiring validation and outputs total BFS node visits.
	 */
	static TSet<FName> FilterChangedAssetsWithDependents(
		const TArray<FName>& CandidatePackages,
		const TMap<FName, FValidateAllAssetsCacheEntry>& CurrentStats,
		const TMap<FName, FValidateAllAssetsCacheEntry>& CachedStats,
		const TMap<FName, TArray<FName>>& ReverseDependencyGraph,
		int32* OutVisitedCount = nullptr);

	/** Cycle-guarded traversal detecting circular package dependency edges (A -> B -> A or A -> A). */
	static TArray<FValidateAllAssetsCycle> DetectCircularDependencies(
		const TMap<FName, TArray<FName>>& ForwardDependencyGraph,
		EValidationSeverity Severity,
		int32* OutVisitedCount = nullptr);

	/** Cache helpers (stored under Saved/ValidateAllAssets/ValidationCache.json by default). */
	static FString GetDefaultCacheFilePath();
	static FString GetDefaultReportFilePath();
	static bool LoadValidationCache(const FString& FilePath, TMap<FName, FValidateAllAssetsCacheEntry>& OutCache);
	static bool SaveValidationCache(const FString& FilePath, const TMap<FName, FValidateAllAssetsCacheEntry>& Cache);
	static bool ClearValidationCache(const FString& FilePath = FString());
	static bool WriteReportJson(const FString& FilePath, const FValidateAllAssetsReport& Report);

	/** Runs validation using the provided settings object. Strictly read-only unless Settings->bAllowAutoRename is true. */
	FValidateAllAssetsReport RunAudit(
		const UValidateAllAssetsSettings* InSettings,
		bool bForceFullRescan = false,
		const FString& CachePathOverride = FString());

	/** Batches safe renames for reported mismatches and chains IAssetTools::FixupReferencers for redirectors. */
	FValidateAllAssetsReport ApplyNamingAndChainupFix(
		const FValidateAllAssetsReport& AuditReport,
		bool bChainFixupRedirectors = true);

	/** Formats a concise human-readable summary of an audit report. */
	static FString FormatReportSummary(const FValidateAllAssetsReport& Report);

private:
	void RegisterMenus();
	void LogReportAndNotify(const FValidateAllAssetsReport& Report, const UValidateAllAssetsSettings* InSettings);

private:
	TSharedPtr<class FUICommandList> PluginCommands;
};
