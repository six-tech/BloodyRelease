---
title: "CLI Usage"
description: "Overview of all bloody-release CLI subcommands, global logging flags, and JSON output modes."
group: CLI Usage
order: 20
---

`bloody-release` updates versions, changelogs, release Pull Requests, Git tags, and forge releases for Blood packages by analyzing your Git history and `package.blood` / `workspace.blood` manifests.

## Primary commands

- [`bloody-release update`](./update.md) — Updates versions and changelogs locally without committing.
- [`bloody-release release-pr`](./release-pr.md) — Runs `update` in a branch and opens or updates a GitHub, GitLab, or Gitea Pull Request / Merge Request.
- [`bloody-release release`](./release.md) — Verifies, tags, and creates forge releases for all unreleased packages in topological order.

## Utility commands

- [`bloody-release init`](./init.md) — Scaffolds `bloody-release.toml` and GitHub Actions release workflows for a Blood repository.
- [`bloody-release set-version`](./set-version.md) — Explicitly sets the version of one or more workspace packages in `package.blood` and `CHANGELOG.md`.
- [`bloody-release generate-completions`](./shell-completion.md) — Generates shell completion scripts for `bash`, `zsh`, and `fish`.
- [`bloody-release generate-schema`](./generate-schema.md) — Outputs the JSON Schema for `bloody-release.toml` IDE validation and autocomplete.
- `bloody-release check-updates` — Reports packages that have unreleased changes without modifying files.

## Global flags

| Flag | Purpose |
|---|---|
| `-v`, `-vv`, `-vvv` | Increase log verbosity (`INFO` default, `-v` verbose, `-vv` `DEBUG`, `-vvv` `TRACE`). |
| `-o json` | Emit machine-readable JSON on stdout (supported on `release-pr`, `release`, and `check-updates`). |
| `--config <path>` | Load an explicit TOML config file instead of searching default paths. |
| `--manifest-path <path>` | Point at a specific `package.blood` or `workspace.blood` manifest. |
| `--help` | Display command-specific flags and usage help. |

For diagnostic logging via environment variable, see [Troubleshooting](../troubleshooting.md#see-debug-logs).
