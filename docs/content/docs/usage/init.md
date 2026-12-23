---
title: "init"
description: "Initialize BloodyRelease configuration and GitHub Actions workflow files for a Blood repository."
group: CLI Usage
order: 70
---

The `bloody-release init` command scaffolds BloodyRelease for a Blood repository hosted on GitHub.

It generates:

- A starter `bloody-release.toml` configuration file with sensible Blood verification defaults (`verify_check`, `verify_lint`, `verify_test`).
- A GitHub Actions release workflow under `.github/workflows/` split into `release-pr` and `release` jobs, matching the [GitHub Actions Quickstart](../github/quickstart.md).

```sh
bloody-release init
```

:::info
Because Blood packages release through Git tags and forge releases (no separate registry token is required), `init` only needs repository write permissions via `GITHUB_TOKEN`, a fine-grained PAT, or a GitHub App token.
:::

For manual setup, token permissions, and concurrency tuning, follow the [GitHub Actions Quickstart](../github/quickstart.md).
