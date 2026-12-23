---
title: "FAQ"
description: "Frequently asked questions about Blood packages, release PR edits, changelogs, version bumps, and Git-tag releases."
group: Reference
order: 270
---

## Which packages does BloodyRelease release?

BloodyRelease processes every member declared in `workspace.blood` (or a standalone `package.blood`) unless `release = false` is set in `[workspace]` or `[[package]]`. Even when a package has `release = false`, BloodyRelease still updates its `.Git` dependency edges if it depends on a bumped workspace package.

Run `bloody-release release --dry-run` to preview which packages will be tagged and released.

## Can I edit the release PR before merging?

Yes. Feel free to:

- Polish `CHANGELOG.md` — `bloody-release release` reads the updated section directly when creating the forge release notes.
- Adjust a package version manually or with [`bloody-release set-version`](./usage/set-version.md) if a commit forgot `feat:` or a breaking-change marker.

## Does each changelog include commits from the whole repo?

By default, a package's changelog includes commits touching files inside that package directory or its workspace/path dependencies. Use [`changelog_include`](./config.md#the-package-section) to explicitly pull commits from additional sibling packages.

## What happens to non-conventional commits?

They trigger a patch bump and appear under `### Other` by default. Customize grouping or skipping under [`[changelog]`](./config.md#the-changelog-section) and suppress version bumps with [`no_increment_regex`](./config.md#no_increment_regex).

## Why does BloodyRelease open a PR when only formatting or tests changed?

BloodyRelease checks `.gitignore`-filtered files belonging to each package via `copy_dir`. If you want release PRs only for specific commit types (such as features or fixes), set [`release_commits = "^(feat|fix)[(:]"`](./config.md#release_commits).

## Does BloodyRelease require a package registry or Docker?

No. Blood packages release through Git tags and GitHub/GitLab/Gitea releases. All 502 behavioral parity test scenarios run deterministically with in-memory forge mocks and real local `git` bare repositories — no Docker required.

## Does BloodyRelease support SHA-256 Git repositories?

BloodyRelease delegates commit writes, tags, and worktree operations to the host `git` CLI via `Git.Hybrid`, so SHA-256 behavior tracks your installed `git` version.
