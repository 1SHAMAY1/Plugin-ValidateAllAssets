**ValidateAllAssets** is a lightweight, 1-click Editor Utility plugin for **Unreal Engine 5.8+** that recursively audits your `/Game` directory via `IAssetRegistry` for missing references and naming convention violations — with safe, redirector-preserving auto-fix renaming.

### Key Features
- **Recursive `/Game` Asset Audit**: Queries `IAssetRegistry` (`FARFilter`) across your project to catch unresolvable assets and broken references before cooking or packaging.
- **12-Category Class Classification**: Maps asset classes via `GetAssetTypeFromClass` across `EAssetType` (`BP`, `Material`, `Animation`, `StaticMesh`, `SkeletalMesh`, `Texture`, `Sound`, `Particle`, `Niagara`, `Structure`, `Enum`, `Other`).
- **Safe Redirector-Preserving Auto-Rename**: Automatically corrects missing prefixes and suffixes via `IAssetTools::RenameAssets` with target-path collision guards and accurate rename counters.
- **Configurable Project Settings**: Customize prefix and suffix rules per `EAssetType` in **Project Settings > Editor > ValidateAllAssetsSettings** (`UValidateAllAssetsSettings`).
- **Headless-Safe Reporting**: Displays a summary dialog interactively in the Editor and skips modal blocking when running unattended (`FApp::IsUnattended()` or `GIsAutomationTesting`).

### Bug Fixes & Hardening (v1.0.0)
- **Settings Loading Fixed**: Now calls `LoadSettings()` at the start of `ValidateAllAssets()` so configured prefixes and suffixes actually apply.
- **UE 5.8 `FAssetData` Migration**: Replaced removed `FAssetData::AssetClass` and `FAssetData::ObjectPath` with `AssetClassPath.GetAssetName()` and `GetObjectPathString()`.
- **Classification Precedence Fixed**: Checks `Anim` before `Blueprint` so `AnimBlueprint` is classified as `EAssetType::Animation` instead of being swallowed by `EAssetType::BP`.
- **Safe Renaming & Collision Guard**: Replaced raw `LoadedAsset->Rename()` with `IAssetTools::RenameAssets`, skips renames when the target object path already exists, and increments `FixedPrefixes`/`FixedSuffixes` only when the rename succeeds.
- **Headless Safety**: Guarded `FMessageDialog::Open` behind `!FApp::IsUnattended() && !GIsAutomationTesting`.

### Technical Specs
- **Engine Version**: Unreal Engine 5.8+ (root plugin layout; legacy `5.3`/`5.4`/`5.5` folders removed)
- **Platform**: Win64 Pre-Compiled (`.dll` + `.modules` included; zero `.pdb` bloat)
- **Verified Tests**: `3/3` headless automation tests passing on UE 5.8.4 (`EXIT CODE: 0`)
- **License**: MIT

### Quick Installation
1. Download `ValidateAllAssets-UE5.8-v1.0.0.zip` below.
2. Extract the `ValidateAllAssets` folder into `<YourProject>/Plugins/`.
3. Open Unreal Editor and confirm **ValidateAllAssets** is enabled under **Edit > Plugins > Editor**.

---

Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) — [Live Web Portal & Docs](https://1shamay1.github.io/Unreal-Essential-Suite/)
