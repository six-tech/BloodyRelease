---
title: "release"
description: "Create Git tags and GitHub, GitLab, or Gitea releases in topological dependency order for unreleased Blood packages."
group: CLI Usage
order: 60
---

The `bloody-release release` command releases every Blood package whose current manifest version is not yet tagged.

For example, in a workspace containing `my_core` (`0.3.1`, already tagged `my_core-v0.3.1`) and `my_app` (`0.2.0`, not yet tagged), `bloody-release release` releases `my_app`.

For each unreleased package (processed in topological dependency order):

1. Optionally runs the [Blood verification gate](../verify-gate.md) (`blood check`, `blood lint`, `blood test`).
2. Creates the Git tag (default `<package>-v<version>` for multi-package workspaces, or `v<version>` for single-package repos) unless `git_tag_enable = false`.
3. Publishes the GitHub, GitLab, or Gitea release with notes rendered from `git_release_body` (default `{{ changelog }}`) unless `git_release_enable = false`.

:::info
`bloody-release release` never edits `package.blood` or pushes new commits. Run it on your default branch after running `update` or merging a `release-pr` PR.
:::

If all packages already have matching tags, `release` exits `0` without making changes (idempotent).

## Forges

- **GitHub** (default, or `--forge github` for GitHub Enterprise Server): requires `contents: write` and `pull-requests: read`.
- **GitLab** (`--forge gitlab --git-token "$GITLAB_TOKEN"`): requires `Maintainer` role with `api` and `write_repository` scopes.
- **Gitea** (`--forge gitea --git-token "$GITEA_TOKEN"`): requires `read:repository` and `write:repository` permissions.

## JSON output

Append `-o json` to inspect every released package:

```json
{
  "releases": [
    {
      "package_name": "my_core",
      "prs": [
        {
          "html_url": "https://github.com/six-tech/my-repo/pull/42",
          "number": 42
        }
      ],
      "tag": "my_core-v0.2.0",
      "version": "0.2.0"
    }
  ]
}
```

### The `tag` field

`tag` is always included in JSON output, even when [`git_tag_enable = false`](../config.md#git_tag_enable), so downstream steps can tag or archive using the canonical name.

### The `prs` field

`prs` lists pull requests extracted from the changelog body of that release (`html_url` and `number`).

## What commit is released

When a release PR is merged with the default **merge commit** strategy, BloodyRelease checks whether the latest PR head commit is an ancestor of `HEAD`. If so, it checks out that exact PR commit (via a temporary worktree or checkout and restores `HEAD` afterward) before tagging and releasing. This prevents unrelated commits merged into `main` during a race from sneaking into an earlier release.

```mermaid
flowchart LR
    pr20(["PR 20 (fix)"]) --> m1["main (PR 20 merge)"]
    pr21(["PR 21 (breaking)"]) --> m2["main (PR 21 merge)"]
    m1 --> m2
    m1 --> pr22(["PR 22 (release)"])
    pr22 --> m3["main (PR 22 merge)"]
    m2 --> m3
```

If you use **squash and merge**, GitHub creates a new commit SHA that does not match the PR head, so BloodyRelease releases `HEAD` on `main`. See [`release_always`](../config.md#release_always) for controlling when releases fire.

## Detached HEAD and Jujutsu (`jj`)

`bloody-release release` supports detached `HEAD` states, including colocated `jj` repositories. It resolves the repository URL from the `origin` remote and tags the commit at `HEAD` (or the release PR ancestor when present). When using signed tags (`tag.gpgSign=true`), ensure `origin` points to the target repository so the Git CLI can push the signed tag.
