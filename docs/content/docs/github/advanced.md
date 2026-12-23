---
title: "Advanced configuration"
description: "Configure submodules, merge commit messages, extra Blood verification checks, stale PR cleanup, and scheduled runs in GitHub Actions."
group: GitHub Actions
order: 170
---

## Git submodules

If your Blood workspace includes Git submodules, enable recursive checkout:

```yaml
- name: Checkout repository
  uses: actions/checkout@v7
  with:
    fetch-depth: 0
    persist-credentials: false
    submodules: recursive
```

## Preserve PR titles and bodies in merge commits

Under **Settings -> General -> Pull Requests**, configure your default squash or merge commit message to include the PR title and description so changelog context stays rich even after squash merges.

## Run additional checks before releasing

BloodyRelease already runs the configured [Blood verification gate](../verify-gate.md) (`blood check`, `blood lint`, `blood test`). If you also want cross-OS tests or benchmarks before releasing, prefer running them in a separate PR check workflow (`ci.yml`) so checks run in parallel with `release-pr`.

You can also run an extra step directly before `bloody-release release`:

```yaml
- name: Run release benchmarks
  run: blood bench -k bench_ --samples 7

- name: Run bloody-release release
  run: bloody-release release --forge github
  env:
    GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
```

## Close stale release PRs before opening a fresh one

If you prefer fresh PRs over force-updated bot branches:

```yaml
- name: Close old release PR
  env:
    GH_TOKEN: ${{ secrets.GITHUB_TOKEN }}
  run: |
    pr=$(gh pr list --state open --json number,headRefName --jq '.[] | select(.headRefName | startswith("bloody-release-")) | .number')
    if [ -n "$pr" ]; then
      gh pr close "$pr"
    fi
```

## Run on a schedule

Trigger `release-pr` weekly instead of on every push:

```yaml
on:
  schedule:
    - cron: "0 0 * * MON"
```

Always quote cron expressions in YAML because `*` is a special character.
