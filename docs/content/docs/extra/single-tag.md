---
title: "Single Git tag"
description: "Emit a single workspace release tag and GitHub/GitLab/Gitea release instead of one tag per package."
group: Extra
order: 340
---

By default, BloodyRelease creates a Git tag (and optional forge release) for every package in a multi-package `workspace.blood`. To emit only one tag for your primary package or CLI:

```toml
[workspace]
git_tag_enable = false
git_release_enable = false

[[package]]
name = "bloody_cli"
git_tag_name = "v{{ version }}"
git_tag_enable = true
git_release_enable = true
```

All other workspace members inherit `git_tag_enable = false` and `git_release_enable = false`, while still receiving coordinated manifest version bumps and `.Git` dependency tag updates.
