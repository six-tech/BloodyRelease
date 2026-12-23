---
title: "release-pr"
description: "Run update on a dedicated branch and open or update a GitHub, GitLab, or Gitea release Pull Request."
group: CLI Usage
order: 50
---

The `bloody-release release-pr` command runs the same single-pass `ReleasePlan` as [`bloody-release update`](./update.md) and opens (or updates) a Pull Request / Merge Request preparing the next release.

When the maintainer merges the release PR, the updated versions and changelogs are ready for [`bloody-release release`](./release.md).

```sh
bloody-release release-pr --forge github --git-token "$GITHUB_TOKEN"
```

Run `bloody-release release-pr --help` for the full option list.

## Updating an existing release PR

If an open release PR already exists whose head branch starts with [`pr_branch_prefix`](../config.md#pr_branch_prefix) (default `bloody-release-`):

- **Bot-only commits:** BloodyRelease overwrites the branch cleanly (force-pushing via Git or updating via forge API) so stale bot updates do not pile up.
- **Maintainer commits or conflicts:** If a human pushed commits beyond the initial release commit, or if updating fails due to merge conflicts, BloodyRelease closes the old PR (preserving its history) and opens a fresh one.

:::info
Passing `-p <package>` does not open separate PRs per package. It updates the workspace's release PR with the selected package's changes.
:::

## Supported forges

### GitHub

GitHub is the default forge. On both `github.com` and self-hosted GitHub Enterprise Server (pass `--forge github`), `release-pr` can create commits via GitHub's GraphQL `createCommitOnBranch` mutation so the commit is **Verified** without configuring local GPG signing.

Required permissions:

- `contents: write`
- `pull-requests: write`

### GitLab

Pass `--forge gitlab` with a project or group access token:

```sh
bloody-release release-pr --forge gitlab --git-token "$GITLAB_TOKEN"
```

Required role and scopes:

- Role: `Maintainer` or higher
- Scopes: `api` (manage MRs) and `write_repository` (push release branch)

### Gitea

Pass `--forge gitea` with an application token:

```sh
bloody-release release-pr --forge gitea --git-token "$GITEA_TOKEN"
```

Required permissions:

- `read:repository` and `write:repository` (branch and PR management)
- `read:issue` and `write:issue` (when using `pr_labels`)

## Detached HEAD guard

`release-pr` requires a target base branch to open a PR against. When run from a detached `HEAD` without an explicit base branch, it fails safely rather than creating an unanchored branch.

## JSON output

Append `-o json` to receive machine-readable output describing created or updated PRs:

```json
{
  "prs": [
    {
      "head_branch": "bloody-release-2026-12-23T18-00-00Z",
      "base_branch": "main",
      "html_url": "https://github.com/six-tech/my-repo/pull/42",
      "number": 42,
      "releases": [
        {
          "package_name": "my_core",
          "version": "0.2.0"
        }
      ]
    }
  ]
}
```

If no package needs updating, `prs` is an empty array `[]`.

:::note
`release-pr` manages a single release PR per repository run, grouping all changed workspace packages together in topological order.
:::
