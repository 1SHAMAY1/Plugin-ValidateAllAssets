// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "ValidateAllAssetsCommands.h"

#define LOCTEXT_NAMESPACE "FValidateAllAssetsModule"

void FValidateAllAssetsCommands::RegisterCommands()
{
	UI_COMMAND(PluginAction, "Validate Assets", "Run asset validation (incremental when enabled in Project Settings).", EUserInterfaceActionType::Button, FInputChord());
	UI_COMMAND(FullRescanAction, "Full Rescan (Ignore Cache)", "Clear validation cache and validate all assets in scope.", EUserInterfaceActionType::Button, FInputChord());
	UI_COMMAND(ApplyFixupAction, "Apply Naming & Fixup Redirectors", "Apply suggested naming renames in a single batch and fix up redirector referencers.", EUserInterfaceActionType::Button, FInputChord());
}

#undef LOCTEXT_NAMESPACE
