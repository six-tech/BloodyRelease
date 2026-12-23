---
title: "BloodyRelease"
description: "Automated release management for Blood packages: SemVer bumping, Keep a Changelog generation, release PRs, Git tags, GitHub/GitLab/Gitea releases, and Blood verification gates."
eyebrow: "Release automation for Blood"
headline: "Automate Blood package releases from commit to Git tag."
lede: >-
  BloodyRelease is a Blood-native port of release-plz v0.5.0 built exclusively for Blood packages
  (package.blood, workspace.blood, package.lock). It computes SemVer bumps from Conventional
  Commits, updates changelogs, opens release PRs, runs Blood verification checks, and publishes
  Git tags and forge releases with zero unsafe code and audited OS TLS.
install: |-
  blood build --opt 3 pkg/bloody_cli -o dist/bloody-release
facts:
  - { label: "Upstream parity", value: "release-plz v0.5.0" }
  - { label: "Core capabilities", value: "caps: [] (pure)" }
  - { label: "Unsafe code", value: "0 unsafe / 0 std.Unsafe" }
  - { label: "TLS transport", value: "WinHTTP / NSURLSession / libcurl" }
  - { label: "Forges", value: "GitHub, GitLab, Gitea" }
  - { label: "Package model", value: "Blood + Git tags" }
heroTitle: "bloody-release.toml"
heroLang: "toml"
heroCode: |
  [workspace]
  pr_branch_prefix = "bloody-release-"
  pr_labels = ["release"]
  release_always = false
  verify_check = true
  verify_lint = true
  verify_test = true

  [[package]]
  name = "my_app"
  changelog_include = ["my_core"]

  [changelog]
  protect_breaking_commits = true
  sort_commits = "newest"
features:
  - title: "Conventional Commits & SemVer"
    text: "Automatic 0.0.x, 0.x, 1.x, and prerelease version bumps, breaking-change detection, and custom major/minor/no-increment regex rules."
    link: ./docs/changelog/format.md
  - title: "Release PRs & Verified Commits"
    text: "Opens and updates release PRs with version bumps, updated changelogs, and Blood verification summaries, including GitHub GraphQL verified commits."
    link: ./docs/usage/release-pr.md
  - title: "Git-Tag & Forge Releases"
    text: "Releases packages in topological dependency order, creating Git tags and GitHub, GitLab, or Gitea releases with configurable templates."
    link: ./docs/usage/release.md
  - title: "Lossless Blood Manifest Patching"
    text: "Parses single package.blood and workspace.blood manifests and patches version strings and .Git tags by byte span without disturbing comments or formatting."
    link: ./docs/verify-gate.md
  - title: "Audited OS TLS & Zero Unsafe"
    text: "Live HTTPS requests run through WinHTTP, NSURLSession, or libcurl behind a thin C23 extern service with zero std.Unsafe and zero unaudited pkg/tls."
    link: ./docs/github/security.md
  - title: "GitHub Actions & GitLab CI"
    text: "Drop-in workflows with split release and release-pr jobs, concurrency guards, pinned toolchains, and machine-readable JSON outputs."
    link: ./docs/github/quickstart.md
next:
  - { title: "Introduction", text: "See how BloodyRelease turns every merge into a safe, reviewable release PR.", link: ./docs/intro.md }
  - { title: "CLI Usage", text: "Run update, release-pr, release, set-version, init, completions, and schema generation.", link: ./docs/usage/index.md }
  - { title: "Configuration", text: "Customize workspace defaults, package overrides, verification gates, and changelog templates.", link: ./docs/config.md }
  - { title: "GitHub Actions Quickstart", text: "Automate Blood releases and release PRs on every push to main.", link: ./docs/github/quickstart.md }
---

## How BloodyRelease works

Every push to your default branch drives a predictable, two-step release cycle backed by a single immutable `ReleasePlan`:

1. **`bloody-release release-pr`** inspects commits since the latest Git tag, bumps versions in `package.blood` (or `workspace.blood`), updates `CHANGELOG.md`, runs the Blood verification gate, and opens or updates a release Pull Request.
2. **`bloody-release release`** runs after you merge the PR, creating Git tags in topological dependency order and publishing GitHub, GitLab, or Gitea releases with notes extracted straight from the changelog.

```mermaid
flowchart TB
    commit["Commit pushed to main"] --> pr["bloody-release release-pr"]
    pr --> plan["ReleasePlan SSOT (SemVer + Changelog + Manifest patches)"]
    plan --> open["Open or update Release PR"]
    open --> merge["Maintainer reviews & merges PR"]
    merge --> rel["bloody-release release"]
    rel --> tag["Git tags (topological order) + Forge releases"]
```

Read the [Introduction](./docs/intro.md) for the full feature tour and workspace architecture.

## Build the CLI and run locally

Prerequisites are Blood `0.0.19` and `git`. On Linux, install `clang` and `libcurl4-openssl-dev` for `pkg/bloody_http`.

```sh
blood build --opt 3 pkg/bloody_cli -o dist/bloody-release
./dist/bloody-release update
./dist/bloody-release release-pr --forge github
./dist/bloody-release release --dry-run
```

See [Installation](./docs/usage/installation.md) and [CLI Usage](./docs/usage/index.md) for every subcommand and flag.

## Zero-configuration defaults

BloodyRelease works without a config file. When you want custom behavior, add `bloody-release.toml` (or `.bloody-release.toml` / `.config/bloody-release.toml`; `release-plz.toml` filenames are also accepted as a fallback):

```toml
[workspace]
git_tag_name = "{{ package }}-v{{ version }}"
git_release_type = "auto"
verify_check = true
verify_lint = true
verify_test = true
```

Explore every option in [Configuration](./docs/config.md).

## Capability-tiered Blood architecture

BloodyRelease splits pure domain logic from host I/O using Blood `service` contracts:

- `pkg/bloody_core` (`caps: []`) — Conventional Commits, SemVer bumping, `WorkspaceGraph`, Kahn `release_order`, `RepoUrl`, strict TOML `Config`, changelog/Tera templates, and Forge protocol codecs.
- `pkg/bloody_blood` (`caps: []`) — Blood manifest/workspace discovery, lossless byte-span patching, `package.lock` diffing, `.gitignore`-aware `copy_dir`, and verification gate planning.
- `pkg/bloody_http` (`caps: [.Net]` + `ffi`) — Thin C23 `extern service` wrapping WinHTTP, `NSURLSession`, and `libcurl` with zero `std.Unsafe`.
- `pkg/bloody_host` — `Git.Hybrid`, `Http.Native`, `Process.System`, `Fs.System`, `Clock.System`, and `Diagnostics.Log`.
- `pkg/bloody_cli` — `bloody-release` binary (`@derive(cli.Command)`) and full deterministic test suite.
