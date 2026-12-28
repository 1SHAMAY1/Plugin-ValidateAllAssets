# Validate All Assets for Unreal Engine 5

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8%2B-blue?logo=unrealengine&logoColor=white)](https://www.unrealengine.com/)
[![Tests](https://img.shields.io/badge/Automation%20Tests-3%2F3%20Passing-brightgreen)](#verified-automation-tests)
[![Pre-Compiled](https://img.shields.io/badge/Binaries-Win64%20Pre--Compiled%20Included-brightgreen)](README.md)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Author](https://img.shields.io/badge/Author-Shankharaj%20Datta-blue?logo=linkedin)](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)
[![Category](https://img.shields.io/badge/Category-Editor%20Utility-orange)](#features--capabilities)

A lightweight, 1-click Editor Utility plugin for **Unreal Engine 5.8+** that recursively audits your `/Game` directory for missing references and naming convention violations — with **safe, redirector-preserving prefix and suffix correction** via `IAssetTools::RenameAssets`.

> [!TIP]
> **Zero Compilation Required for Blueprint Users**: Pre-compiled Win64 editor binaries (`.dll` + `.modules`) for Unreal Engine 5.8 are included at the repository root.

---

## The Problem in Unreal Engine Projects

As game projects scale, asset hygiene quickly becomes a nightmare:
- **Packaging Failures & Build Breaks**: Ghost assets and missing references cause Cook & Package tasks to fail late in production.
- **Messy Project Hierarchies**: Artists and designers import meshes, textures, and sounds with arbitrary naming (e.g., `rock_01` instead of `SM_Rock_01`), breaking project standards.
- **Manual Renaming Burnout**: Right-clicking and renaming hundreds of assets wastes hours of developer time.

**ValidateAllAssets solves this with a single click from your Level Editor Toolbar.**

---

## Features & Capabilities

- **Missing Reference Detection**: Queries `IAssetRegistry` recursively under `/Game` to locate corrupted, deleted, or unresolvable assets before packaging.
- **12 `EAssetType` Categories**: Automatically classifies assets across:
  - `BP` (Blueprints), `Animation` (including `AnimBlueprint` checked before `Blueprint`), `Material` (includes `Material` and `MaterialInstance` assets under a single `Material` enum entry)
  - `StaticMesh`, `SkeletalMesh`, `Texture`, `Sound`, `Particle`, `Niagara`, `Structure`, `Enum`, and `Other`
- **Safe Auto-Fix Renaming**: Automatically fixes non-compliant asset names via `IAssetTools::RenameAssets` with target-path collision checks and accurate `FixedPrefixes` / `FixedSuffixes` counters.
- **Configurable Project Settings**: Customize exact prefix and suffix rules per `EAssetType` in **Project Settings > Editor > ValidateAllAssetsSettings** (`UValidateAllAssetsSettings`).
- **Headless-Safe Summary Report**: Displays a modal summary dialog in interactive Editor sessions and logs results without blocking when running unattended (`FApp::IsUnattended()` or `GIsAutomationTesting`).

---

## How It Works

```mermaid
flowchart TD
    A[Click Toolbar Button / Window Menu] --> B[LoadSettings from UValidateAllAssetsSettings]
    B --> C[IAssetRegistry Query: Recursive /Game]
    C --> D[Iterate FAssetData in Project]
    D --> E{Can Load Asset?}
    E -->|No: Null Object| F[Log Missing Reference]
    E -->|Yes: Asset Loaded| G[GetAssetTypeFromClass via AssetClassPath]
    G --> H[ComputeExpectedAssetName]
    H --> I{Matches Standard?}
    I -->|Yes| J[Mark Valid Asset]
    I -->|No & No Collision| K[IAssetTools::RenameAssets]
    F --> L[Log Summary & Optional Modal Dialog]
    J --> L
    K --> L
```

---

## Installation & Quickstart

### 1. Installation
Clone or extract the repository directly into your project's `Plugins/` folder:
```text
YourProject/
└── Plugins/
    └── ValidateAllAssets/
        ├── ValidateAllAssets.uplugin
        ├── Binaries/Win64/
        ├── Resources/
        └── Source/
```
Open Unreal Editor and verify the plugin is enabled under **Edit > Plugins > Editor > ValidateAllAssets**.

### 2. How to Run Validation
Trigger validation from either:
- **Level Editor Toolbar**: Click the **Validate All Assets** icon on the Play toolbar.
- **Window Menu**: Select **Window > Window Layout > Validate All Assets**.

### 3. Customizing Naming Rules
Navigate to **Edit > Project Settings > Editor > ValidateAllAssetsSettings**:
- Define custom prefixes (e.g., `SM_` for Static Meshes, `BP_` for Blueprints, `M_` for Materials).
- Define custom suffixes (e.g., `_Inst` for Materials if desired).

---

## Verified Automation Tests

All **3/3** headless automation tests pass on **Unreal Engine 5.8.4** (`EXIT CODE: 0`):
- `ValidateAllAssets.Classification.PrecedenceOrder`
- `ValidateAllAssets.Naming.LoadSettingsAndNoDoublePrefix`
- `ValidateAllAssets.Settings.TrimExceedingEnumCount`

---

## Summary Output Dialog

Upon completing validation, a native editor notification provides an immediate audit breakdown:

```text
Asset validation complete.
Valid Assets: 1428
Missing References: 0
Missing Prefixes: 14 (Fixed: 14)
Missing Suffixes: 3 (Fixed: 3)
```

Detailed per-asset rename logs are written to the `Output Log` for version-control auditability.

---

## License & Attribution

Distributed under the **MIT License**. See [LICENSE](LICENSE) for details.

Created by **[Shankharaj Datta](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)**.

---

> Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) — [Live Web Portal & Docs](https://1shamay1.github.io/Unreal-Essential-Suite/)
