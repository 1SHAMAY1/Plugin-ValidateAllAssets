# ValidateAllAssets — User Guide

## Installation
Extract `ValidateAllAssets` into `<YourProject>/Plugins/ValidateAllAssets/` and enable it under **Edit > Plugins > Editor**.

## Configuration
Open **Edit > Project Settings > Editor > Validate All Assets**:
- **Naming Rules (`NamingRules`)**: Add multiple rules per `EAssetType` with `RuleName`, `bEnabled`, `ClassNameFilter` (takes precedence over `EAssetType`), `FolderPathFilter`, `AllowedPrefixes`, `AllowedSuffixes`, `DefaultPrefix`, `DefaultSuffix`, `bCaseSensitive`, `OptionalRegexPattern`, and `Severity`.
- **Incremental Mode**: `bValidateChangedAssetsOnly = true` by default.
- **Safe Audit**: `bAllowAutoRename = false` by default (read-only audit).

## Editor Commands
- **Validate Assets** (Toolbar / Window menu): Incremental audit; auto-renames only if `bAllowAutoRename = true`.
- **Full Rescan (Ignore Cache)** (Window menu): Clears `ValidationCache.json` and scans all assets in scope.
- **Apply Naming & Fixup Redirectors** (Window menu): Full audit + batched `IAssetTools::RenameAssets` + `FixupReferencers`.

## Verified Automation Tests
Run locally on UE 5.8+:
```bat
UnrealEditor-Cmd.exe "YourProject.uproject" -NullRHI -NoSound -unattended -nopause -ExecCmds="Automation RunTests ValidateAllAssets; Quit" -TestExit="Automation Test Queue Empty"
```

All **11/11** passing on UE 5.8.4 (`EXIT CODE: 0`):
- `ValidateAllAssets.Classification.PrecedenceOrder`
- `ValidateAllAssets.Settings.DefaultRulesAndRegexValidation`
- `ValidateAllAssets.Naming.MultipleConventionsAndClassFilter`
- `ValidateAllAssets.Naming.FolderFilterCaseAndRegex`
- `ValidateAllAssets.Scope.ProjectPluginsAndExclusions`
- `ValidateAllAssets.Edge.EmptyRulesNoDoublePrefixAndCollision`
- `ValidateAllAssets.Edge.CircularAndSelfDependencyTermination`
- `ValidateAllAssets.Audit.ReadOnlyVsAutoRenameAndRedirectors`
- `ValidateAllAssets.Audit.IncrementalCacheInvalidatesDependents`
- `ValidateAllAssets.Optimization.DiamondGraphSingleVisit`
- `ValidateAllAssets.Optimization.ChangedOnlySkipsUnchangedBatch`
