---
title: "Persist credentials"
description: "When to set persist-credentials: true in actions/checkout for BloodyRelease workflows."
group: GitHub Actions
order: 190
---

By default, BloodyRelease pushes commits, branches, and tags through the Git forge API, which lets you keep `persist-credentials: false` in `actions/checkout` (recommended least-privilege practice).

Set `persist-credentials: true` only when one of the following applies:

- **Signed Git tags:** Forge REST APIs do not sign tags with your local GPG/SSH key. When `tag.gpgSign=true` is configured, BloodyRelease delegates tag pushes to the `git` CLI, which requires persisted credentials in the checkout step.
- **Follow-up `git push` steps:** If later steps in the same job check out the release PR branch and run `git push`, those steps need persisted credentials.

```yaml
- name: Checkout repository
  uses: actions/checkout@v7
  with:
    fetch-depth: 0
    persist-credentials: true
    token: ${{ secrets.BLOODY_RELEASE_TOKEN }}
```
