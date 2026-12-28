// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/Commands.h"
#include "ValidateAllAssetsStyle.h"

class FValidateAllAssetsCommands : public TCommands<FValidateAllAssetsCommands>
{
public:
	FValidateAllAssetsCommands()
		: TCommands<FValidateAllAssetsCommands>(
			TEXT("ValidateAllAssets"),
			NSLOCTEXT("Contexts", "ValidateAllAssets", "ValidateAllAssets Plugin"),
			NAME_None,
			FValidateAllAssetsStyle::GetStyleSetName())
	{
	}

	virtual void RegisterCommands() override;

public:
	TSharedPtr<FUICommandInfo> PluginAction;
	TSharedPtr<FUICommandInfo> FullRescanAction;
	TSharedPtr<FUICommandInfo> ApplyFixupAction;
};
