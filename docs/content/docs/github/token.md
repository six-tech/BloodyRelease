---
title: "GitHub token"
description: "Choose between GITHUB_TOKEN, fine-grained PATs, and GitHub App tokens so release PRs and tags trigger downstream CI workflows."
group: GitHub Actions
order: 150
---

Pull requests opened and tags pushed using the default [`GITHUB_TOKEN`](https://docs.github.com/en/actions/security-guides/automatic-token-authentication) do **not** trigger new GitHub Actions workflow runs (`on: pull_request`, `on: push: tags`, or `on: release: published`).

## Why this matters

- **CI on release PRs:** With the default token, tests and lint checks do not automatically run on the PR opened by `bloody-release release-pr`.
- **Binary builds on tags/releases:** Workflows that compile and upload release assets (see [Releasing binaries](../extra/releasing-binaries.md)) will not start unless tags/releases are pushed with a PAT or GitHub App token.

## Option 1: Fine-grained Personal Access Token (PAT)

1. Create a fine-grained PAT scoped only to your repository (or organization repositories).
2. Grant **Read and write** access to **Contents** and **Pull requests**.
3. Save it as a repository secret named `BLOODY_RELEASE_TOKEN`.
4. Pass `GITHUB_TOKEN: ${{ secrets.BLOODY_RELEASE_TOKEN }}` to `bloody-release`.

```yaml
- name: Run bloody-release release-pr
  run: bloody-release release-pr --forge github
  env:
    GITHUB_TOKEN: ${{ secrets.BLOODY_RELEASE_TOKEN }}
```

:::caution Signed tags or extra Git pushes
If your workflow pushes signed tags (`tag.gpgSign=true`) or runs `git push` after `bloody-release`, set `persist-credentials: true` and `token: ${{ secrets.BLOODY_RELEASE_TOKEN }}` on `actions/checkout`. See [Persist credentials](./persist-credentials.md).
:::

## Option 2: GitHub App token (recommended for teams)

Using a GitHub App attributes release PRs to a bot identity (`my-release-bot[bot]`) rather than an individual developer:

1. Create a GitHub App with **Contents: Read & write** and **Pull requests: Read & write** (add **Administration: Read & write** if using protected tags).
2. Disable webhooks and install the App on your target repositories.
3. Save the App ID (`APP_ID`) and private key (`APP_PRIVATE_KEY`) as repository secrets.
4. Generate a short-lived token in each job:

```yaml
- name: Generate GitHub App token
  id: app-token
  uses: actions/create-github-app-token@v2
  with:
    app-id: ${{ secrets.APP_ID }}
    private-key: ${{ secrets.APP_PRIVATE_KEY }}

- name: Run bloody-release release-pr
  run: bloody-release release-pr --forge github
  env:
    GITHUB_TOKEN: ${{ steps.app-token.outputs.token }}
```
