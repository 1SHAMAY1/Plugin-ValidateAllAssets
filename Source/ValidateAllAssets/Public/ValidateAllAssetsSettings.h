// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ValidateAllAssetsSettings.generated.h"

UENUM(BlueprintType)
enum class EAssetType : uint8
{
	BP             UMETA(DisplayName = "Blueprint"),
	Material       UMETA(DisplayName = "Material"),
	Animation      UMETA(DisplayName = "Animation"),
	StaticMesh     UMETA(DisplayName = "Static Mesh"),
	SkeletalMesh   UMETA(DisplayName = "Skeletal Mesh"),
	Texture        UMETA(DisplayName = "Texture"),
	Sound          UMETA(DisplayName = "Sound"),
	Particle       UMETA(DisplayName = "Particle System"),
	Niagara        UMETA(DisplayName = "Niagara System"),
	Structure      UMETA(DisplayName = "Structure"),
	Enum           UMETA(DisplayName = "Enum"),
	Other          UMETA(DisplayName = "Other")
};

UENUM(BlueprintType)
enum class EValidationSeverity : uint8
{
	Info    UMETA(DisplayName = "Info"),
	Warning UMETA(DisplayName = "Warning"),
	Error   UMETA(DisplayName = "Error")
};

USTRUCT(BlueprintType)
struct VALIDATEALLASSETS_API FAssetNamingRule
{
	GENERATED_BODY()

	/** Toggle this rule without removing it from Project Settings. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	bool bEnabled = true;

	/** Human-readable name shown in the Project Settings list. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	FString RuleName;

	/** Asset category this rule applies to. Multiple rules can share the same EAssetType. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	EAssetType AssetType = EAssetType::Other;

	/** Optional exact class name filter (e.g. MaterialInstanceConstant, WidgetBlueprint). Evaluated before EAssetType fallback. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	FString ClassNameFilter;

	/** Optional mounted package path restriction (e.g. /Game/Characters). Empty applies to all scanned paths. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	FString FolderPathFilter;

	/** Any one of these prefixes satisfies the rule. Empty disables prefix validation. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	TArray<FString> AllowedPrefixes;

	/** Any one of these suffixes satisfies the rule. Empty disables suffix validation. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	TArray<FString> AllowedSuffixes;

	/** Prefix applied when generating a suggested rename. Falls back to AllowedPrefixes[0] when empty. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	FString DefaultPrefix;

	/** Optional suffix applied when generating a suggested rename. Empty avoids forcing a suffix. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	FString DefaultSuffix;

	/** Whether prefix/suffix matching is case-sensitive. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	bool bCaseSensitive = true;

	/** Optional regular expression that the full asset name must match (uses FRegexPattern). Empty disables regex check. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	FString OptionalRegexPattern;

	/** Diagnostic severity reported when an asset violates this rule. */
	UPROPERTY(EditAnywhere, Config, Category = "Rule")
	EValidationSeverity Severity = EValidationSeverity::Warning;

	/** Returns the effective prefix to use when proposing a rename. */
	FString GetEffectiveDefaultPrefix() const
	{
		if (!DefaultPrefix.IsEmpty())
		{
			return DefaultPrefix;
		}
		return AllowedPrefixes.Num() > 0 ? AllowedPrefixes[0] : FString();
	}
};

UCLASS(Config = Editor, DefaultConfig, meta = (DisplayName = "Validate All Assets"))
class VALIDATEALLASSETS_API UValidateAllAssetsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UValidateAllAssetsSettings();

	/** Naming convention rules. Multiple rules may target the same EAssetType; exact ClassNameFilter rules take priority. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Rules", meta = (TitleProperty = "RuleName"))
	TArray<FAssetNamingRule> NamingRules;

	/** Include enabled project-owned plugins (EPluginLoadedFrom::Project) that can contain content. Never scans /Engine or read-only Marketplace plugins. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Scope")
	bool bScanProjectPlugins = true;

	/** Additional mounted package roots to include in validation (normalized and deduplicated). */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Scope")
	TArray<FString> AdditionalScanPaths;

	/** Package path prefixes to skip during validation (e.g. /Game/Developers, /Game/ThirdParty). */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Scope")
	TArray<FString> ExcludedPaths;

	/** Exact asset names (or simple * wildcards) ignored by validation. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Scope")
	TArray<FString> ExcludedAssetNames;

	/** When enabled, skips unchanged clean assets using the saved cache manifest while still re-validating modified assets and their reverse dependents. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Performance")
	bool bValidateChangedAssetsOnly = true;

	/** Check for unloadable or corrupt assets. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks")
	bool bCheckCorruptAssets = true;

	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks", meta = (EditCondition = "bCheckCorruptAssets"))
	EValidationSeverity CorruptAssetSeverity = EValidationSeverity::Error;

	/** Check for package dependencies pointing to missing project-owned assets. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks")
	bool bCheckBrokenDependencies = true;

	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks", meta = (EditCondition = "bCheckBrokenDependencies"))
	EValidationSeverity BrokenDependencySeverity = EValidationSeverity::Error;

	/** Check for circular package dependencies using cycle-guarded traversal. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks")
	bool bCheckCircularDependencies = true;

	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks", meta = (EditCondition = "bCheckCircularDependencies"))
	EValidationSeverity CircularDependencySeverity = EValidationSeverity::Warning;

	/** Check for leftover UObjectRedirector assets that should be cleaned up. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks")
	bool bCheckRedirectors = true;

	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks", meta = (EditCondition = "bCheckRedirectors"))
	EValidationSeverity RedirectorSeverity = EValidationSeverity::Warning;

	/** Check asset names against enabled NamingRules. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Checks")
	bool bCheckNamingConventions = true;

	/** When true, automatically renames non-compliant assets during validation. When false, validation is read-only until Apply Naming & Fixup Redirectors is clicked. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Fixup")
	bool bAllowAutoRename = false;

	/** When applying fixes, chain-update all referencers and fix up redirectors via IAssetTools::FixupReferencers. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Fixup")
	bool bChainDependenciesOnFix = true;

	/** Write a structured JSON audit report to Saved/ValidateAllAssets/LatestReport.json. */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Output")
	bool bWriteReportFile = false;

	/** Show a modal summary dialog in interactive Editor sessions (always suppressed when unattended or during automation tests). */
	UPROPERTY(EditAnywhere, Config, Category = "Validation|Output")
	bool bShowSummaryDialog = true;

	virtual FName GetCategoryName() const override { return TEXT("Editor"); }
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	/** Trims whitespace from rules/paths and checks regex syntax. Exposed for headless testing. */
	void SanitizeAndValidateRules(TArray<FString>* OutWarnings = nullptr);

	/** Seeds default Unreal naming convention rules. */
	static TArray<FAssetNamingRule> BuildDefaultNamingRules();
};
