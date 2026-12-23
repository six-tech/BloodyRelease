---
title: "set-version"
description: "Manually set the version of one or more Blood packages in package.blood and CHANGELOG.md."
group: CLI Usage
order: 80
---

The `bloody-release set-version` command edits package versions in `package.blood` (using lossless byte-span patching) and updates the corresponding `CHANGELOG.md` entries when [`changelog_update`](../config.md#changelog_update) is enabled.

## Usage forms

- **Single-package repository:** Pass the target version directly.

  ```sh
  bloody-release set-version 1.2.3
  ```

- **Workspace packages:** Pass one or more `<package>@<version>` pairs separated by spaces.

  ```sh
  bloody-release set-version bloody_core@0.2.0 bloody_cli@0.2.0
  ```

- **Workspace-wide version:** In a workspace where packages inherit a shared version, pass a bare version (`bloody-release set-version 1.2.3`) to update all inheriting members together while leaving packages with independent explicit versions untouched.

Dependent `.Git` edges referencing updated workspace packages are patched automatically to keep tags and versions aligned.

:::info
`set-version` edits the versions of packages owned by your workspace, not external third-party dependencies.
:::

:::tip
Use `set-version` whenever you want to override an automatic Conventional Commit bump — for example, to promote `0.9.0` to `1.0.0` or correct a commit that omitted `feat:`.
:::
