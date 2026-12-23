---
title: "Releasing binaries"
description: "Build and attach platform binaries, source archives, and SHA256SUMS.txt to GitHub Releases on version tags."
group: Extra
order: 310
---

`bloody-release release` creates Git tags and forge releases once from a single CI runner. Compiling platform-specific binaries belongs in a separate tag-triggered workflow (matching BloodyRelease's own `.github/workflows/release.yml`) so each OS matrix runner compiles natively.

## Tag-triggered binary release workflow

```yaml
name: Release

on:
  push:
    tags:
      - "v*.*.*"

permissions:
  contents: write

env:
  BLOOD_VERSION: "0.0.19"

jobs:
  build:
    name: Build & upload (${{ matrix.os }})
    runs-on: ${{ matrix.os }}
    strategy:
      fail-fast: false
      matrix:
        include:
          - os: ubuntu-24.04
            asset: my-cli-linux-x86_64
          - os: macos-15
            asset: my-cli-macos-arm64
    steps:
      - uses: actions/checkout@v7

      - name: Install Clang & libcurl (Linux)
        if: runner.os == 'Linux'
        run: |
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

      - name: Build CLI binary & checksum
        run: |
          set -euo pipefail
          mkdir -p dist
          blood build --opt 3 pkg/my_cli -o "dist/${{ matrix.asset }}"
          (cd dist && sha256sum "${{ matrix.asset }}" > "${{ matrix.asset }}.sha256")

      - name: Upload to GitHub Release
        env:
          GH_TOKEN: ${{ github.token }}
        run: |
          gh release upload "${GITHUB_REF_NAME}" "dist/${{ matrix.asset }}" "dist/${{ matrix.asset }}.sha256" --clobber
```

:::caution Triggering from `bloody-release release`
If tags are pushed by `bloody-release release` inside GitHub Actions using the default `GITHUB_TOKEN`, this workflow will not fire automatically. Use a fine-grained PAT or GitHub App token (see [GitHub token](../github/token.md)).
:::
