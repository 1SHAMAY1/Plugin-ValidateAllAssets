// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "ValidateAllAssets.h"
#include "ValidateAllAssetsStyle.h"
#include "ValidateAllAssetsCommands.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "IAssetTools.h"
#include "Interfaces/IPluginManager.h"
#include "Internationalization/Regex.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/MessageDialog.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "ToolMenus.h"
#include "UObject/ObjectRedirector.h"

DEFINE_LOG_CATEGORY(LogValidateAllAssets);

#define LOCTEXT_NAMESPACE "FValidateAllAssetsModule"

namespace
{
	const TCHAR* SeverityToString(EValidationSeverity Severity)
	{
		switch (Severity)
		{
		case EValidationSeverity::Info: return TEXT("Info");
		case EValidationSeverity::Error: return TEXT("Error");
		default: return TEXT("Warning");
		}
	}

	void LogBySeverity(EValidationSeverity Severity, const FString& Message)
	{
		switch (Severity)
		{
		case EValidationSeverity::Info:
			UE_LOG(LogValidateAllAssets, Log, TEXT("%s"), *Message);
			break;
		case EValidationSeverity::Error:
			UE_LOG(LogValidateAllAssets, Error, TEXT("%s"), *Message);
			break;
		default:
			UE_LOG(LogValidateAllAssets, Warning, TEXT("%s"), *Message);
			break;
		}
	}

	bool TryGetPackageFileStats(const FName PackageName, FValidateAllAssetsCacheEntry& OutEntry)
	{
		FString Filename;
		if (!FPackageName::DoesPackageExist(PackageName.ToString(), &Filename))
		{
			return false;
		}

		const FFileStatData StatData = IFileManager::Get().GetStatData(*Filename);
		if (!StatData.bIsValid)
		{
			return false;
		}

		OutEntry.FileTimestampTicks = StatData.ModificationTime.GetTicks();
		OutEntry.FileSizeBytes = StatData.FileSize;
		OutEntry.bWasClean = true;
		return true;
	}

	bool DoesRuleMatchFolder(const FString& RuleFolderFilter, const FString& PackagePath)
	{
		if (RuleFolderFilter.IsEmpty())
		{
			return true;
		}
		const FString NormFilter = FValidateAllAssetsModule::NormalizePackagePath(RuleFolderFilter);
		const FString NormPath = FValidateAllAssetsModule::NormalizePackagePath(PackagePath);
		return NormPath.Equals(NormFilter, ESearchCase::IgnoreCase)
			|| NormPath.StartsWith(NormFilter + TEXT("/"), ESearchCase::IgnoreCase);
	}

	bool EvaluateSingleRule(
		const FString& AssetName,
		const FAssetNamingRule& Rule,
		bool& bOutMissingPrefix,
		bool& bOutMissingSuffix,
		bool& bOutFailedRegex)
	{
		const ESearchCase::Type SearchCase = Rule.bCaseSensitive ? ESearchCase::CaseSensitive : ESearchCase::IgnoreCase;

		bool bPrefixOk = (Rule.AllowedPrefixes.Num() == 0);
		for (const FString& Prefix : Rule.AllowedPrefixes)
		{
			if (!Prefix.IsEmpty() && AssetName.StartsWith(Prefix, SearchCase))
			{
				bPrefixOk = true;
				break;
			}
		}

		bool bSuffixOk = (Rule.AllowedSuffixes.Num() == 0);
		for (const FString& Suffix : Rule.AllowedSuffixes)
		{
			if (!Suffix.IsEmpty() && AssetName.EndsWith(Suffix, SearchCase))
			{
				bSuffixOk = true;
				break;
			}
		}

		bool bRegexOk = true;
		if (!Rule.OptionalRegexPattern.IsEmpty())
		{
			const FRegexPattern Pattern(Rule.OptionalRegexPattern);
			FRegexMatcher Matcher(Pattern, AssetName);
			bRegexOk = Matcher.FindNext()
				&& Matcher.GetMatchBeginning() == 0
				&& Matcher.GetMatchEnding() == AssetName.Len();
		}

		bOutMissingPrefix = !bPrefixOk;
		bOutMissingSuffix = !bSuffixOk;
		bOutFailedRegex = !bRegexOk;
		return bPrefixOk && bSuffixOk && bRegexOk;
	}
}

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
	PluginCommands->MapAction(
		FValidateAllAssetsCommands::Get().FullRescanAction,
		FExecuteAction::CreateRaw(this, &FValidateAllAssetsModule::FullRescanButtonClicked),
		FCanExecuteAction());
	PluginCommands->MapAction(
		FValidateAllAssetsCommands::Get().ApplyFixupAction,
		FExecuteAction::CreateRaw(this, &FValidateAllAssetsModule::ApplyFixupButtonClicked),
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

void FValidateAllAssetsModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
		FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
		Section.AddMenuEntryWithCommandList(FValidateAllAssetsCommands::Get().PluginAction, PluginCommands);
		Section.AddMenuEntryWithCommandList(FValidateAllAssetsCommands::Get().FullRescanAction, PluginCommands);
		Section.AddMenuEntryWithCommandList(FValidateAllAssetsCommands::Get().ApplyFixupAction, PluginCommands);
	}

	{
		UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
		FToolMenuSection& Section = ToolbarMenu->FindOrAddSection("PluginTools");
		FToolMenuEntry& Entry = Section.AddEntry(FToolMenuEntry::InitToolBarButton(FValidateAllAssetsCommands::Get().PluginAction));
		Entry.SetCommandList(PluginCommands);
	}
}

void FValidateAllAssetsModule::PluginButtonClicked()
{
	const UValidateAllAssetsSettings* Settings = GetDefault<UValidateAllAssetsSettings>();
	const FValidateAllAssetsReport Report = RunAudit(Settings, false);
	LogReportAndNotify(Report, Settings);
}

void FValidateAllAssetsModule::FullRescanButtonClicked()
{
	const UValidateAllAssetsSettings* Settings = GetDefault<UValidateAllAssetsSettings>();
	const FValidateAllAssetsReport Report = RunAudit(Settings, true);
	LogReportAndNotify(Report, Settings);
}

void FValidateAllAssetsModule::ApplyFixupButtonClicked()
{
	UValidateAllAssetsSettings* MutableSettings = NewObject<UValidateAllAssetsSettings>(GetTransientPackage(), UValidateAllAssetsSettings::StaticClass(), NAME_None, RF_Transient);
	const UValidateAllAssetsSettings* ActiveSettings = GetDefault<UValidateAllAssetsSettings>();
	if (ActiveSettings)
	{
		MutableSettings->NamingRules = ActiveSettings->NamingRules;
		MutableSettings->bScanProjectPlugins = ActiveSettings->bScanProjectPlugins;
		MutableSettings->AdditionalScanPaths = ActiveSettings->AdditionalScanPaths;
		MutableSettings->ExcludedPaths = ActiveSettings->ExcludedPaths;
		MutableSettings->ExcludedAssetNames = ActiveSettings->ExcludedAssetNames;
		MutableSettings->bValidateChangedAssetsOnly = false;
		MutableSettings->bCheckCorruptAssets = ActiveSettings->bCheckCorruptAssets;
		MutableSettings->bCheckBrokenDependencies = ActiveSettings->bCheckBrokenDependencies;
		MutableSettings->bCheckCircularDependencies = ActiveSettings->bCheckCircularDependencies;
		MutableSettings->bCheckRedirectors = true;
		MutableSettings->bCheckNamingConventions = true;
		MutableSettings->bAllowAutoRename = false;
		MutableSettings->bChainDependenciesOnFix = ActiveSettings->bChainDependenciesOnFix;
		MutableSettings->bWriteReportFile = ActiveSettings->bWriteReportFile;
		MutableSettings->bShowSummaryDialog = ActiveSettings->bShowSummaryDialog;
	}

	const FValidateAllAssetsReport AuditReport = RunAudit(MutableSettings, true);
	const FValidateAllAssetsReport FinalReport = ApplyNamingAndChainupFix(AuditReport, MutableSettings->bChainDependenciesOnFix);
	LogReportAndNotify(FinalReport, MutableSettings);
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

FString FValidateAllAssetsModule::NormalizePackagePath(const FString& Path)
{
	FString Normalized = Path;
	Normalized.TrimStartAndEndInline();
	while (Normalized.Len() > 1 && Normalized.EndsWith(TEXT("/")))
	{
		Normalized.LeftChopInline(1, EAllowShrinking::No);
	}
	if (!Normalized.IsEmpty() && !Normalized.StartsWith(TEXT("/")))
	{
		Normalized = TEXT("/") + Normalized;
	}
	return Normalized;
}

TArray<FString> FValidateAllAssetsModule::CollectScanPackagePaths(bool bIncludeProjectPlugins, const TArray<FString>& AdditionalPaths)
{
	TSet<FString> UniquePaths;
	TArray<FString> OrderedPaths;

	auto AddUniquePath = [&UniquePaths, &OrderedPaths](const FString& RawPath)
	{
		const FString Normalized = NormalizePackagePath(RawPath);
		if (!Normalized.IsEmpty() && !UniquePaths.Contains(Normalized))
		{
			UniquePaths.Add(Normalized);
			OrderedPaths.Add(Normalized);
		}
	};

	AddUniquePath(TEXT("/Game"));

	if (bIncludeProjectPlugins)
	{
		const TArray<TSharedRef<IPlugin>> EnabledPlugins = IPluginManager::Get().GetEnabledPlugins();
		for (const TSharedRef<IPlugin>& Plugin : EnabledPlugins)
		{
			if (Plugin->CanContainContent() && Plugin->GetLoadedFrom() == EPluginLoadedFrom::Project)
			{
				AddUniquePath(Plugin->GetMountedAssetPath());
			}
		}
	}

	for (const FString& ExtraPath : AdditionalPaths)
	{
		AddUniquePath(ExtraPath);
	}

	return OrderedPaths;
}

bool FValidateAllAssetsModule::IsProjectOwnedPackagePath(const FString& PackagePath, const TArray<FString>& ValidRoots)
{
	const FString NormPackage = NormalizePackagePath(PackagePath);
	if (NormPackage.IsEmpty())
	{
		return false;
	}

	for (const FString& Root : ValidRoots)
	{
		const FString NormRoot = NormalizePackagePath(Root);
		if (NormPackage.Equals(NormRoot, ESearchCase::IgnoreCase)
			|| NormPackage.StartsWith(NormRoot + TEXT("/"), ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

bool FValidateAllAssetsModule::IsAssetExcluded(
	const FString& PackagePath,
	const FString& AssetName,
	const TArray<FString>& ExcludedPaths,
	const TArray<FString>& ExcludedAssetNames)
{
	const FString NormPackage = NormalizePackagePath(PackagePath);
	for (const FString& ExcludedRoot : ExcludedPaths)
	{
		const FString NormExcluded = NormalizePackagePath(ExcludedRoot);
		if (!NormExcluded.IsEmpty() && (
			NormPackage.Equals(NormExcluded, ESearchCase::IgnoreCase)
			|| NormPackage.StartsWith(NormExcluded + TEXT("/"), ESearchCase::IgnoreCase)))
		{
			return true;
		}
	}

	for (const FString& Pattern : ExcludedAssetNames)
	{
		const FString Trimmed = Pattern.TrimStartAndEnd();
		if (Trimmed.IsEmpty())
		{
			continue;
		}
		if (AssetName.MatchesWildcard(Trimmed, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}

	return false;
}

FString FValidateAllAssetsModule::ComputeExpectedAssetName(
	const FString& AssetName,
	const FString& ExpectedPrefix,
	const FString& ExpectedSuffix,
	bool bCaseSensitive,
	bool& bOutMissingPrefix,
	bool& bOutMissingSuffix)
{
	const ESearchCase::Type SearchCase = bCaseSensitive ? ESearchCase::CaseSensitive : ESearchCase::IgnoreCase;
	bOutMissingPrefix = !ExpectedPrefix.IsEmpty() && !AssetName.StartsWith(ExpectedPrefix, SearchCase);
	bOutMissingSuffix = !ExpectedSuffix.IsEmpty() && !AssetName.EndsWith(ExpectedSuffix, SearchCase);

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

void FValidateAllAssetsModule::EvaluateNamingRules(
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
	bool& bOutFailedRegex)
{
	bOutMatches = true;
	OutSuggestedName = AssetName;
	OutMatchedRuleName.Empty();
	OutSeverity = EValidationSeverity::Info;
	bOutMissingPrefix = false;
	bOutMissingSuffix = false;
	bOutFailedRegex = false;

	TArray<const FAssetNamingRule*> ExactClassRules;
	TArray<const FAssetNamingRule*> TypeRules;

	for (const FAssetNamingRule& Rule : Rules)
	{
		if (!Rule.bEnabled || !DoesRuleMatchFolder(Rule.FolderPathFilter, PackagePath))
		{
			continue;
		}

		if (!Rule.ClassNameFilter.IsEmpty())
		{
			if (AssetClass.Equals(Rule.ClassNameFilter, ESearchCase::IgnoreCase))
			{
				ExactClassRules.Add(&Rule);
			}
		}
		else if (Rule.AssetType == AssetType)
		{
			TypeRules.Add(&Rule);
		}
	}

	const TArray<const FAssetNamingRule*>& ActiveRules = ExactClassRules.Num() > 0 ? ExactClassRules : TypeRules;
	if (ActiveRules.Num() == 0)
	{
		return;
	}

	bool bAnyPassed = false;
	const FAssetNamingRule* PrimaryRule = ActiveRules[0];
	bool bFirstMissingPrefix = false;
	bool bFirstMissingSuffix = false;
	bool bFirstFailedRegex = false;

	for (int32 Index = 0; Index < ActiveRules.Num(); ++Index)
	{
		const FAssetNamingRule* Rule = ActiveRules[Index];
		bool bMissingPrefix = false;
		bool bMissingSuffix = false;
		bool bFailedRegex = false;
		if (EvaluateSingleRule(AssetName, *Rule, bMissingPrefix, bMissingSuffix, bFailedRegex))
		{
			bAnyPassed = true;
			OutMatchedRuleName = Rule->RuleName;
			OutSeverity = Rule->Severity;
			break;
		}
		if (Index == 0)
		{
			bFirstMissingPrefix = bMissingPrefix;
			bFirstMissingSuffix = bMissingSuffix;
			bFirstFailedRegex = bFailedRegex;
		}
	}

	if (bAnyPassed)
	{
		bOutMatches = true;
		return;
	}

	bOutMatches = false;
	OutMatchedRuleName = PrimaryRule->RuleName;
	OutSeverity = PrimaryRule->Severity;
	bOutMissingPrefix = bFirstMissingPrefix;
	bOutMissingSuffix = bFirstMissingSuffix;
	bOutFailedRegex = bFirstFailedRegex;

	const FString EffectivePrefix = bFirstMissingPrefix ? PrimaryRule->GetEffectiveDefaultPrefix() : FString();
	const FString EffectiveSuffix = bFirstMissingSuffix ? PrimaryRule->DefaultSuffix : FString();

	bool bTmpPrefix = false;
	bool bTmpSuffix = false;
	OutSuggestedName = ComputeExpectedAssetName(
		AssetName,
		EffectivePrefix,
		EffectiveSuffix,
		PrimaryRule->bCaseSensitive,
		bTmpPrefix,
		bTmpSuffix);
}

TSet<FName> FValidateAllAssetsModule::FilterChangedAssetsWithDependents(
	const TArray<FName>& CandidatePackages,
	const TMap<FName, FValidateAllAssetsCacheEntry>& CurrentStats,
	const TMap<FName, FValidateAllAssetsCacheEntry>& CachedStats,
	const TMap<FName, TArray<FName>>& ReverseDependencyGraph,
	int32* OutVisitedCount)
{
	TSet<FName> DirtySet;
	TQueue<FName> Queue;

	for (const FName PackageName : CandidatePackages)
	{
		const FValidateAllAssetsCacheEntry* Current = CurrentStats.Find(PackageName);
		const FValidateAllAssetsCacheEntry* Cached = CachedStats.Find(PackageName);

		const bool bIsDirty = !Current
			|| !Cached
			|| !Cached->bWasClean
			|| Cached->FileTimestampTicks != Current->FileTimestampTicks
			|| Cached->FileSizeBytes != Current->FileSizeBytes;

		if (bIsDirty && !DirtySet.Contains(PackageName))
		{
			DirtySet.Add(PackageName);
			Queue.Enqueue(PackageName);
		}
	}

	int32 VisitedCount = DirtySet.Num();
	FName CurrentPkg;
	while (Queue.Dequeue(CurrentPkg))
	{
		if (const TArray<FName>* Referencers = ReverseDependencyGraph.Find(CurrentPkg))
		{
			for (const FName Referencer : *Referencers)
			{
				if (!DirtySet.Contains(Referencer))
				{
					DirtySet.Add(Referencer);
					Queue.Enqueue(Referencer);
					++VisitedCount;
				}
			}
		}
	}

	if (OutVisitedCount)
	{
		*OutVisitedCount = VisitedCount;
	}
	return DirtySet;
}

TArray<FValidateAllAssetsCycle> FValidateAllAssetsModule::DetectCircularDependencies(
	const TMap<FName, TArray<FName>>& ForwardDependencyGraph,
	EValidationSeverity Severity,
	int32* OutVisitedCount)
{
	TArray<FValidateAllAssetsCycle> Cycles;
	TSet<FName> PermanentlyVisited;
	TSet<FName> ActiveStack;
	TSet<TPair<FName, FName>> RecordedEdges;
	int32 VisitedCount = 0;

	struct FFrame
	{
		FName Node;
		int32 NextNeighborIdx = 0;
	};

	for (const TPair<FName, TArray<FName>>& Pair : ForwardDependencyGraph)
	{
		const FName StartNode = Pair.Key;
		if (PermanentlyVisited.Contains(StartNode))
		{
			continue;
		}

		TArray<FFrame> Stack;
		Stack.Add({ StartNode, 0 });
		ActiveStack.Add(StartNode);
		++VisitedCount;

		while (Stack.Num() > 0)
		{
			FFrame& Top = Stack.Last();
			const TArray<FName>* Neighbors = ForwardDependencyGraph.Find(Top.Node);
			if (!Neighbors || Top.NextNeighborIdx >= Neighbors->Num())
			{
				ActiveStack.Remove(Top.Node);
				PermanentlyVisited.Add(Top.Node);
				Stack.Pop(EAllowShrinking::No);
				continue;
			}

			const FName NextNode = (*Neighbors)[Top.NextNeighborIdx++];
			if (ActiveStack.Contains(NextNode))
			{
				const TPair<FName, FName> Edge(Top.Node, NextNode);
				if (!RecordedEdges.Contains(Edge))
				{
					RecordedEdges.Add(Edge);
					Cycles.Add({ Top.Node, NextNode, Severity });
				}
			}
			else if (!PermanentlyVisited.Contains(NextNode))
			{
				ActiveStack.Add(NextNode);
				Stack.Add({ NextNode, 0 });
				++VisitedCount;
			}
		}
	}

	if (OutVisitedCount)
	{
		*OutVisitedCount = VisitedCount;
	}
	return Cycles;
}

FString FValidateAllAssetsModule::GetDefaultCacheFilePath()
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ValidateAllAssets"), TEXT("ValidationCache.json"));
}

FString FValidateAllAssetsModule::GetDefaultReportFilePath()
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ValidateAllAssets"), TEXT("LatestReport.json"));
}

bool FValidateAllAssetsModule::LoadValidationCache(const FString& FilePath, TMap<FName, FValidateAllAssetsCacheEntry>& OutCache)
{
	OutCache.Empty();
	FString JsonContent;
	if (!FFileHelper::LoadFileToString(JsonContent, *FilePath))
	{
		return false;
	}

	TSharedPtr<FJsonObject> RootObj;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonContent);
	if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
	{
		return false;
	}

	for (const TPair<FString, TSharedPtr<FJsonValue>>& Entry : RootObj->Values)
	{
		const TSharedPtr<FJsonObject> Obj = Entry.Value.IsValid() ? Entry.Value->AsObject() : nullptr;
		if (!Obj.IsValid())
		{
			continue;
		}
		FValidateAllAssetsCacheEntry CacheEntry;
		CacheEntry.FileTimestampTicks = static_cast<int64>(Obj->GetNumberField(TEXT("timestamp")));
		CacheEntry.FileSizeBytes = static_cast<int64>(Obj->GetNumberField(TEXT("size")));
		CacheEntry.bWasClean = Obj->GetBoolField(TEXT("clean"));
		OutCache.Add(FName(*Entry.Key), CacheEntry);
	}
	return true;
}

bool FValidateAllAssetsModule::SaveValidationCache(const FString& FilePath, const TMap<FName, FValidateAllAssetsCacheEntry>& Cache)
{
	const TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
	for (const TPair<FName, FValidateAllAssetsCacheEntry>& Pair : Cache)
	{
		const TSharedRef<FJsonObject> EntryObj = MakeShared<FJsonObject>();
		EntryObj->SetNumberField(TEXT("timestamp"), static_cast<double>(Pair.Value.FileTimestampTicks));
		EntryObj->SetNumberField(TEXT("size"), static_cast<double>(Pair.Value.FileSizeBytes));
		EntryObj->SetBoolField(TEXT("clean"), Pair.Value.bWasClean);
		RootObj->SetObjectField(Pair.Key.ToString(), EntryObj);
	}

	FString OutputString;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
	if (!FJsonSerializer::Serialize(RootObj, Writer))
	{
		return false;
	}

	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	return FFileHelper::SaveStringToFile(OutputString, *FilePath);
}

bool FValidateAllAssetsModule::ClearValidationCache(const FString& FilePath)
{
	const FString TargetPath = FilePath.IsEmpty() ? GetDefaultCacheFilePath() : FilePath;
	if (!FPaths::FileExists(TargetPath))
	{
		return true;
	}
	return IFileManager::Get().Delete(*TargetPath);
}

bool FValidateAllAssetsModule::WriteReportJson(const FString& FilePath, const FValidateAllAssetsReport& Report)
{
	const TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
	RootObj->SetNumberField(TEXT("totalAssetsInScope"), Report.TotalAssetsInScope);
	RootObj->SetNumberField(TEXT("assetsScanned"), Report.AssetsScanned);
	RootObj->SetNumberField(TEXT("assetsSkippedByCache"), Report.AssetsSkippedByCache);
	RootObj->SetNumberField(TEXT("validAssets"), Report.ValidAssets);
	RootObj->SetNumberField(TEXT("appliedRenames"), Report.AppliedRenames);
	RootObj->SetNumberField(TEXT("skippedCollisions"), Report.SkippedCollisions);
	RootObj->SetNumberField(TEXT("fixedRedirectors"), Report.FixedRedirectors);

	TArray<TSharedPtr<FJsonValue>> PathsArr;
	for (const FString& Path : Report.ScannedPaths)
	{
		PathsArr.Add(MakeShared<FJsonValueString>(Path));
	}
	RootObj->SetArrayField(TEXT("scannedPaths"), PathsArr);

	TArray<TSharedPtr<FJsonValue>> CorruptArr;
	for (const FString& Path : Report.CorruptAssets)
	{
		CorruptArr.Add(MakeShared<FJsonValueString>(Path));
	}
	RootObj->SetArrayField(TEXT("corruptAssets"), CorruptArr);

	TArray<TSharedPtr<FJsonValue>> RedirectorsArr;
	for (const FString& Path : Report.RedirectorAssets)
	{
		RedirectorsArr.Add(MakeShared<FJsonValueString>(Path));
	}
	RootObj->SetArrayField(TEXT("redirectorAssets"), RedirectorsArr);

	TArray<TSharedPtr<FJsonValue>> BrokenArr;
	for (const FValidateAllAssetsBrokenDependency& Dep : Report.BrokenDependencies)
	{
		const TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetStringField(TEXT("source"), Dep.SourceObjectPath);
		Obj->SetStringField(TEXT("missing"), Dep.MissingDependencyPackage);
		Obj->SetStringField(TEXT("severity"), SeverityToString(Dep.Severity));
		BrokenArr.Add(MakeShared<FJsonValueObject>(Obj));
	}
	RootObj->SetArrayField(TEXT("brokenDependencies"), BrokenArr);

	TArray<TSharedPtr<FJsonValue>> MismatchArr;
	for (const FValidateAllAssetsNamingMismatch& Mismatch : Report.NamingMismatches)
	{
		const TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetStringField(TEXT("objectPath"), Mismatch.ObjectPath);
		Obj->SetStringField(TEXT("assetName"), Mismatch.AssetName);
		Obj->SetStringField(TEXT("suggestedName"), Mismatch.SuggestedName);
		Obj->SetStringField(TEXT("ruleName"), Mismatch.RuleName);
		Obj->SetStringField(TEXT("severity"), SeverityToString(Mismatch.Severity));
		MismatchArr.Add(MakeShared<FJsonValueObject>(Obj));
	}
	RootObj->SetArrayField(TEXT("namingMismatches"), MismatchArr);

	FString OutputString;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
	if (!FJsonSerializer::Serialize(RootObj, Writer))
	{
		return false;
	}

	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	return FFileHelper::SaveStringToFile(OutputString, *FilePath);
}

FValidateAllAssetsReport FValidateAllAssetsModule::RunAudit(
	const UValidateAllAssetsSettings* InSettings,
	bool bForceFullRescan,
	const FString& CachePathOverride)
{
	FValidateAllAssetsReport Report;
	const UValidateAllAssetsSettings* Settings = InSettings ? InSettings : GetDefault<UValidateAllAssetsSettings>();
	if (!Settings)
	{
		return Report;
	}

	const FString CachePath = CachePathOverride.IsEmpty() ? GetDefaultCacheFilePath() : CachePathOverride;
	if (bForceFullRescan)
	{
		ClearValidationCache(CachePath);
	}

	TMap<FName, FValidateAllAssetsCacheEntry> CachedStats;
	const bool bUseIncremental = Settings->bValidateChangedAssetsOnly && !bForceFullRescan;
	if (bUseIncremental)
	{
		LoadValidationCache(CachePath, CachedStats);
	}

	Report.ScannedPaths = CollectScanPackagePaths(Settings->bScanProjectPlugins, Settings->AdditionalScanPaths);

	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	FARFilter Filter;
	Filter.bRecursivePaths = true;
	for (const FString& RootPath : Report.ScannedPaths)
	{
		Filter.PackagePaths.Add(FName(*RootPath));
	}

	TArray<FAssetData> AllAssets;
	AssetRegistry.GetAssets(Filter, AllAssets);

	TArray<FAssetData> FilteredAssets;
	TArray<FName> CandidatePackages;
	TMap<FName, FValidateAllAssetsCacheEntry> CurrentStats;
	TMap<FName, TArray<FName>> ForwardDeps;
	TMap<FName, TArray<FName>> ReverseDeps;

	for (const FAssetData& Asset : AllAssets)
	{
		const FString PackagePath = Asset.PackagePath.ToString();
		const FString AssetName = Asset.AssetName.ToString();
		if (IsAssetExcluded(PackagePath, AssetName, Settings->ExcludedPaths, Settings->ExcludedAssetNames))
		{
			continue;
		}

		FilteredAssets.Add(Asset);
		const FName PkgName = Asset.PackageName;
		if (!CurrentStats.Contains(PkgName))
		{
			CandidatePackages.Add(PkgName);
			FValidateAllAssetsCacheEntry StatEntry;
			TryGetPackageFileStats(PkgName, StatEntry);
			CurrentStats.Add(PkgName, StatEntry);

			if (Settings->bCheckBrokenDependencies || Settings->bCheckCircularDependencies || bUseIncremental)
			{
				TArray<FName> Deps;
				AssetRegistry.GetDependencies(PkgName, Deps, UE::AssetRegistry::EDependencyCategory::Package);
				ForwardDeps.Add(PkgName, Deps);
				for (const FName Dep : Deps)
				{
					ReverseDeps.FindOrAdd(Dep).AddUnique(PkgName);
				}
			}
		}
	}

	Report.TotalAssetsInScope = FilteredAssets.Num();

	TSet<FName> PackagesToValidate;
	if (bUseIncremental)
	{
		PackagesToValidate = FilterChangedAssetsWithDependents(CandidatePackages, CurrentStats, CachedStats, ReverseDeps);
	}
	else
	{
		PackagesToValidate.Append(CandidatePackages);
	}

	const FTopLevelAssetPath RedirectorClassPath = UObjectRedirector::StaticClass()->GetClassPathName();
	TMap<FName, bool> PackageIsClean;

	for (const FAssetData& Asset : FilteredAssets)
	{
		const FName PkgName = Asset.PackageName;
		if (!PackagesToValidate.Contains(PkgName))
		{
			++Report.AssetsSkippedByCache;
			continue;
		}

		++Report.AssetsScanned;
		bool bAssetClean = true;
		const FString ObjectPath = Asset.GetObjectPathString();
		const FString PackagePath = Asset.PackagePath.ToString();
		const FString AssetName = Asset.AssetName.ToString();
		const FString AssetClass = Asset.AssetClassPath.GetAssetName().ToString();

		if (Settings->bCheckRedirectors && Asset.AssetClassPath == RedirectorClassPath)
		{
			Report.RedirectorAssets.Add(ObjectPath);
			bAssetClean = false;
			LogBySeverity(Settings->RedirectorSeverity, FString::Printf(TEXT("Redirector found: %s"), *ObjectPath));
		}

		if (Settings->bCheckCorruptAssets)
		{
			UObject* LoadedAsset = Asset.GetAsset();
			if (!LoadedAsset)
			{
				Report.CorruptAssets.Add(ObjectPath);
				bAssetClean = false;
				LogBySeverity(Settings->CorruptAssetSeverity, FString::Printf(TEXT("Corrupt or unloadable asset: %s"), *ObjectPath));
				PackageIsClean.FindOrAdd(PkgName, true) &= false;
				continue;
			}
		}

		if (Settings->bCheckBrokenDependencies)
		{
			if (const TArray<FName>* Deps = ForwardDeps.Find(PkgName))
			{
				for (const FName DepPkg : *Deps)
				{
					const FString DepPath = DepPkg.ToString();
					if (!IsProjectOwnedPackagePath(DepPath, Report.ScannedPaths))
					{
						continue;
					}
					if (!AssetRegistry.DoesPackageExistOnDisk(DepPkg) && !FPackageName::DoesPackageExist(DepPath))
					{
						Report.BrokenDependencies.Add({ ObjectPath, DepPath, Settings->BrokenDependencySeverity });
						bAssetClean = false;
						LogBySeverity(Settings->BrokenDependencySeverity,
							FString::Printf(TEXT("Broken dependency: %s -> %s"), *ObjectPath, *DepPath));
					}
				}
			}
		}

		if (Settings->bCheckNamingConventions && Asset.AssetClassPath != RedirectorClassPath)
		{
			const EAssetType AssetType = GetAssetTypeFromClass(AssetClass);
			bool bMatches = true;
			FString SuggestedName;
			FString RuleName;
			EValidationSeverity Severity = EValidationSeverity::Warning;
			bool bMissingPrefix = false;
			bool bMissingSuffix = false;
			bool bFailedRegex = false;

			EvaluateNamingRules(
				AssetName,
				AssetClass,
				PackagePath,
				AssetType,
				Settings->NamingRules,
				bMatches,
				SuggestedName,
				RuleName,
				Severity,
				bMissingPrefix,
				bMissingSuffix,
				bFailedRegex);

			if (!bMatches)
			{
				Report.NamingMismatches.Add({
					ObjectPath,
					PackagePath,
					AssetName,
					SuggestedName,
					RuleName,
					AssetType,
					Severity,
					bMissingPrefix,
					bMissingSuffix,
					bFailedRegex
				});
				bAssetClean = false;
				LogBySeverity(Severity,
					FString::Printf(TEXT("Naming mismatch [%s]: %s (suggested: %s)"), *RuleName, *ObjectPath, *SuggestedName));
			}
		}

		if (bAssetClean)
		{
			++Report.ValidAssets;
		}
		PackageIsClean.FindOrAdd(PkgName, true) &= bAssetClean;
	}

	if (Settings->bCheckCircularDependencies)
	{
		Report.CircularDependencies = DetectCircularDependencies(ForwardDeps, Settings->CircularDependencySeverity);
		for (const FValidateAllAssetsCycle& Cycle : Report.CircularDependencies)
		{
			LogBySeverity(Cycle.Severity,
				FString::Printf(TEXT("Circular dependency: %s -> %s"), *Cycle.SourcePackage.ToString(), *Cycle.TargetPackage.ToString()));
			PackageIsClean.FindOrAdd(Cycle.SourcePackage, true) = false;
		}
	}

	for (TPair<FName, FValidateAllAssetsCacheEntry>& Pair : CurrentStats)
	{
		if (const bool* bClean = PackageIsClean.Find(Pair.Key))
		{
			Pair.Value.bWasClean = *bClean;
		}
		else if (const FValidateAllAssetsCacheEntry* Prev = CachedStats.Find(Pair.Key))
		{
			Pair.Value.bWasClean = Prev->bWasClean;
		}
	}
	SaveValidationCache(CachePath, CurrentStats);

	if (Settings->bAllowAutoRename && (Report.NamingMismatches.Num() > 0 || Report.RedirectorAssets.Num() > 0))
	{
		Report = ApplyNamingAndChainupFix(Report, Settings->bChainDependenciesOnFix);
	}

	if (Settings->bWriteReportFile)
	{
		WriteReportJson(GetDefaultReportFilePath(), Report);
	}

	return Report;
}

FValidateAllAssetsReport FValidateAllAssetsModule::ApplyNamingAndChainupFix(
	const FValidateAllAssetsReport& AuditReport,
	bool bChainFixupRedirectors)
{
	FValidateAllAssetsReport Result = AuditReport;
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();

	TArray<FAssetRenameData> RenameBatch;
	TArray<FString> OldPackagePaths;

	for (const FValidateAllAssetsNamingMismatch& Mismatch : Result.NamingMismatches)
	{
		if (Mismatch.SuggestedName.IsEmpty() || Mismatch.SuggestedName == Mismatch.AssetName)
		{
			continue;
		}

		const FSoftObjectPath TargetObjectPath(
			FString::Printf(TEXT("%s/%s.%s"), *Mismatch.PackagePath, *Mismatch.SuggestedName, *Mismatch.SuggestedName));
		if (AssetRegistry.GetAssetByObjectPath(TargetObjectPath).IsValid())
		{
			++Result.SkippedCollisions;
			UE_LOG(LogValidateAllAssets, Warning,
				TEXT("Skipping rename %s -> %s: target already exists at %s"),
				*Mismatch.AssetName, *Mismatch.SuggestedName, *TargetObjectPath.ToString());
			continue;
		}

		const FAssetData AssetData = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(Mismatch.ObjectPath));
		UObject* LoadedAsset = AssetData.IsValid() ? AssetData.GetAsset() : nullptr;
		if (!LoadedAsset)
		{
			continue;
		}

		RenameBatch.Emplace(LoadedAsset, Mismatch.PackagePath, Mismatch.SuggestedName);
		OldPackagePaths.Add(Mismatch.ObjectPath);
	}

	if (RenameBatch.Num() > 0)
	{
		if (AssetTools.RenameAssets(RenameBatch))
		{
			Result.AppliedRenames = RenameBatch.Num();
			UE_LOG(LogValidateAllAssets, Log, TEXT("Applied %d batched asset rename(s)."), Result.AppliedRenames);
		}
		else
		{
			UE_LOG(LogValidateAllAssets, Warning, TEXT("Batched asset rename reported failure for %d asset(s)."), RenameBatch.Num());
		}
	}

	if (bChainFixupRedirectors)
	{
		TSet<UObjectRedirector*> RedirectorsToFix;

		for (const FString& RedirectorPath : Result.RedirectorAssets)
		{
			const FAssetData Data = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(RedirectorPath));
			if (UObjectRedirector* Redir = Cast<UObjectRedirector>(Data.GetAsset()))
			{
				RedirectorsToFix.Add(Redir);
			}
		}

		for (const FString& OldPath : OldPackagePaths)
		{
			const FAssetData Data = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(OldPath));
			if (UObjectRedirector* Redir = Cast<UObjectRedirector>(Data.GetAsset()))
			{
				RedirectorsToFix.Add(Redir);
			}
		}

		if (RedirectorsToFix.Num() > 0)
		{
			TArray<UObjectRedirector*> FixupArray = RedirectorsToFix.Array();
			AssetTools.FixupReferencers(FixupArray);
			Result.FixedRedirectors = FixupArray.Num();
			UE_LOG(LogValidateAllAssets, Log, TEXT("Fixed up %d redirector(s)."), Result.FixedRedirectors);
		}
	}

	return Result;
}

FString FValidateAllAssetsModule::FormatReportSummary(const FValidateAllAssetsReport& Report)
{
	return FString::Printf(
		TEXT("Asset validation complete.\n")
		TEXT("Scanned Roots: %d | Assets In Scope: %d (Scanned: %d, Cached: %d)\n")
		TEXT("Valid Assets: %d | Corrupt: %d | Broken Deps: %d | Cycles: %d\n")
		TEXT("Redirectors: %d (Fixed: %d) | Naming Mismatches: %d (Renamed: %d, Collisions: %d)"),
		Report.ScannedPaths.Num(),
		Report.TotalAssetsInScope,
		Report.AssetsScanned,
		Report.AssetsSkippedByCache,
		Report.ValidAssets,
		Report.CorruptAssets.Num(),
		Report.BrokenDependencies.Num(),
		Report.CircularDependencies.Num(),
		Report.RedirectorAssets.Num(),
		Report.FixedRedirectors,
		Report.NamingMismatches.Num(),
		Report.AppliedRenames,
		Report.SkippedCollisions);
}

void FValidateAllAssetsModule::LogReportAndNotify(const FValidateAllAssetsReport& Report, const UValidateAllAssetsSettings* InSettings)
{
	const FString Summary = FormatReportSummary(Report);
	UE_LOG(LogValidateAllAssets, Log, TEXT("%s"), *Summary);

	const bool bShowDialog = InSettings ? InSettings->bShowSummaryDialog : true;
	if (bShowDialog && !FApp::IsUnattended() && !GIsAutomationTesting)
	{
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Summary));
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FValidateAllAssetsModule, ValidateAllAssets)
