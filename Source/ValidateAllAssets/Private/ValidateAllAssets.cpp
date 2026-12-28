#include "ValidateAllAssets.h"
#include "ValidateAllAssetsStyle.h"
#include "ValidateAllAssetsCommands.h"
#include "Misc/App.h"
#include "Misc/MessageDialog.h"
#include "ToolMenus.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/Package.h"
#include "Logging/LogMacros.h"

static const FName ValidateAllAssetsTabName("ValidateAllAssets");

#define LOCTEXT_NAMESPACE "FValidateAllAssetsModule"

void FValidateAllAssetsModule::StartupModule()
{
	FValidateAllAssetsStyle::Initialize();
	FValidateAllAssetsStyle::ReloadTextures();

	FValidateAllAssetsCommands::Register();

	PluginCommands = MakeShareable(new FUICommandList);

	PluginCommands->MapAction(
		FValidateAllAssetsCommands::Get().PluginAction,
		FExecuteAction::CreateRaw(this, &FValidateAllAssetsModule::PluginButtonClicked),
		FCanExecuteAction());

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FValidateAllAssetsModule::RegisterMenus));
}

void FValidateAllAssetsModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	FValidateAllAssetsStyle::Shutdown();
	FValidateAllAssetsCommands::Unregister();
}

void FValidateAllAssetsModule::PluginButtonClicked()
{
	ValidateAllAssets();
}

void FValidateAllAssetsModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
		FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
		Section.AddMenuEntryWithCommandList(FValidateAllAssetsCommands::Get().PluginAction, PluginCommands);
	}

	{
		UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
		FToolMenuSection& Section = ToolbarMenu->FindOrAddSection("PluginTools");
		FToolMenuEntry& Entry = Section.AddEntry(FToolMenuEntry::InitToolBarButton(FValidateAllAssetsCommands::Get().PluginAction));
		Entry.SetCommandList(PluginCommands);
	}
}

FString FValidateAllAssetsModule::ComputeExpectedAssetName(
	const FString& AssetName,
	const FString& ExpectedPrefix,
	const FString& ExpectedSuffix,
	bool& bOutMissingPrefix,
	bool& bOutMissingSuffix)
{
	bOutMissingPrefix = !ExpectedPrefix.IsEmpty() && !AssetName.StartsWith(ExpectedPrefix);
	bOutMissingSuffix = !ExpectedSuffix.IsEmpty() && !AssetName.EndsWith(ExpectedSuffix);

	FString NewAssetName = AssetName;
	if (bOutMissingPrefix)
	{
		NewAssetName = ExpectedPrefix + NewAssetName;
	}
	if (bOutMissingSuffix)
	{
		NewAssetName += ExpectedSuffix;
	}

	return NewAssetName;
}

void FValidateAllAssetsModule::ValidateAllAssets()
{
	LoadSettings();

	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	TArray<FAssetData> AssetList;

	FARFilter Filter;
	Filter.PackagePaths.Add("/Game");
	Filter.bRecursivePaths = true;

	AssetRegistry.GetAssets(Filter, AssetList);

	int32 MissingReferences = 0;
	int32 ValidAssets = 0;
	int32 MissingPrefixes = 0;
	int32 MissingSuffixes = 0;
	int32 FixedPrefixes = 0;
	int32 FixedSuffixes = 0;

	for (const FAssetData& Asset : AssetList)
	{
		UObject* LoadedAsset = Asset.GetAsset();
		if (!LoadedAsset)
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to load asset: %s"), *Asset.GetObjectPathString());
			MissingReferences++;
			continue;
		}

		const FString AssetName = Asset.AssetName.ToString();
		const FString AssetClass = Asset.AssetClassPath.GetAssetName().ToString();
		const EAssetType AssetType = GetAssetTypeFromClass(AssetClass);

		const FString ExpectedPrefix = AssetTypeToPrefix.Contains(AssetType) ? AssetTypeToPrefix[AssetType] : TEXT("");
		const FString ExpectedSuffix = AssetTypeToSuffix.Contains(AssetType) ? AssetTypeToSuffix[AssetType] : TEXT("");

		bool bMissingPrefix = false;
		bool bMissingSuffix = false;
		const FString NewAssetName = ComputeExpectedAssetName(AssetName, ExpectedPrefix, ExpectedSuffix, bMissingPrefix, bMissingSuffix);

		if (bMissingPrefix)
		{
			MissingPrefixes++;
		}
		if (bMissingSuffix)
		{
			MissingSuffixes++;
		}

		if (NewAssetName != AssetName)
		{
			const FString PackagePath = Asset.PackagePath.ToString();
			const FSoftObjectPath TargetObjectPath(FString::Printf(TEXT("%s/%s.%s"), *PackagePath, *NewAssetName, *NewAssetName));
			if (AssetRegistry.GetAssetByObjectPath(TargetObjectPath).IsValid())
			{
				UE_LOG(LogTemp, Warning, TEXT("Skipping rename for %s -> %s: target asset already exists at %s"),
					*AssetName, *NewAssetName, *TargetObjectPath.ToString());
			}
			else
			{
				TArray<FAssetRenameData> AssetsToRename;
				AssetsToRename.Emplace(LoadedAsset, PackagePath, NewAssetName);
				if (AssetTools.RenameAssets(AssetsToRename))
				{
					if (bMissingPrefix)
					{
						FixedPrefixes++;
					}
					if (bMissingSuffix)
					{
						FixedSuffixes++;
					}
					UE_LOG(LogTemp, Log, TEXT("Renamed asset: %s -> %s"), *AssetName, *NewAssetName);
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Failed to rename asset: %s -> %s"), *AssetName, *NewAssetName);
				}
			}
		}

		ValidAssets++;
	}

	const FString ResultMessage = FString::Printf(
		TEXT("Asset validation complete.\nValid Assets: %d\nMissing References: %d\n")
		TEXT("Missing Prefixes: %d (Fixed: %d)\nMissing Suffixes: %d (Fixed: %d)"),
		ValidAssets, MissingReferences, MissingPrefixes, FixedPrefixes, MissingSuffixes, FixedSuffixes
	);

	UE_LOG(LogTemp, Log, TEXT("%s"), *ResultMessage);
	if (!FApp::IsUnattended() && !GIsAutomationTesting)
	{
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(ResultMessage));
	}
}

EAssetType FValidateAllAssetsModule::GetAssetTypeFromClass(const FString& AssetClass)
{
	// Check Anim before Blueprint so AnimBlueprint is classified as Animation, not BP.
	if (AssetClass.Contains(TEXT("Anim"))) return EAssetType::Animation;
	if (AssetClass.Contains(TEXT("Blueprint"))) return EAssetType::BP;
	if (AssetClass.Contains(TEXT("MaterialInstance")) || AssetClass.Contains(TEXT("Material"))) return EAssetType::Material;
	if (AssetClass.Contains(TEXT("StaticMesh"))) return EAssetType::StaticMesh;
	if (AssetClass.Contains(TEXT("SkeletalMesh"))) return EAssetType::SkeletalMesh;
	if (AssetClass.Contains(TEXT("Texture"))) return EAssetType::Texture;
	if (AssetClass.Contains(TEXT("Sound"))) return EAssetType::Sound;
	if (AssetClass.Contains(TEXT("Niagara"))) return EAssetType::Niagara;
	if (AssetClass.Contains(TEXT("Particle"))) return EAssetType::Particle;
	if (AssetClass.Contains(TEXT("Struct"))) return EAssetType::Structure;
	if (AssetClass.Contains(TEXT("Enum"))) return EAssetType::Enum;

	return EAssetType::Other;
}

void FValidateAllAssetsModule::LoadSettings()
{
	const UValidateAllAssetsSettings* LocSettings = GetDefault<UValidateAllAssetsSettings>();
	if (!LocSettings)
	{
		return;
	}

	AssetTypeToPrefix = LocSettings->AssetTypeToPrefix;
	AssetTypeToSuffix = LocSettings->AssetTypeToSuffix;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FValidateAllAssetsModule, ValidateAllAssets)
