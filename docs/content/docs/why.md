---
title: "Why BloodyRelease"
description: "Why BloodyRelease exists for Blood projects and how it compares with upstream release-plz, release-please, and manual tagging."
group: Reference
order: 280
---

BloodyRelease adapts the proven release-PR workflow of [`release-plz`](https://github.com/release-plz/release-plz) natively to the Blood ecosystem.

## Built specifically for Blood packages

- **No redundant manifest files:** Unlike generic tools such as `release-please` that require separate JSON manifests duplicating versions, BloodyRelease reads `package.blood` and `workspace.blood` directly and patches version spans losslessly.
- **Git-tag source of truth:** Blood distributes packages via Git tags (`Dep { source: .Git { url, tag } }`). BloodyRelease skips Cargo/crates.io/sparse-registry complexity entirely and treats Git tags and forge releases as first-class.
- **Native Blood verification gate:** Runs `blood check`, scoped `blood lint`, and `blood test --release` before shipping.
- **Zero-dependency defaults:** Works with zero config files and even without Conventional Commits (falling back to patch bumps and `### Other`).

## Designed for Blood's architecture

- Pure `caps: []` domain core (`pkg/bloody_core`) and manifest backend (`pkg/bloody_blood`) prove zero ambient OS or network side effects.
- Single immutable `ReleasePlan` SSOT prevents version drift between `update`, `release-pr`, `release`, and `set-version`.
- Audited OS TLS (`WinHTTP`, `NSURLSession`, `libcurl`) via zero-`std.Unsafe` C23 `extern service` protects forge tokens.
- Zero-alloc hot paths proven with `@budget(max_heap_allocs: 0)` and benchmarked under `-O3`.

## Trade-offs

- **Blood only:** BloodyRelease intentionally supports only Blood packages (`package.blood` / `workspace.blood`). If you maintain polyglot monorepos with npm/Python/Rust packages, pair BloodyRelease with language-specific release workflows or a generic tool.
- **No Cargo backend:** `Cargo.toml`, `Cargo.lock`, crates.io publishing, and `cargo-semver-checks` are explicit non-goals.
