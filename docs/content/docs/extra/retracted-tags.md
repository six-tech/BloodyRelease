---
title: "Retracted tags"
description: "How to handle retracted or superseded Git tags in Blood repositories managed by BloodyRelease."
group: Extra
order: 350
---

Because Blood distributes packages directly from Git tags (with no Cargo registry "yanked" flag), withdrawing a bad release works through standard Git and SemVer practices.

## Recommended recovery procedure

1. **Do not delete or force-move a tag that users may already lock in `package.lock`.** Mutating published tags breaks reproducible lockfile checks for downstream consumers.
2. Mark the GitHub/GitLab/Gitea release notes clearly as **Retracted** and explain which version to upgrade to.
3. Land the fix (or revert) on `main`, or bump to the next patch version explicitly with [`bloody-release set-version`](../usage/set-version.md):

   ```sh
   bloody-release set-version my_pkg@0.2.1
   ```

4. Let `bloody-release release` tag and publish the replacement release (`my_pkg-v0.2.1` or `v0.2.1`).

## Filtering tags from changelogs

If legacy or experimental tags should be ignored when generating changelog history, set [`tag_pattern`](../config.md#the-changelog-section) under `[changelog]` (for example, `tag_pattern = "v[0-9].*"`).
