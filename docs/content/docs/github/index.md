---
title: "GitHub Actions"
description: "Run BloodyRelease automatically in GitHub Actions to manage release PRs, Git tags, and GitHub Releases for Blood repositories."
group: GitHub Actions
order: 110
---

The most reliable way to automate Blood package releases is running `bloody-release` inside GitHub Actions on every push to `main`.

This section covers:

- [Quickstart](./quickstart.md) — Drop-in split-job workflow (`release` and `release-pr`) matching Six's CI conventions.
- [Input options](./input.md) — CLI flags and environment variables controlling manifest path, forge, config, and dry-run behavior.
- [Output values](./output.md) — Reading `-o json` outputs to tag merged PRs, post announcements, or commit follow-up files.
- [GitHub token](./token.md) — Using `GITHUB_TOKEN`, fine-grained PATs, or GitHub Apps so release PRs and tags trigger downstream CI.
- [Keeping workflows up to date](./update.md) — Dependabot configuration for GitHub Actions.
- [Advanced configuration](./advanced.md) — Submodules, merge commit settings, extra checks, closing stale PRs, and scheduled runs.
- [Security](./security.md) — Action SHA pinning, secret hygiene, and audited OS TLS.
- [Persist credentials](./persist-credentials.md) — When to enable `persist-credentials: true` for signed tags or extra Git pushes.
