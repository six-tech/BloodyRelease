---
title: "Configuration"
description: "Complete reference for bloody-release.toml workspace defaults, package overrides, Blood verification gates, and changelog customization."
group: Guides
order: 210
---

BloodyRelease works out of the box with no configuration file. When you want to customize behavior, add a TOML file in the directory where you run `bloody-release` (checked in this order; first existing file wins):

1. `bloody-release.toml`
2. `.bloody-release.toml`
3. `.config/bloody-release.toml`
4. `release-plz.toml`
5. `.release-plz.toml`
6. `.config/release-plz.toml`

Pass `--config <path>` to load an explicit file instead. Unknown fields, duplicate `[[package]]` names, invalid durations, invalid regexes, and combining `workspace.changelog_config` with inline `[changelog]` are rejected immediately with a `ConfigError`.

## Example

```toml
[workspace]
allow_dirty = false
changelog_update = true
dependencies_update = false
git_release_enable = true
git_tag_enable = true
git_release_type = "auto"
pr_branch_prefix = "bloody-release-"
pr_labels = ["release"]
publish_timeout = "10m"
release_always = false
release_commits = "^feat[(:]"
verify_check = true
verify_lint = true
verify_test = true

[[package]]
name = "bloody_cli"
changelog_include = ["bloody_core", "bloody_blood"]
changelog_path = "CHANGELOG.md"

[[package]]
name = "internal_tool"
release = false

[changelog]
protect_breaking_commits = true
sort_commits = "newest"
```

## The `[workspace]` section

Global defaults inherited by every package in the workspace:

### `allow_dirty`

- `false` *(default)*: Fail `update` / `release-pr` if uncommitted changes exist.
- `true`: Allow updating a dirty working tree.

### `changelog_config`

Optional legacy path field. Cannot be specified together with an inline `[changelog]` section. Prefer configuring `[changelog]` directly in `bloody-release.toml`.

### `changelog_path`

Relative path to the changelog file from the repository root. Defaults to `CHANGELOG.md` alongside each package's `package.blood`. Setting the same path for multiple packages enables a [shared changelog](./extra/single-changelog.md).

### `changelog_update`

- `true` *(default)*: Prepend release notes to `CHANGELOG.md`.
- `false`: Skip changelog updates.

### `dependencies_update`

- `false` *(default)*: Update only workspace package versions.
- `true`: Also refresh dependency lock metadata when supported by the workflow.

### `custom_major_increment_regex`

Regex triggering a **major** bump (even for `0.x` versions). Matched against the commit type for Conventional Commits, or the full message otherwise.

### `custom_minor_increment_regex`

Regex triggering a **minor** bump (for example, `"^minor|^enhancement"`).

### `no_increment_regex`

Regex matching commits that should not bump the version (for example, `"^chore|^ci"`).

### `features_always_increment_minor`

- `false` *(default)*: In `0.x` versions, `feat:` bumps patch (`0.x.(y+1)`) per SemVer 0.x rules.
- `true`: `feat:` bumps minor even for `0.x` packages.

### `breaking_always_increment_major`

- `false` *(default)*: In `0.x` versions, breaking changes bump minor (`0.(x+1).0`).
- `true`: Breaking changes bump major (`1.0.0`) even for `0.x` packages.

### `git_release_enable`

- `true` *(default)*: Create a GitHub, GitLab, or Gitea release for each created tag.
- `false`: Skip forge release creation.

### `git_release_name`

Template for the forge release title. Default: `"{{ package }}-v{{ version }}"` (multi-package workspace) or `"v{{ version }}"` (single-package repo).

### `git_release_body`

Template for the forge release body. Default: `"{{ changelog }}"`. Variables: `changelog`, `package`, `version`, and `remote.contributors`.

### `git_release_type`

Release maturity label (GitHub/Gitea):

- `"prod"` *(default)*: Production release.
- `"pre"`: Prerelease.
- `"auto"`: Prerelease when the SemVer version contains a prerelease identifier (e.g. `1.0.0-rc.1`), production otherwise.

### `git_release_draft`

- `false` *(default)*: Publish the release immediately.
- `true`: Save the release as a draft.

### `git_release_latest`

Controls whether GitHub marks the release as Latest (unset / `true` by default; ignored for drafts and prereleases).

### `git_release_generate_notes`

- `false` *(default)*: Use only `git_release_body`.
- `true`: Ask GitHub to append auto-generated release notes.

### `git_tag_enable`

- `true` *(default)*: Create a Git tag for every released package.
- `false`: Skip tag creation (cannot create a forge release without a tag).

### `git_tag_name`

Template for Git tag names. Default: `"{{ package }}-v{{ version }}"` (multi-package workspace) or `"v{{ version }}"` (single-package repo).

### `pr_name`

Template for the release PR title. Default: `chore({{ package }}): release v{{ version }}` (single changed workspace package), `chore: release v{{ version }}` (single package or uniform version), or `chore: release` (multiple differing versions).

### `pr_body`

Template for the release PR description. Variables: `releases` array (`package`, `previous_version`, `next_version`, `title`, `changelog`, `breaking_changes`). Guard optional fields with `{% if %}`.

### `pr_branch_prefix`

Prefix for release PR branches. Default: `"bloody-release-"`. Close any open release PR before changing this value.

### `pr_draft`

- `false` *(default)*: Open release PRs ready for review.
- `true`: Open release PRs as drafts.

### `pr_labels`

Array of label strings added to opened release PRs (default `[]`).

### `publish_timeout`

Timeout duration string (`s`, `m`, or `h`; default `"30m"`).

### `release`

- `true` *(default)*: Process packages during `update`, `release-pr`, and `release`.
- `false`: Skip all packages unless explicitly re-enabled in `[[package]]`.

BloodyRelease encodes `release`, `git_tag_enable`, and `git_release_enable` into the closed enum `ReleaseMode = Enabled { git_tag: bool, git_release: bool } | Disabled`, eliminating invalid `publish` + `git_only` combinations.

### `release_always`

- `true` *(default)*: `release` runs on every invocation against unreleased tags.
- `false`: `release` runs only when `HEAD` is associated with a merged release PR.

### `release_commits`

Regex controlling which commits justify opening a release PR / bumping versions (for example, `"^(feat|fix)[(:]"`). Non-matching commits still appear in the changelog when a release does occur.

### `max_analyze_commits`

Maximum commits inspected for a package with no prior Git tag. Default: `1000`.

### `repo_url`

Explicit GitHub, GitLab, or Gitea repository URL. Normally inferred from the default Git remote.

### `verify_check`, `verify_lint`, `verify_test`

Blood verification gate toggles (all default to `true`):

- `verify_check`: Run `blood check`.
- `verify_lint`: Run scoped `blood lint`.
- `verify_test`: Run `blood test --release`.

See [Blood Verification Gate](./verify-gate.md).

## The `[[package]]` section

Override workspace defaults for a single package. `name` is required and must be unique:

- All common fields listed above (`changelog_path`, `changelog_update`, `features_always_increment_minor`, `breaking_always_increment_major`, `git_release_*`, `git_tag_*`, `release`, `custom_*_increment_regex`, `no_increment_regex`, `verify_check`, `verify_lint`, `verify_test`).
- `changelog_include`: List of sibling package names whose commits are also included in this package's changelog (bumps at most patch / prerelease increment).
- `version_group`: Group name keeping two or more packages aligned at the highest computed next version when changed together.

```toml
[[package]]
name = "bloody_core"
version_group = "core"

[[package]]
name = "bloody_blood"
version_group = "core"
```

## The `[changelog]` section

Configures BloodyRelease's built-in pure `caps: []` changelog and Tera-compatible template engine:

- `header`: File header prepended when creating a new changelog.
- `body`: Template rendering a single release section. See [Changelog Format](./changelog/format.md).
- `trim`: Trim leading/trailing whitespace from rendered body (default `true`).
- `protect_breaking_commits`: Never skip breaking-change commits even if a parser sets `skip = true`.
- `tag_pattern`: Regex restricting which Git tags appear in changelog history.
- `sort_commits`: `"oldest"` or `"newest"`.
- `commit_preprocessors`: Array of `{ pattern, replace?, replace_command? }` regex transforms precompiled once via `pkg/regex`.
- `postprocessors`: Array of `{ pattern, replace?, replace_command? }` transforms applied to the rendered changelog.
- `link_parsers`: Array of `{ pattern, href, text? }` rules extracting clickable links into `commit.links`.
- `commit_parsers`: Ordered array of `{ message?, body?, footer?, group?, default_scope?, scope?, skip?, continue?, field?, pattern?, sha? }` rules mapping commits into changelog sections.

See [Changelog Examples](./changelog/examples.md) and [Tips and Tricks](./changelog/tips-and-tricks.md) for copy-paste recipes.
