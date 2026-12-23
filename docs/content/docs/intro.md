---
title: "Introduction"
description: "Automate Blood package versioning, changelogs, release Pull Requests, Git tags, and forge releases without manual mistakes."
group: Start
order: 10
---

Releasing Blood packages manually is repetitive and error-prone. For every package in a workspace you have to:

- Bump `version: "X.Y.Z"` in `package.blood` (and update `.Git { tag, version }` edges for dependents).
- Update `CHANGELOG.md` with every user-facing change since the previous release.
- Run `blood check`, `blood lint`, and `blood test --release` in dependency order.
- Create and push Git tags and publish GitHub, GitLab, or Gitea releases.

**BloodyRelease** is a Blood-native port of [release-plz](https://github.com/release-plz/release-plz) v0.5.0 designed exclusively for Blood packages (`package.blood`, `workspace.blood`, `package.lock`, and Git-tag releases). It turns releasing into reviewing and merging a Pull Request.

## Key features

- **Version bumping from [Conventional Commits](https://www.conventionalcommits.org/)** — Supports `0.0.x`, `0.x`, `1.x`, and prerelease rules, `!` and `BREAKING CHANGE:` footers, plus custom major/minor/no-increment regexes.
- **Built-in Keep a Changelog & Tera-compatible engine** — Pure `caps: []` template engine with CRLF preservation, precompiled `pkg/regex` commit/text/link processors, pure UTC `std.time` dates, and shared-changelog coordination.
- **Blood verification gate** — Replaces Cargo's `cargo-semver-checks` with configurable `blood check`, scoped `blood lint`, and `blood test --release` verification before release. See [Blood Verification Gate](./verify-gate.md).
- **Lossless Blood manifest patching** — Edits `version:` strings and `.Git` dependency tags by exact UTF-8 byte spans while preserving comments (`//`, `///`), indentation, trailing commas, and line endings.
- **Multi-package `workspace.blood` support** — Builds a dense `PackageId(u32)` dependency graph, detects dependency cycles, and releases packages in topological order.
- **Zero configuration required** — Sensible defaults work out of the box, with optional strict TOML configuration in `bloody-release.toml` (and `release-plz.toml` fallback).
- **Audited OS TLS & zero `unsafe`** — Live HTTPS calls carrying tokens use WinHTTP (Windows), `NSURLSession` (macOS), or `libcurl` + OpenSSL (Linux) via a C23 `extern service` slice ABI. No unaudited `pkg/tls`, `pkg/http/tls`, or `std.crypto` is used in production.
- **GitHub, GitLab, and Gitea releases** — Opens release PRs/MRs (including GitHub GraphQL verified commits), tags each released package, and creates forge releases.

## The automated release flow

```mermaid
flowchart TB
    push["Push or merge to main"] --> pr["bloody-release release-pr"]
    pr --> diff["Compare package files against latest Git tag"]
    diff --> bump["Compute next SemVer + Changelog + verify gate"]
    bump --> open["Create or update Release PR"]
    open --> review["Maintainer reviews, edits if needed, and merges"]
    review --> rel["bloody-release release"]
    rel --> publish["Create Git tags + GitHub / GitLab / Gitea releases"]
```

1. On every commit to `main`, CI runs `bloody-release release-pr`.
2. The release PR summarizes every package update, breaking change, verification outcome, and changelog diff.
3. You review and merge the PR whenever you are ready to ship.
4. CI runs `bloody-release release`, tagging each updated package in dependency order and creating its forge release.

## Next steps

- Follow [Installation](./usage/installation.md) to build `bloody-release` or add `bloody_core` to your workspace.
- Browse [CLI Usage](./usage/index.md) for `update`, `release-pr`, `release`, `set-version`, and `init`.
- Set up CI with the [GitHub Actions Quickstart](./github/quickstart.md) or [GitLab CI](./gitlab.md).
- Read [Why BloodyRelease](./why.md) to compare BloodyRelease with manual tagging and other release tools.
