#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ValidateAllAssets.h"
#include "ValidateAllAssetsSettings.h"
#include "Modules/ModuleManager.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsClassificationTest,
	"ValidateAllAssets.Classification.PrecedenceOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsClassificationTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("AnimBlueprint classifies as Animation (not BP)"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("AnimBlueprint")), EAssetType::Animation);
	TestEqual(TEXT("Blueprint classifies as BP"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("Blueprint")), EAssetType::BP);
	TestEqual(TEXT("StaticMesh classifies as StaticMesh"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("StaticMesh")), EAssetType::StaticMesh);
	TestEqual(TEXT("SkeletalMesh classifies as SkeletalMesh"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("SkeletalMesh")), EAssetType::SkeletalMesh);
	TestEqual(TEXT("NiagaraSystem classifies as Niagara"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("NiagaraSystem")), EAssetType::Niagara);
	TestEqual(TEXT("MaterialInstanceConstant classifies as Material"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("MaterialInstanceConstant")), EAssetType::Material);
	TestEqual(TEXT("SoundWave classifies as Sound"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("SoundWave")), EAssetType::Sound);
	TestEqual(TEXT("UnknownClass classifies as Other"),
		FValidateAllAssetsModule::GetAssetTypeFromClass(TEXT("UnknownClass")), EAssetType::Other);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsNamingTest,
	"ValidateAllAssets.Naming.LoadSettingsAndNoDoublePrefix",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsNamingTest::RunTest(const FString& Parameters)
{
	UValidateAllAssetsSettings* MutableSettings = GetMutableDefault<UValidateAllAssetsSettings>();
	TestNotNull(TEXT("ValidateAllAssetsSettings default object exists"), MutableSettings);
	if (!MutableSettings)
	{
		return false;
	}

	const TMap<EAssetType, FString> SavedPrefixes = MutableSettings->AssetTypeToPrefix;
	const TMap<EAssetType, FString> SavedSuffixes = MutableSettings->AssetTypeToSuffix;

	MutableSettings->AssetTypeToPrefix.Empty();
	MutableSettings->AssetTypeToSuffix.Empty();
	MutableSettings->AssetTypeToPrefix.Add(EAssetType::StaticMesh, TEXT("SM_"));
	MutableSettings->AssetTypeToPrefix.Add(EAssetType::Material, TEXT("M_"));
	MutableSettings->AssetTypeToSuffix.Add(EAssetType::Material, TEXT("_Inst"));

	FValidateAllAssetsModule& Module = FModuleManager::LoadModuleChecked<FValidateAllAssetsModule>(TEXT("ValidateAllAssets"));
	Module.LoadSettings();

	const FString* SMPrefix = Module.GetPrefixMap().Find(EAssetType::StaticMesh);
	const FString* MatPrefix = Module.GetPrefixMap().Find(EAssetType::Material);
	const FString* MatSuffix = Module.GetSuffixMap().Find(EAssetType::Material);

	TestTrue(TEXT("LoadSettings populated StaticMesh prefix"), SMPrefix && *SMPrefix == TEXT("SM_"));
	TestTrue(TEXT("LoadSettings populated Material prefix"), MatPrefix && *MatPrefix == TEXT("M_"));
	TestTrue(TEXT("LoadSettings populated Material suffix"), MatSuffix && *MatSuffix == TEXT("_Inst"));

	bool bMissingPrefix = false;
	bool bMissingSuffix = false;

	const FString RockResult = FValidateAllAssetsModule::ComputeExpectedAssetName(
		TEXT("Rock"), TEXT("SM_"), TEXT(""), bMissingPrefix, bMissingSuffix);
	TestEqual(TEXT("Rock -> SM_Rock"), RockResult, FString(TEXT("SM_Rock")));
	TestTrue(TEXT("Rock flagged missing prefix"), bMissingPrefix);
	TestFalse(TEXT("Rock not flagged missing suffix"), bMissingSuffix);

	const FString PrefixedRockResult = FValidateAllAssetsModule::ComputeExpectedAssetName(
		TEXT("SM_Rock"), TEXT("SM_"), TEXT(""), bMissingPrefix, bMissingSuffix);
	TestEqual(TEXT("SM_Rock unchanged"), PrefixedRockResult, FString(TEXT("SM_Rock")));
	TestFalse(TEXT("SM_Rock not flagged missing prefix"), bMissingPrefix);

	const FString MatResult = FValidateAllAssetsModule::ComputeExpectedAssetName(
		TEXT("Mat"), TEXT("M_"), TEXT("_Inst"), bMissingPrefix, bMissingSuffix);
	TestEqual(TEXT("Mat -> M_Mat_Inst"), MatResult, FString(TEXT("M_Mat_Inst")));
	TestTrue(TEXT("Mat flagged missing prefix"), bMissingPrefix);
	TestTrue(TEXT("Mat flagged missing suffix"), bMissingSuffix);

	const FString FullMatResult = FValidateAllAssetsModule::ComputeExpectedAssetName(
		TEXT("M_Mat_Inst"), TEXT("M_"), TEXT("_Inst"), bMissingPrefix, bMissingSuffix);
	TestEqual(TEXT("M_Mat_Inst unchanged"), FullMatResult, FString(TEXT("M_Mat_Inst")));
	TestFalse(TEXT("M_Mat_Inst not flagged missing prefix"), bMissingPrefix);
	TestFalse(TEXT("M_Mat_Inst not flagged missing suffix"), bMissingSuffix);

	// Restore original settings in memory.
	MutableSettings->AssetTypeToPrefix = SavedPrefixes;
	MutableSettings->AssetTypeToSuffix = SavedSuffixes;
	Module.LoadSettings();

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsSettingsTrimTest,
	"ValidateAllAssets.Settings.TrimExceedingEnumCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsSettingsTrimTest::RunTest(const FString& Parameters)
{
	UValidateAllAssetsSettings* TestSettings = NewObject<UValidateAllAssetsSettings>();
	TestNotNull(TEXT("Transient settings created"), TestSettings);
	if (!TestSettings)
	{
		return false;
	}

	const UEnum* AssetTypeEnum = StaticEnum<EAssetType>();
	const int32 MaxEnumCount = AssetTypeEnum->NumEnums() - 1;

	for (int32 i = 0; i < MaxEnumCount; ++i)
	{
		const EAssetType Key = static_cast<EAssetType>(i);
		TestSettings->AssetTypeToPrefix.Add(Key, FString::Printf(TEXT("P%d_"), i));
		TestSettings->AssetTypeToSuffix.Add(Key, FString::Printf(TEXT("_S%d"), i));
	}
	// Inject an out-of-range key exceeding valid enum count.
	TestSettings->AssetTypeToPrefix.Add(static_cast<EAssetType>(250), TEXT("BAD_"));
	TestSettings->AssetTypeToSuffix.Add(static_cast<EAssetType>(250), TEXT("_BAD"));

	FPropertyChangedEvent Event(nullptr);
	TestSettings->PostEditChangeProperty(Event);

	TestTrue(TEXT("AssetTypeToPrefix trimmed to <= MaxEnumCount"), TestSettings->AssetTypeToPrefix.Num() <= MaxEnumCount);
	TestTrue(TEXT("AssetTypeToSuffix trimmed to <= MaxEnumCount"), TestSettings->AssetTypeToSuffix.Num() <= MaxEnumCount);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
