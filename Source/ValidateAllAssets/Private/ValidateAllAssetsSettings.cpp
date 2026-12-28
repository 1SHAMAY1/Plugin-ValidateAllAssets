// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "ValidateAllAssetsSettings.h"
#include "Internationalization/Regex.h"
#include "UObject/UnrealType.h"

namespace
{
	void TrimStringArray(TArray<FString>& Values)
	{
		for (int32 Index = Values.Num() - 1; Index >= 0; --Index)
		{
			Values[Index].TrimStartAndEndInline();
			if (Values[Index].IsEmpty())
			{
				Values.RemoveAt(Index);
			}
		}
	}

	FString NormalizePackageRoot(FString Path)
	{
		Path.TrimStartAndEndInline();
		while (Path.Len() > 1 && Path.EndsWith(TEXT("/")))
		{
			Path.LeftChopInline(1, EAllowShrinking::No);
		}
		if (!Path.IsEmpty() && !Path.StartsWith(TEXT("/")))
		{
			Path = TEXT("/") + Path;
		}
		return Path;
	}

	FAssetNamingRule MakeDefaultRule(
		const FString& Name,
		EAssetType Type,
		const FString& ClassFilter,
		TArray<FString> Prefixes,
		const FString& DefaultPrefix,
		TArray<FString> Suffixes = {},
		const FString& DefaultSuffix = FString(),
		EValidationSeverity Severity = EValidationSeverity::Warning)
	{
		FAssetNamingRule Rule;
		Rule.bEnabled = true;
		Rule.RuleName = Name;
		Rule.AssetType = Type;
		Rule.ClassNameFilter = ClassFilter;
		Rule.AllowedPrefixes = MoveTemp(Prefixes);
		Rule.DefaultPrefix = DefaultPrefix;
		Rule.AllowedSuffixes = MoveTemp(Suffixes);
		Rule.DefaultSuffix = DefaultSuffix;
		Rule.bCaseSensitive = true;
		Rule.Severity = Severity;
		return Rule;
	}
}

UValidateAllAssetsSettings::UValidateAllAssetsSettings()
{
	NamingRules = BuildDefaultNamingRules();
	ExcludedPaths = {
		TEXT("/Game/Developers"),
		TEXT("/Game/ThirdParty"),
		TEXT("/Game/__ExternalActors__"),
		TEXT("/Game/__ExternalObjects__")
	};
}

TArray<FAssetNamingRule> UValidateAllAssetsSettings::BuildDefaultNamingRules()
{
	TArray<FAssetNamingRule> Defaults;
	Defaults.Add(MakeDefaultRule(TEXT("Widget Blueprints"), EAssetType::BP, TEXT("WidgetBlueprint"), { TEXT("WBP_") }, TEXT("WBP_")));
	Defaults.Add(MakeDefaultRule(TEXT("Blueprints"), EAssetType::BP, TEXT(""), { TEXT("BP_") }, TEXT("BP_")));
	Defaults.Add(MakeDefaultRule(TEXT("Animation Blueprints"), EAssetType::Animation, TEXT("AnimBlueprint"), { TEXT("ABP_") }, TEXT("ABP_")));
	Defaults.Add(MakeDefaultRule(TEXT("Animations"), EAssetType::Animation, TEXT(""), { TEXT("A_"), TEXT("AS_"), TEXT("AM_"), TEXT("ABP_") }, TEXT("A_")));
	Defaults.Add(MakeDefaultRule(TEXT("Material Instances"), EAssetType::Material, TEXT("MaterialInstanceConstant"), { TEXT("MI_") }, TEXT("MI_")));
	Defaults.Add(MakeDefaultRule(TEXT("Material Functions"), EAssetType::Material, TEXT("MaterialFunction"), { TEXT("MF_") }, TEXT("MF_")));
	Defaults.Add(MakeDefaultRule(TEXT("Materials"), EAssetType::Material, TEXT(""), { TEXT("M_"), TEXT("MI_"), TEXT("MF_") }, TEXT("M_")));
	Defaults.Add(MakeDefaultRule(TEXT("Static Meshes"), EAssetType::StaticMesh, TEXT(""), { TEXT("SM_") }, TEXT("SM_")));
	Defaults.Add(MakeDefaultRule(TEXT("Skeletal Meshes"), EAssetType::SkeletalMesh, TEXT(""), { TEXT("SK_"), TEXT("SKM_") }, TEXT("SK_")));
	Defaults.Add(MakeDefaultRule(TEXT("Textures"), EAssetType::Texture, TEXT(""), { TEXT("T_") }, TEXT("T_")));
	Defaults.Add(MakeDefaultRule(TEXT("Sounds"), EAssetType::Sound, TEXT(""), { TEXT("S_"), TEXT("SW_"), TEXT("SC_") }, TEXT("S_")));
	Defaults.Add(MakeDefaultRule(TEXT("Niagara Systems"), EAssetType::Niagara, TEXT(""), { TEXT("NS_"), TEXT("NE_") }, TEXT("NS_")));
	Defaults.Add(MakeDefaultRule(TEXT("Particle Systems"), EAssetType::Particle, TEXT(""), { TEXT("P_"), TEXT("PS_") }, TEXT("P_")));
	Defaults.Add(MakeDefaultRule(TEXT("Structures"), EAssetType::Structure, TEXT(""), { TEXT("F_"), TEXT("S_") }, TEXT("F_")));
	Defaults.Add(MakeDefaultRule(TEXT("Enums"), EAssetType::Enum, TEXT(""), { TEXT("E_") }, TEXT("E_")));
	return Defaults;
}

void UValidateAllAssetsSettings::SanitizeAndValidateRules(TArray<FString>* OutWarnings)
{
	TrimStringArray(AdditionalScanPaths);
	for (FString& Path : AdditionalScanPaths)
	{
		Path = NormalizePackageRoot(Path);
	}

	TrimStringArray(ExcludedPaths);
	for (FString& Path : ExcludedPaths)
	{
		Path = NormalizePackageRoot(Path);
	}

	TrimStringArray(ExcludedAssetNames);

	for (int32 Index = 0; Index < NamingRules.Num(); ++Index)
	{
		FAssetNamingRule& Rule = NamingRules[Index];
		Rule.RuleName.TrimStartAndEndInline();
		Rule.ClassNameFilter.TrimStartAndEndInline();
		Rule.FolderPathFilter = NormalizePackageRoot(Rule.FolderPathFilter);
		Rule.DefaultPrefix.TrimStartAndEndInline();
		Rule.DefaultSuffix.TrimStartAndEndInline();
		Rule.OptionalRegexPattern.TrimStartAndEndInline();
		TrimStringArray(Rule.AllowedPrefixes);
		TrimStringArray(Rule.AllowedSuffixes);

		if (Rule.bEnabled && !Rule.OptionalRegexPattern.IsEmpty())
		{
			// Probe regex compilation cleanly against an empty string to catch malformed patterns early.
			const FRegexPattern Pattern(Rule.OptionalRegexPattern);
			FRegexMatcher Matcher(Pattern, TEXT(""));
			(void)Matcher.FindNext();

			// Detect common unbalanced bracket mistakes explicitly so designers get actionable feedback.
			int32 ParenDepth = 0;
			int32 BracketDepth = 0;
			bool bEscaped = false;
			for (const TCHAR Ch : Rule.OptionalRegexPattern)
			{
				if (bEscaped)
				{
					bEscaped = false;
					continue;
				}
				if (Ch == TEXT('\\'))
				{
					bEscaped = true;
					continue;
				}
				if (Ch == TEXT('(')) ++ParenDepth;
				else if (Ch == TEXT(')')) --ParenDepth;
				else if (Ch == TEXT('[')) ++BracketDepth;
				else if (Ch == TEXT(']')) --BracketDepth;
			}
			if (ParenDepth != 0 || BracketDepth != 0 || bEscaped)
			{
				const FString Msg = FString::Printf(
					TEXT("Naming rule '%s' (index %d) has an invalid regex pattern: '%s'."),
					Rule.RuleName.IsEmpty() ? TEXT("<Unnamed>") : *Rule.RuleName,
					Index,
					*Rule.OptionalRegexPattern);
				UE_LOG(LogTemp, Warning, TEXT("%s"), *Msg);
				if (OutWarnings)
				{
					OutWarnings->Add(Msg);
				}
			}
		}
	}
}

void UValidateAllAssetsSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	SanitizeAndValidateRules(nullptr);
}
