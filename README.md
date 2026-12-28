# Validate All Assets

> Configurable **Unreal Engine 5.8+** Editor Utility plugin auditing `/Game` and project-owned `Plugins/` for corrupt assets, broken/circular dependencies, redirectors, and multi-convention naming rules — with incremental caching and batched `IAssetTools` rename + fixup chaining.

[![UE 5.8+](https://img.shields.io/badge/Unreal%20Engine-5.8%2B-black.svg?logo=unrealengine)](https://www.unrealengine.com)
[![Tests](https://img.shields.io/badge/Tests-11%2F11%20Passing-brightgreen.svg)](docs/USER_GUIDE.md#verified-automation-tests)
[![License: MIT](https://img.shields.io/badge/License-MIT-gold.svg)](LICENSE)
[![Editor Only](https://img.shields.io/badge/Module-Editor--Only-zinc.svg)](docs/ARCHITECTURE.md)

![ValidateAllAssets Banner](Resources/social-preview.png)

## Highlights
- **Multi-Convention Naming Rules**: Multiple rules per `EAssetType` with `ClassNameFilter`, `FolderPathFilter`, regex, and severity.
- **Incremental Changed-Only Cache (Default ON)**: Skips unchanged clean assets via `ValidationCache.json` and invalidates transitive reverse dependents.
- **Read-Only Audit + Explicit Fixup**: Batched collision-safe `IAssetTools::RenameAssets` + `FixupReferencers` chaining.
- **Pre-Compiled Win64**: Drop-in `.dll` + `.modules` included.

## How It Works

```mermaid
flowchart LR
    Btn["Editor Toolbar Action"] --> Scope["Collect Scan Paths (/Game + Project Plugins)"]
    Scope --> Cache{"Changed-Only Cache?"}
    Cache -->|Unchanged Clean| Skip["Skip Asset"]
    Cache -->|Changed / Reverse Dep| Checks["Run 5 Checks: Corrupt, Deps, Cycles, Redirectors, Naming"]
    Checks --> Report["Summary Dialog + JSON Report + ValidationCache.json"]
    Checks -.->|Opt-in Apply Fixup| Fixup["Batch IAssetTools Rename + Redirector Fixup"]
```

## Quick Install
1. Download `ValidateAllAssets-UE5.8-v1.0.0.zip` from [Releases](https://github.com/1SHAMAY1/Plugin-ValidateAllAssets/releases/tag/v1.0.0) (or clone into `Plugins/ValidateAllAssets/`).
2. Enable **ValidateAllAssets** under **Edit > Plugins > Editor**.

## Documentation
| Guide | Description |
| :--- | :--- |
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | Editor commands, settings, naming rules, and tests |
| [docs/API_REFERENCE.md](docs/API_REFERENCE.md) | Full C++ & Blueprint API reference (signatures, access & purpose) |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Rule evaluation, cache invalidation BFS, and fixup pipeline |
| [CHANGELOG.md](CHANGELOG.md) | Version history and release notes |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to contribute, code style, and PR checklist |
| [SECURITY.md](SECURITY.md) | Private vulnerability reporting |

---
Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) · [MIT License](LICENSE) · [Shankharaj Datta](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)
