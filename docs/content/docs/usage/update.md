---
title: "update"
description: "Update Blood package versions and changelogs locally based on unreleased Git commits."
group: CLI Usage
order: 40
---

The `bloody-release update` command analyzes unreleased changes since each package's previous Git tag and updates package manifests and changelogs locally without committing.

## What `update` does

1. Discovers the workspace or single package from `workspace.blood` or `package.blood` via `pkg/bloody_blood`.
2. Builds a dense `PackageId(u32)` `WorkspaceGraph` and orders packages topologically with cycle detection.
3. Compares each package's `.gitignore`-filtered files (and workspace/path dependencies) against the latest matching Git tag.
4. Prunes commits already replayed via merge parents so changelogs stay accurate across merge commits.
5. Runs the configured [Blood verification gate](../verify-gate.md) (`blood check`, `blood lint`, `blood test`) when enabled.
6. Computes each package's next SemVer version using [Conventional Commits](../changelog/format.md) and any `version_group` alignment.
7. Losslessly patches `version: "X.Y.Z"` and `.Git { tag, version }` entries in `package.blood`, preserving comments, whitespace, and line endings.
8. Prepends the newly rendered release section to `CHANGELOG.md` (preserving `\r\n` vs `\n`), honoring `changelog_include` and shared-changelog ordering.

## Common flags

| Flag | Purpose |
|---|---|
| `-p`, `--package <name>` | Limit the update to specific package(s). |
| `--allow-dirty` | Proceed even if the working tree has uncommitted changes. |
| `--no-changelog` | Bump versions without updating `CHANGELOG.md`. |
| `--no-verify` | Skip the Blood verification gate during this run. |
| `--dry-run` | Compute and display planned updates without modifying files. |
| `--manifest-path <path>` | Path to `package.blood` or `workspace.blood`. |
| `--config <path>` | Path to `bloody-release.toml`. |

## Examples

```sh
# Update all changed packages in the current workspace
bloody-release update

# Preview planned bumps without touching manifests
bloody-release update --dry-run

# Update a single package while allowing uncommitted edits
bloody-release update -p my_core --allow-dirty
```

Run `bloody-release update --help` to see all supported flags.
