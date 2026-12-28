// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ValidateAllAssets.h"
#include "ValidateAllAssetsSettings.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/Package.h"

namespace
{
	FAssetNamingRule MakeTestRule(
		const FString& Name,
		EAssetType Type,
		const FString& ClassFilter,
		const FString& FolderFilter,
		TArray<FString> Prefixes,
		TArray<FString> Suffixes = {},
		const FString& DefaultPrefix = FString(),
		const FString& DefaultSuffix = FString(),
		bool bCaseSensitive = true,
		const FString& Regex = FString(),
		bool bEnabled = true,
		EValidationSeverity Severity = EValidationSeverity::Warning)
	{
		FAssetNamingRule Rule;
		Rule.bEnabled = bEnabled;
		Rule.RuleName = Name;
		Rule.AssetType = Type;
		Rule.ClassNameFilter = ClassFilter;
		Rule.FolderPathFilter = FolderFilter;
		Rule.AllowedPrefixes = MoveTemp(Prefixes);
		Rule.AllowedSuffixes = MoveTemp(Suffixes);
		Rule.DefaultPrefix = DefaultPrefix;
		Rule.DefaultSuffix = DefaultSuffix;
		Rule.bCaseSensitive = bCaseSensitive;
		Rule.OptionalRegexPattern = Regex;
		Rule.Severity = Severity;
		return Rule;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsClassificationTest,
	"ValidateAllAssets.Classification.PrecedenceOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsClassificationTest::RunTest(const FString& Parameters)
{
	struct FClassCase
	{
		const TCHAR* ClassName;
		EAssetType ExpectedType;
	};

	const TArray<FClassCase> Cases = {
		{ TEXT("AnimBlueprint"), EAssetType::Animation },
		{ TEXT("Blueprint"), EAssetType::BP },
		{ TEXT("StaticMesh"), EAssetType::StaticMesh },
		{ TEXT("SkeletalMesh"), EAssetType::SkeletalMesh },
		{ TEXT("NiagaraSystem"), EAssetType::Niagara },
		{ TEXT("MaterialInstanceConstant"), EAssetType::Material },
		{ TEXT("SoundWave"), EAssetType::Sound },
		{ TEXT("UnknownCustomAssetClass"), EAssetType::Other }
	};

	for (const FClassCase& Case : Cases)
	{
		TestEqual(
			FString::Printf(TEXT("Class '%s' classification"), Case.ClassName),
			FValidateAllAssetsModule::GetAssetTypeFromClass(Case.ClassName),
			Case.ExpectedType);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsDefaultRulesTest,
	"ValidateAllAssets.Settings.DefaultRulesAndRegexValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsDefaultRulesTest::RunTest(const FString& Parameters)
{
	UValidateAllAssetsSettings* Settings = NewObject<UValidateAllAssetsSettings>();
	TestNotNull(TEXT("Transient settings created"), Settings);
	if (!Settings)
	{
		return false;
	}

	TestTrue(TEXT("bValidateChangedAssetsOnly defaults to true"), Settings->bValidateChangedAssetsOnly);
	TestTrue(TEXT("bScanProjectPlugins defaults to true"), Settings->bScanProjectPlugins);
	TestFalse(TEXT("bAllowAutoRename defaults to false (safe audit)"), Settings->bAllowAutoRename);
	TestTrue(TEXT("Default NamingRules seeded"), Settings->NamingRules.Num() > 0);

	// Verify every seeded rule has a readable name and at least one prefix or suffix.
	for (const FAssetNamingRule& Rule : Settings->NamingRules)
	{
		TestFalse(TEXT("Seeded rule has RuleName"), Rule.RuleName.IsEmpty());
		TestTrue(
			FString::Printf(TEXT("Rule '%s' defines a prefix or suffix"), *Rule.RuleName),
			Rule.AllowedPrefixes.Num() > 0 || Rule.AllowedSuffixes.Num() > 0);
	}

	// Verify whitespace trimming and invalid regex warning detection.
	Settings->NamingRules.Add(MakeTestRule(
		TEXT("  InvalidRegexRule  "),
		EAssetType::Other,
		TEXT(""),
		TEXT("  Game/Test/  "),
		{ TEXT("  TST_  "), TEXT("   ") },
		{},
		TEXT("  TST_  "),
		TEXT(""),
		true,
		TEXT("^(TST_[0-9]+"))); // Deliberately unclosed group.

	TArray<FString> Warnings;
	Settings->SanitizeAndValidateRules(&Warnings);

	const FAssetNamingRule& AddedRule = Settings->NamingRules.Last();
	TestEqual(TEXT("RuleName trimmed"), AddedRule.RuleName, FString(TEXT("InvalidRegexRule")));
	TestEqual(TEXT("FolderPathFilter normalized"), AddedRule.FolderPathFilter, FString(TEXT("/Game/Test")));
	TestEqual(TEXT("Whitespace prefix removed and kept trimmed"), AddedRule.AllowedPrefixes.Num(), 1);
	TestTrue(TEXT("Invalid regex warning emitted"), Warnings.Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsMultiConventionTest,
	"ValidateAllAssets.Naming.MultipleConventionsAndClassFilter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsMultiConventionTest::RunTest(const FString& Parameters)
{
	const TArray<FAssetNamingRule> Rules = UValidateAllAssetsSettings::BuildDefaultNamingRules();

	auto CheckAsset = [&](const FString& Name, const FString& Class, EAssetType Type,
		bool& bMatches, FString& Suggested, FString& RuleName)
	{
		EValidationSeverity Severity = EValidationSeverity::Info;
		bool bMissP = false, bMissS = false, bFailR = false;
		FValidateAllAssetsModule::EvaluateNamingRules(
			Name, Class, TEXT("/Game/Test"), Type, Rules,
			bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	};

	bool bMatches = false;
	FString Suggested, RuleName;

	// Multiple conventions on EAssetType::Material all pass cleanly.
	for (const TCHAR* ValidMat : { TEXT("M_Base"), TEXT("MI_Instance"), TEXT("MF_Helper") })
	{
		CheckAsset(ValidMat, TEXT("Material"), EAssetType::Material, bMatches, Suggested, RuleName);
		TestTrue(FString::Printf(TEXT("Material '%s' passes multi-convention rule"), ValidMat), bMatches);
	}

	// Exact ClassNameFilter overrides generic Material default prefix.
	CheckAsset(TEXT("Wall"), TEXT("MaterialInstanceConstant"), EAssetType::Material, bMatches, Suggested, RuleName);
	TestFalse(TEXT("Unprefixed MaterialInstanceConstant flagged"), bMatches);
	TestEqual(TEXT("MaterialInstanceConstant suggests MI_ prefix"), Suggested, FString(TEXT("MI_Wall")));

	// Disabled rule is ignored cleanly.
	TArray<FAssetNamingRule> DisabledRules = {
		MakeTestRule(TEXT("DisabledMeshRule"), EAssetType::StaticMesh, TEXT(""), TEXT(""), { TEXT("DISABLED_") }, {}, TEXT(""), TEXT(""), true, TEXT(""), false)
	};
	EValidationSeverity Severity = EValidationSeverity::Info;
	bool bMissP = false, bMissS = false, bFailR = false;
	FValidateAllAssetsModule::EvaluateNamingRules(
		TEXT("Rock"), TEXT("StaticMesh"), TEXT("/Game/Test"), EAssetType::StaticMesh, DisabledRules,
		bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	TestTrue(TEXT("Disabled rule does not flag asset"), bMatches);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsFolderCaseRegexTest,
	"ValidateAllAssets.Naming.FolderFilterCaseAndRegex",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsFolderCaseRegexTest::RunTest(const FString& Parameters)
{
	const FString ScopedFolder = TEXT("/Game/Characters");
	const FString OtherFolder = TEXT("/Game/Props");

	const TArray<FAssetNamingRule> FolderRules = {
		MakeTestRule(TEXT("ScopedCaseSensitive"), EAssetType::StaticMesh, TEXT(""), ScopedFolder, { TEXT("SM_") }, {}, TEXT("SM_"), TEXT(""), true)
	};

	bool bMatches = false, bMissP = false, bMissS = false, bFailR = false;
	FString Suggested, RuleName;
	EValidationSeverity Severity = EValidationSeverity::Info;

	// Outside FolderPathFilter: should not match rule.
	FValidateAllAssetsModule::EvaluateNamingRules(
		TEXT("sm_crate"), TEXT("StaticMesh"), OtherFolder, EAssetType::StaticMesh, FolderRules,
		bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	TestTrue(TEXT("Asset outside FolderPathFilter passes"), bMatches);

	// Inside FolderPathFilter with case sensitivity enabled: lowercase fails.
	FValidateAllAssetsModule::EvaluateNamingRules(
		TEXT("sm_helmet"), TEXT("StaticMesh"), ScopedFolder + TEXT("/Hero"), EAssetType::StaticMesh, FolderRules,
		bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	TestFalse(TEXT("Case-sensitive rule flags lowercase prefix"), bMatches);

	// Case-insensitive rule passes lowercase prefix.
	const TArray<FAssetNamingRule> CaseInsensitiveRules = {
		MakeTestRule(TEXT("CaseInsensitive"), EAssetType::StaticMesh, TEXT(""), ScopedFolder, { TEXT("SM_") }, {}, TEXT("SM_"), TEXT(""), false)
	};
	FValidateAllAssetsModule::EvaluateNamingRules(
		TEXT("sm_helmet"), TEXT("StaticMesh"), ScopedFolder, EAssetType::StaticMesh, CaseInsensitiveRules,
		bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	TestTrue(TEXT("Case-insensitive rule accepts lowercase prefix"), bMatches);

	// Regex rule enforces full-string match.
	const TArray<FAssetNamingRule> RegexRules = {
		MakeTestRule(TEXT("NumberedAsset"), EAssetType::Texture, TEXT(""), TEXT(""), { TEXT("T_") }, {}, TEXT("T_"), TEXT(""), true, TEXT("^T_[A-Za-z]+_[0-9]{2}$"))
	};
	FValidateAllAssetsModule::EvaluateNamingRules(
		TEXT("T_Brick_01"), TEXT("Texture2D"), OtherFolder, EAssetType::Texture, RegexRules,
		bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	TestTrue(TEXT("Regex rule accepts T_Brick_01"), bMatches);

	FValidateAllAssetsModule::EvaluateNamingRules(
		TEXT("T_Brick_One"), TEXT("Texture2D"), OtherFolder, EAssetType::Texture, RegexRules,
		bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	TestFalse(TEXT("Regex rule rejects T_Brick_One"), bMatches);
	TestTrue(TEXT("bFailedRegex flag set"), bFailR);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsScopeTest,
	"ValidateAllAssets.Scope.ProjectPluginsAndExclusions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsScopeTest::RunTest(const FString& Parameters)
{
	const FString ExtraRaw = TEXT("  /Game/Extra///  ");
	const TArray<FString> PathsWithPlugins = FValidateAllAssetsModule::CollectScanPackagePaths(true, { ExtraRaw, TEXT("/Game/Extra") });
	const TArray<FString> PathsWithoutPlugins = FValidateAllAssetsModule::CollectScanPackagePaths(false, {});

	TestTrue(TEXT("Always includes /Game"), PathsWithPlugins.Contains(TEXT("/Game")));
	TestTrue(TEXT("Normalized extra path included"), PathsWithPlugins.Contains(TEXT("/Game/Extra")));
	TestEqual(TEXT("Duplicate extra path deduplicated"),
		PathsWithPlugins.FilterByPredicate([](const FString& P) { return P == TEXT("/Game/Extra"); }).Num(), 1);
	TestFalse(TEXT("Never includes /Engine"), PathsWithPlugins.Contains(TEXT("/Engine")));
	TestEqual(TEXT("Without plugins contains only /Game"), PathsWithoutPlugins.Num(), 1);

	// Dynamically confirm every enabled project content plugin appears in PathsWithPlugins, and non-project ones do not.
	for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPlugins())
	{
		const FString MountedPath = FValidateAllAssetsModule::NormalizePackagePath(Plugin->GetMountedAssetPath());
		if (Plugin->CanContainContent() && Plugin->GetLoadedFrom() == EPluginLoadedFrom::Project)
		{
			TestTrue(FString::Printf(TEXT("Project content plugin '%s' included"), *Plugin->GetName()),
				PathsWithPlugins.Contains(MountedPath));
		}
		else if (Plugin->GetLoadedFrom() == EPluginLoadedFrom::Engine && MountedPath != TEXT("/Game"))
		{
			TestFalse(FString::Printf(TEXT("Engine plugin '%s' excluded"), *Plugin->GetName()),
				PathsWithPlugins.Contains(MountedPath));
		}
	}

	const TArray<FString> ExcludedPaths = { TEXT("/Game/Developers"), TEXT("/Game/ThirdParty/") };
	const TArray<FString> ExcludedNames = { TEXT("IgnoreMe"), TEXT("TMP_*") };
	TestTrue(TEXT("Excluded folder matched"), FValidateAllAssetsModule::IsAssetExcluded(TEXT("/Game/Developers/Bob"), TEXT("SM_Box"), ExcludedPaths, ExcludedNames));
	TestTrue(TEXT("Excluded wildcard name matched"), FValidateAllAssetsModule::IsAssetExcluded(TEXT("/Game/Props"), TEXT("TMP_Scratch"), ExcludedPaths, ExcludedNames));
	TestFalse(TEXT("Normal asset not excluded"), FValidateAllAssetsModule::IsAssetExcluded(TEXT("/Game/Props"), TEXT("SM_Chair"), ExcludedPaths, ExcludedNames));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsEdgeNamingTest,
	"ValidateAllAssets.Edge.EmptyRulesNoDoublePrefixAndCollision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsEdgeNamingTest::RunTest(const FString& Parameters)
{
	// Empty rules pass cleanly without altering name.
	const TArray<FAssetNamingRule> EmptyConstraints = {
		MakeTestRule(TEXT("OpenRule"), EAssetType::StaticMesh, TEXT(""), TEXT(""), {}, {})
	};
	bool bMatches = false, bMissP = false, bMissS = false, bFailR = false;
	FString Suggested, RuleName;
	EValidationSeverity Severity = EValidationSeverity::Info;

	FValidateAllAssetsModule::EvaluateNamingRules(
		TEXT("AnythingAtAll"), TEXT("StaticMesh"), TEXT("/Game"), EAssetType::StaticMesh, EmptyConstraints,
		bMatches, Suggested, RuleName, Severity, bMissP, bMissS, bFailR);
	TestTrue(TEXT("Empty prefix/suffix rule passes"), bMatches);

	// No double-prefixing or double-suffixing.
	const FString Result1 = FValidateAllAssetsModule::ComputeExpectedAssetName(
		TEXT("SM_Rock_LOD0"), TEXT("SM_"), TEXT("_LOD0"), true, bMissP, bMissS);
	TestEqual(TEXT("Already compliant name unchanged"), Result1, FString(TEXT("SM_Rock_LOD0")));
	TestFalse(TEXT("No missing prefix"), bMissP);
	TestFalse(TEXT("No missing suffix"), bMissS);

	const FString Result2 = FValidateAllAssetsModule::ComputeExpectedAssetName(
		TEXT("Rock"), TEXT("SM_"), TEXT("_LOD0"), true, bMissP, bMissS);
	TestEqual(TEXT("Prefix and suffix applied once"), Result2, FString(TEXT("SM_Rock_LOD0")));
	TestTrue(TEXT("Missing prefix flagged"), bMissP);
	TestTrue(TEXT("Missing suffix flagged"), bMissS);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsEdgeCyclesTest,
	"ValidateAllAssets.Edge.CircularAndSelfDependencyTermination",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsEdgeCyclesTest::RunTest(const FString& Parameters)
{
	const FName NodeA(TEXT("/Game/Cycle/A"));
	const FName NodeB(TEXT("/Game/Cycle/B"));
	const FName NodeSelf(TEXT("/Game/Cycle/Self"));

	TMap<FName, TArray<FName>> Graph;
	Graph.Add(NodeA, { NodeB });
	Graph.Add(NodeB, { NodeA });
	Graph.Add(NodeSelf, { NodeSelf });

	int32 VisitedCount = 0;
	const TArray<FValidateAllAssetsCycle> Cycles = FValidateAllAssetsModule::DetectCircularDependencies(
		Graph, EValidationSeverity::Error, &VisitedCount);

	TestEqual(TEXT("Every unique node visited exactly once"), VisitedCount, Graph.Num());
	TestTrue(TEXT("Both mutual and self-reference cycles detected"), Cycles.Num() >= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsReadOnlyAndRedirectorTest,
	"ValidateAllAssets.Audit.ReadOnlyVsAutoRenameAndRedirectors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsReadOnlyAndRedirectorTest::RunTest(const FString& Parameters)
{
	// Unique temp path so tests never touch real project assets.
	const FString UniqueToken = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString TempMount = FString::Printf(TEXT("/Game/__ValidateAllAssetsTest_%s"), *UniqueToken);
	const FString TempCachePath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ValidateAllAssets"),
		FString::Printf(TEXT("TestCache_%s.json"), *UniqueToken));

	const FString AssetName = TEXT("NonCompliantObj");
	const FString PackageName = TempMount + TEXT("/") + AssetName;
	UPackage* TempPkg = CreatePackage(*PackageName);
	UObjectRedirector* Redirector = NewObject<UObjectRedirector>(TempPkg, *AssetName, RF_Public | RF_Standalone);
	FAssetRegistryModule::AssetCreated(Redirector);

	UValidateAllAssetsSettings* Settings = NewObject<UValidateAllAssetsSettings>();
	Settings->bScanProjectPlugins = false;
	Settings->bValidateChangedAssetsOnly = false;
	Settings->bCheckCorruptAssets = false;
	Settings->bCheckBrokenDependencies = false;
	Settings->bCheckCircularDependencies = false;
	Settings->bCheckRedirectors = true;
	Settings->bCheckNamingConventions = true;
	Settings->bAllowAutoRename = false;
	Settings->bShowSummaryDialog = false;
	Settings->bWriteReportFile = false;

	FValidateAllAssetsModule& Module = FModuleManager::LoadModuleChecked<FValidateAllAssetsModule>(TEXT("ValidateAllAssets"));
	const FValidateAllAssetsReport Report = Module.RunAudit(Settings, true, TempCachePath);

	// Verify read-only mode detected the redirector and left its name untouched.
	const bool bFoundRedirector = Report.RedirectorAssets.ContainsByPredicate([&](const FString& Path)
	{
		return Path.Contains(UniqueToken);
	});
	TestTrue(TEXT("Redirector detected in audit report"), bFoundRedirector);
	TestEqual(TEXT("Read-only audit performed zero renames"), Report.AppliedRenames, 0);
	TestEqual(TEXT("Asset name unchanged after read-only audit"), Redirector->GetName(), AssetName);

	// Clean up temp objects and cache file.
	FAssetRegistryModule::AssetDeleted(Redirector);
	Redirector->ClearFlags(RF_Public | RF_Standalone);
	Redirector->MarkAsGarbage();
	TempPkg->MarkAsGarbage();
	FValidateAllAssetsModule::ClearValidationCache(TempCachePath);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsIncrementalCacheTest,
	"ValidateAllAssets.Audit.IncrementalCacheInvalidatesDependents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsIncrementalCacheTest::RunTest(const FString& Parameters)
{
	const FName PkgA(TEXT("/Game/Inc/A"));
	const FName PkgB(TEXT("/Game/Inc/B"));
	const FName PkgC(TEXT("/Game/Inc/C"));

	const TArray<FName> Candidates = { PkgA, PkgB, PkgC };

	TMap<FName, FValidateAllAssetsCacheEntry> Cached;
	Cached.Add(PkgA, { 100, 512, true });
	Cached.Add(PkgB, { 100, 512, true });
	Cached.Add(PkgC, { 100, 512, true });

	// Only PkgA changed; PkgB depends on PkgA; PkgC is unrelated.
	TMap<FName, FValidateAllAssetsCacheEntry> Current = Cached;
	Current[PkgA].FileTimestampTicks = 200;

	TMap<FName, TArray<FName>> ReverseDeps;
	ReverseDeps.Add(PkgA, { PkgB });

	// Verify cache JSON round-trip too.
	const FString TempCachePath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ValidateAllAssets"),
		FString::Printf(TEXT("IncTest_%s.json"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)));
	TestTrue(TEXT("SaveValidationCache succeeded"), FValidateAllAssetsModule::SaveValidationCache(TempCachePath, Cached));

	TMap<FName, FValidateAllAssetsCacheEntry> Reloaded;
	TestTrue(TEXT("LoadValidationCache succeeded"), FValidateAllAssetsModule::LoadValidationCache(TempCachePath, Reloaded));
	TestEqual(TEXT("Reloaded cache count matches"), Reloaded.Num(), Cached.Num());

	const TSet<FName> ToValidate = FValidateAllAssetsModule::FilterChangedAssetsWithDependents(
		Candidates, Current, Reloaded, ReverseDeps);

	TestTrue(TEXT("Modified PkgA scheduled"), ToValidate.Contains(PkgA));
	TestTrue(TEXT("Reverse dependent PkgB invalidated and scheduled"), ToValidate.Contains(PkgB));
	TestFalse(TEXT("Unrelated clean PkgC skipped"), ToValidate.Contains(PkgC));

	FValidateAllAssetsModule::ClearValidationCache(TempCachePath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsDiamondOptimizationTest,
	"ValidateAllAssets.Optimization.DiamondGraphSingleVisit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsDiamondOptimizationTest::RunTest(const FString& Parameters)
{
	// Build a multi-layer diamond graph dynamically (zero hardcoded magic node counts).
	constexpr int32 LayerCount = 50;
	TMap<FName, TArray<FName>> ReverseGraph;
	TArray<FName> Candidates;
	TMap<FName, FValidateAllAssetsCacheEntry> Cached;

	const FName Root(TEXT("/Game/Diamond/Root"));
	Candidates.Add(Root);
	Cached.Add(Root, { 1, 128, true });

	FName PrevLeft = Root;
	FName PrevRight = Root;
	for (int32 Layer = 0; Layer < LayerCount; ++Layer)
	{
		const FName Left(*FString::Printf(TEXT("/Game/Diamond/L_%d"), Layer));
		const FName Right(*FString::Printf(TEXT("/Game/Diamond/R_%d"), Layer));
		const FName Join(*FString::Printf(TEXT("/Game/Diamond/J_%d"), Layer));

		Candidates.Add(Left);
		Candidates.Add(Right);
		Candidates.Add(Join);
		Cached.Add(Left, { 1, 128, true });
		Cached.Add(Right, { 1, 128, true });
		Cached.Add(Join, { 1, 128, true });

		ReverseGraph.FindOrAdd(PrevLeft).AddUnique(Left);
		ReverseGraph.FindOrAdd(PrevRight).AddUnique(Right);
		ReverseGraph.FindOrAdd(Left).AddUnique(Join);
		ReverseGraph.FindOrAdd(Right).AddUnique(Join);

		PrevLeft = Join;
		PrevRight = Join;
	}

	TMap<FName, FValidateAllAssetsCacheEntry> Current = Cached;
	Current[Root].FileTimestampTicks = 2; // Mutate only the root.

	int32 VisitedCount = 0;
	const TSet<FName> Dirty = FValidateAllAssetsModule::FilterChangedAssetsWithDependents(
		Candidates, Current, Cached, ReverseGraph, &VisitedCount);

	TestEqual(TEXT("All nodes reached through diamonds"), Dirty.Num(), Candidates.Num());
	TestEqual(TEXT("Every unique node visited at most once (no exponential blowup)"), VisitedCount, Candidates.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidateAllAssetsBatchSkipOptimizationTest,
	"ValidateAllAssets.Optimization.ChangedOnlySkipsUnchangedBatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FValidateAllAssetsBatchSkipOptimizationTest::RunTest(const FString& Parameters)
{
	constexpr int32 AssetCount = 1000;
	TArray<FName> Candidates;
	Candidates.Reserve(AssetCount);
	TMap<FName, FValidateAllAssetsCacheEntry> Cached;
	Cached.Reserve(AssetCount);
	TMap<FName, TArray<FName>> ReverseGraph;

	for (int32 Index = 0; Index < AssetCount; ++Index)
	{
		const FName Pkg(*FString::Printf(TEXT("/Game/Perf/Asset_%d"), Index));
		Candidates.Add(Pkg);
		Cached.Add(Pkg, { 1000 + Index, 256, true });
	}

	// Zero modified assets -> 0 scheduled.
	const TSet<FName> ZeroDirty = FValidateAllAssetsModule::FilterChangedAssetsWithDependents(
		Candidates, Cached, Cached, ReverseGraph);
	TestEqual(TEXT("Zero modified assets skips entire 1,000-asset batch"), ZeroDirty.Num(), 0);

	// Modify 1 leaf -> only that leaf + its single reverse dependent scheduled.
	TMap<FName, FValidateAllAssetsCacheEntry> Current = Cached;
	const FName ModifiedLeaf = Candidates[0];
	const FName DependentNode = Candidates[1];
	Current[ModifiedLeaf].FileSizeBytes = 512;
	ReverseGraph.Add(ModifiedLeaf, { DependentNode });

	const TSet<FName> SmallDirty = FValidateAllAssetsModule::FilterChangedAssetsWithDependents(
		Candidates, Current, Cached, ReverseGraph);
	TestEqual(TEXT("Single modified leaf schedules only itself + dependent"), SmallDirty.Num(), 2);
	TestTrue(TEXT("Contains modified leaf"), SmallDirty.Contains(ModifiedLeaf));
	TestTrue(TEXT("Contains dependent node"), SmallDirty.Contains(DependentNode));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
