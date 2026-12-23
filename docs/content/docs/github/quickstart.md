---
title: "Quickstart"
description: "Set up a two-job GitHub Actions workflow that runs bloody-release release and release-pr on every push to main."
group: GitHub Actions
order: 120
---

This guide configures GitHub Actions to run both [`bloody-release release`](../usage/release.md) and [`bloody-release release-pr`](../usage/release-pr.md) on every push to `main`.

## 1. Enable PR creation permissions

In your repository settings, open **Settings -> Actions -> General -> Workflow permissions** and enable **Allow GitHub Actions to create and approve pull requests**.

No separate package-registry token is required because Blood packages are distributed via Git tags and forge releases.

## 2. Create `.github/workflows/bloody-release.yml`

```yaml
name: BloodyRelease

on:
  push:
    branches:
      - main

env:
  BLOOD_VERSION: "0.0.19"

jobs:
  bloody-release-release:
    name: Release Blood packages
    runs-on: ubuntu-24.04
    permissions:
      contents: write
      pull-requests: read
    steps:
      - name: Checkout repository
        uses: actions/checkout@v7
        with:
          fetch-depth: 0
          persist-credentials: false

      - name: Install Clang & libcurl dev headers
        run: |
          set -euo pipefail
          sudo apt-get update
          sudo apt-get install -y clang libcurl4-openssl-dev

      - name: Install Blood v${{ env.BLOOD_VERSION }}
        run: |
          set -euo pipefail
          tmp=$(mktemp -d)
          trap 'rm -rf "$tmp"' EXIT
          curl -fsSL https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh -o "$tmp/install.sh"
          sh "$tmp/install.sh" --version "$BLOOD_VERSION"
          echo "$HOME/.blood/bin" >> "$GITHUB_PATH"

      - name: Install bloody-release
        run: |
          set -euo pipefail
          curl -fsSL https://github.com/six-tech/BloodyRelease/releases/latest/download/bloody-release -o /usr/local/bin/bloody-release
          chmod +x /usr/local/bin/bloody-release

      - name: Run bloody-release release
        run: bloody-release release --forge github
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}

  bloody-release-pr:
    name: Update release PR
    runs-on: ubuntu-24.04
    permissions:
      contents: write
      pull-requests: write
    concurrency:
      group: bloody-release-pr-${{ github.ref }}
      cancel-in-progress: false
    steps:
      - name: Checkout repository
        uses: actions/checkout@v7
        with:
          fetch-depth: 0
          persist-credentials: false

      - name: Install Clang & libcurl dev headers
        run: |
          set -euo pipefail
          sudo apt-get update
          sudo apt-get install -y clang libcurl4-openssl-dev

      - name: Install Blood v${{ env.BLOOD_VERSION }}
        run: |
          set -euo pipefail
          tmp=$(mktemp -d)
          trap 'rm -rf "$tmp"' EXIT
          curl -fsSL https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh -o "$tmp/install.sh"
          sh "$tmp/install.sh" --version "$BLOOD_VERSION"
          echo "$HOME/.blood/bin" >> "$GITHUB_PATH"

      - name: Install bloody-release
        run: |
          set -euo pipefail
          curl -fsSL https://github.com/six-tech/BloodyRelease/releases/latest/download/bloody-release -o /usr/local/bin/bloody-release
          chmod +x /usr/local/bin/bloody-release

      - name: Run bloody-release release-pr
        run: bloody-release release-pr --forge github
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
```

:::tip Guard against forks
Add `if: ${{ github.repository_owner == 'YOUR_ORG' }}` to both jobs so workflows do not fail when pushed to forks without release permissions.
:::

## Why two jobs and `concurrency`?

- `fetch-depth: 0` fetches full Git history so `release-pr` and `release` can inspect tags, merge parents, and commit ranges accurately.
- `bloody-release-pr` uses a `concurrency` group with `cancel-in-progress: false` so two pushes never race to open duplicate release PRs.
- `bloody-release-release` intentionally omits the PR `concurrency` group so queued releases are never skipped during rapid merges.

For triggering downstream CI checks on release PRs or tags, read [GitHub token](./token.md).
