---
title: "Input options"
description: "CLI flags and environment variables for running bloody-release in GitHub Actions."
group: GitHub Actions
order: 130
---

When running `bloody-release` in GitHub Actions, configure behavior with CLI flags and environment variables:

| Option / Env var | Purpose |
|---|---|
| `release-pr` / `release` | Subcommand to execute (split into two jobs; see [Quickstart](./quickstart.md)). |
| `--manifest-path <path>` | Path to `workspace.blood` or `package.blood` when not at repository root. |
| `--config <path>` | Explicit config file path (defaults to searching `bloody-release.toml`, `.bloody-release.toml`, `.config/bloody-release.toml`, then `release-plz.toml` fallbacks). |
| `--forge <kind>` | Target Git forge: `github` (default), `gitlab`, or `gitea`. |
| `--dry-run` | Compute the release plan without creating tags, releases, or PR changes. |
| `--no-verify` | Skip the Blood verification gate (`blood check`, `blood lint`, `blood test`). |
| `-v` / `-vv` / `-vvv` | Increase diagnostic logging verbosity. |
| `-o json` | Emit JSON output on stdout for downstream workflow steps. |
| `GITHUB_TOKEN` (or `--git-token`) | Forge API token stored in repository secrets (never hardcoded or logged). |
| `BLOOD_VERSION` | Pinned Blood compiler version (e.g. `"0.0.19"`) used by the verification gate. |

## Example with custom paths

```yaml
- name: Run bloody-release release-pr
  run: |
    bloody-release release-pr \
      --forge github \
      --manifest-path packages/my_lib/package.blood \
      --config .config/bloody-release.toml \
      -v
  env:
    GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
```
