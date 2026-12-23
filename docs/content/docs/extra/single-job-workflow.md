---
title: "Single-job workflow"
description: "Understand the concurrency trade-offs of running release and release-pr inside one GitHub Actions job."
group: Extra
order: 330
---

The [GitHub Actions Quickstart](../github/quickstart.md) runs `bloody-release release` and `bloody-release release-pr` as two separate jobs so only `release-pr` carries a `concurrency` group.

If you prefer a single job, you can invoke both sequentially:

```yaml
jobs:
  bloody-release:
    runs-on: ubuntu-24.04
    permissions:
      contents: write
      pull-requests: write
    steps:
      - uses: actions/checkout@v7
        with:
          fetch-depth: 0
          persist-credentials: false
      - name: Run release then release-pr
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
        run: |
          bloody-release release --forge github
          bloody-release release-pr --forge github
```

:::warning Not recommended for busy repositories
Combining both commands creates a concurrency dilemma: without a `concurrency` group, parallel pushes race to update the release PR; with one, rapid merges can serialize or skip a release check. Prefer the two-job layout from [Quickstart](../github/quickstart.md).
:::
