---
title: "Extra"
description: "Additional workflows and configuration patterns for Blood workspaces using BloodyRelease."
group: Extra
order: 300
---

Recipes for extending BloodyRelease across larger Blood workspaces and CI pipelines:

- [Releasing binaries](./releasing-binaries.md) — Build and attach cross-platform CLI binaries on `v*.*.*` tags with `SHA256SUMS.txt`.
- [Single changelog](./single-changelog.md) — Maintain one root `CHANGELOG.md` for a single flagship package or the whole workspace.
- [Single-job workflow](./single-job-workflow.md) — Trade-offs of combining `release` and `release-pr` into one CI job.
- [Single Git tag](./single-tag.md) — Emit one release tag for a multi-package Blood workspace.
- [Retracted tags](./retracted-tags.md) — Recover cleanly when a published Git tag must be withdrawn or superseded.
