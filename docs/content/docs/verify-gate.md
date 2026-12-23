---
title: "Blood Verification Gate"
description: "How BloodyRelease verifies Blood packages with blood check, scoped blood lint, and blood test --release before shipping."
group: Reference
order: 260
---

Instead of Cargo's `cargo-semver-checks`, BloodyRelease runs a native **Blood verification gate** inside `pkg/bloody_blood/src/verify_gate.blood` before opening release PRs or tagging releases.

## What the gate checks

Each toggle maps directly to a `VerifyConfig` field (configured globally in `[workspace]` or per package in `[[package]]`):

| Config key | Default | Command | What it guards |
|---|---|---|---|
| `verify_check` | `true` | `blood check` | Type errors, missing capabilities, invalid `package.blood` / `workspace.blood` manifests, and dependency violations. |
| `verify_lint` | `true` | `blood lint --json <pkg>/src/ <pkg>/tests/` | Style, hygiene, `banned_knob_name`, `bool_param_flag`, and `assertless_test` findings scoped to workspace sources (avoiding advice inside external `.blood/pkgs/` dependencies). |
| `verify_test` | `true` | `blood test --release` | Full test suite including `@budget(max_heap_allocs: 0)` allocation proofs under `-O3`. |

## Disabling individual checks

```toml
[workspace]
verify_check = true
verify_lint = true
verify_test = true

[[package]]
name = "experimental_pkg"
verify_test = false
```

You can also bypass the gate for a single CLI invocation with `--no-verify`.

## What about SemVer breaking changes?

BloodyRelease detects intentional breaking changes from Conventional Commits (`feat!:`, `fix!:`, or `BREAKING CHANGE:` footers) and bumps versions according to SemVer rules (`0.x` minor bump or `1.x+` major bump; override with `breaking_always_increment_major = true`). Always review public signature changes in the release PR before merging.

## Manifest safety guarantees

Before patching any `package.blood`, BloodyRelease parses exact UTF-8 byte spans for `version: "X.Y.Z"` and `.Git { tag, version }` entries, applies minimal span edits preserving comments (`//`, `///`), indentation, trailing commas, and `\r\n`/`\n` line endings, and re-parses the patched output to confirm validity.
