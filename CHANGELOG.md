# Changelog

## [1.0.0] - 2026-12-28

### Added
- Initial tagged GitHub Release with automated per-engine-version .zip packaging (UE 5.3, UE 5.4, UE 5.5).
- 1-click Editor Utility plugin recursively auditing /Game via IAssetRegistry for missing references, broken dependencies, and naming convention violations with automated in-place prefix/suffix fixing.
- Pre-compiled Win64 editor binaries included (.dll + .modules), excluding .pdb debug symbols from release archives.
- Cross-link to Unreal Essential Suite portal and automated .github/workflows/release.yml workflow.
