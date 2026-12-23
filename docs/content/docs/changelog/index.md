---
title: "Changelog"
description: "Overview of BloodyRelease's built-in Keep a Changelog generator and Tera-compatible template engine."
group: Changelog
order: 220
---

BloodyRelease ships a pure `caps: []` changelog parser and flat-AST Tera-compatible template engine inside `pkg/bloody_core`.

- Precompiles every `pkg/regex` rule once per `ChangelogConfig` (never inside commit loops).
- Uses pure UTC `std.time` civil date formatting (no ambient `.Clock` capability required).
- Preserves exact `\r\n` vs `\n` line endings when prepending to existing `CHANGELOG.md` files.
- Coordinates shared changelogs in topological release order so multiple packages updating one file never overwrite each other.

Explore this section:

- [Format](./format.md) — Conventional Commits rules, template context JSON, footers, and breaking changes.
- [Examples](./examples.md) — Default Keep a Changelog config, scoped emoji config, contributors list, and Git diff links.
- [Tips and tricks](./tips-and-tricks.md) — Ordering sections, filtering duplicates, and hiding merge commits.

:::info
Defaults work well out of the box. You only need `[changelog]` in `bloody-release.toml` when customizing headings, grouping, or templates.
:::
