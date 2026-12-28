#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "ValidateAllAssetsSettings.h"
#include "UObject/StrongObjectPtr.h"



class FToolBarBuilder;
class FMenuBuilder;
class UValidateAllAssetsSettings;
class FValidateAllAssetsModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** This function will be bound to Command. */
	void PluginButtonClicked();

	/** Classifies an asset class name into its corresponding EAssetType. */
	static EAssetType GetAssetTypeFromClass(const FString& AssetClass);

	/** Computes expected asset name without double-applying existing prefix/suffix. */
	static FString ComputeExpectedAssetName(
		const FString& AssetName,
		const FString& ExpectedPrefix,
		const FString& ExpectedSuffix,
		bool& bOutMissingPrefix,
		bool& bOutMissingSuffix);

	/** Loads settings from plugin config */
	void LoadSettings();

	const TMap<EAssetType, FString>& GetPrefixMap() const { return AssetTypeToPrefix; }
	const TMap<EAssetType, FString>& GetSuffixMap() const { return AssetTypeToSuffix; }

private:
	/** Registers menus and toolbar buttons */
	void RegisterMenus();

	/** Runs the asset validation check */
	void ValidateAllAssets();

private:
	TSharedPtr<class FUICommandList> PluginCommands;

	/** Editable maps for Asset Type to Prefix & Suffix */
	TMap<EAssetType, FString> AssetTypeToPrefix;
	TMap<EAssetType, FString> AssetTypeToSuffix;

	/** Plugin settings instance */
	TStrongObjectPtr<UValidateAllAssetsSettings> Settings;
};
