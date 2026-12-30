# BloodyRelease by Six

[![CI](https://github.com/six-tech/BloodyRelease/actions/workflows/ci.yml/badge.svg)](https://github.com/six-tech/BloodyRelease/actions/workflows/ci.yml)
[![Docs](https://img.shields.io/badge/docs-six--tech.github.io%2FBloodyRelease-141414)](https://six-tech.github.io/BloodyRelease/)
[![BloodPkg](https://bloodpkg.org/badge/six-tech/bloodyrelease.svg)](https://bloodpkg.org/pkg/six-tech/bloodyrelease/)

A Blood-native port of [release-plz v0.5.0](https://github.com/release-plz/release-plz) (`0daa0a154c7e78ad8388c53be3e95db8419664b7`) built exclusively for Blood packages (`package.blood`, `workspace.blood`, `package.lock`, and Git-tag releases). Read the [documentation](https://six-tech.github.io/BloodyRelease/) for CLI guides, GitHub Actions workflows, configuration reference, and changelog customization.

## Features

| Area | Package / Module | Capabilities |
|---|---|---|
| **SemVer & Conventional Commits** | `pkg/bloody_core` (`caps: []`) | Conventional Commits 1.0.0 parser, `0.0.x`/`0.x`/`1.x` bump rules, prerelease increments, breaking-change `!`/footers, custom major/minor/no-increment regexes, and zero-alloc `parse_span` / `compute_next`. |
| **Workspace Graph & Planning** | `pkg/bloody_core` (`caps: []`) | Dense `PackageId(u32)` `WorkspaceGraph`, Kahn topological `release_order` with cycle rejection, `RepoUrl` parser (GitHub/GitLab/Gitea HTTPS/SSH/ports), non-`Copy` redacted `SecretToken`, and single-pass `ReleasePlan` SSOT. |
| **Changelogs & Templates** | `pkg/bloody_core` (`caps: []`) | CRLF-preserving Keep-a-Changelog parser, shared-changelog coordination, flat-AST Tera-compatible template engine (`if/elif/else`, `for`, `set`, filters), precompiled `pkg/regex` commit/text/link processors, and pure UTC `std.time` dates. |
| **Forge Protocols & Retry** | `pkg/bloody_core` (`caps: []`) | GitHub (REST PRs/labels/releases + GraphQL `createCommitOnBranch` verified commits), GitLab (REST MRs/releases + GraphQL author lookup), Gitea (REST PRs/labels/releases), PR rendering/parsing, and `Http.WithRetry` backoff layer. |
| **Blood Manifest Backend** | `pkg/bloody_blood` (`caps: []`) | Single `package.blood` & `workspace.blood` (`pkg/*`, `pkg/**`) discovery, lossless byte-span version and `.Git` tag patching (preserving comments, indentation, and line endings), `package.lock` diffing, `.gitignore`-aware `copy_dir`, and Blood verification gate (`check` / `lint` / `test`). |
| **Audited OS TLS Client** | `pkg/bloody_http` (`caps: [.Net]` + `ffi`) | Thin C23 `extern service` behind `service Http`: WinHTTP (Windows), `NSURLSession` (macOS), and `libcurl` + OpenSSL (Linux) using `[u8]` slice ABI + opaque `u64` handles with **zero `std.Unsafe`** and zero dependency on unaudited `pkg/tls` / `pkg/http/tls` / `std.crypto`. |
| **Host Adapters & Hybrid Git** | `pkg/bloody_host` | `Git.Hybrid`, `Http.Native`, `Process.System`, `Fs.System`, `Clock.System`, and `Diagnostics.Log` wiring `bloody_core` services to the host OS. |
| **CLI & Release Workflows** | `pkg/bloody_cli` | `bloody-release` binary (`@derive(cli.Command)`) providing `update`, `release-pr`, `release`, `set-version`, `init`, `generate-completions`, `generate-schema`, `check-updates`, `-v/-vv/-vvv`, and `-o json`. |

## Quickstart

### Build and run the CLI

Prerequisites: Blood `0.0.19` and `git`. On Linux, install `clang` and `libcurl4-openssl-dev` (required by `pkg/bloody_http/c/http_linux.c`). On macOS, the Apple `Foundation` framework is preinstalled. On Windows, WinHTTP is built into the OS.

```sh
mkdir -p target
blood build --opt 3 pkg/bloody_cli -o target/bloody-release
./target/bloody-release update
./target/bloody-release release-pr --forge github
./target/bloody-release release --dry-run
```

*(On Windows, pass `-o target/bloody-release.exe` and invoke `.\target\bloody-release.exe`. `.github/workflows/release.yml` outputs the release asset to `dist/bloody-release`.)*

### Add `bloody_core` as a Blood library dependency

```sh
blood pkg add github:six-tech/BloodyRelease@v0.1.0 --path pkg/bloody_core
```

Or declare it in `package.blood`:

```rust
Dep {
    name: "bloody_core"
    source: .Git {
        url: "https://github.com/six-tech/BloodyRelease"
        tag: "v0.1.0"
        path: "pkg/bloody_core"
    }
}
```

### Configure with `bloody-release.toml`

Configuration is optional. When present, BloodyRelease checks these paths in order (falling back to `release-plz.toml` names for compatibility):

1. `bloody-release.toml`
2. `.bloody-release.toml`
3. `.config/bloody-release.toml`
4. `release-plz.toml`
5. `.release-plz.toml`
6. `.config/release-plz.toml`

```toml
[workspace]
pr_branch_prefix = "bloody-release-"
pr_labels = ["release"]
release_always = false
verify_check = true
verify_lint = true
verify_test = true

[[package]]
name = "my_app"
changelog_include = ["my_core"]
```

## Workspace Layout

| Path | Caps | Responsibility |
|---|---|---|
| `pkg/bloody_core/` | `caps: []` | Pure domain model, SemVer/conventional commits, `WorkspaceGraph`, `ReleasePlan` SSOT, strict TOML `Config`, `services` contracts, changelog/Tera engine, and Forge codecs. |
| `pkg/bloody_blood/` | `caps: []` | Pure Blood manifest discovery, lossless `package.blood` patching, `package.lock` diffing, `copy_dir`, and Blood verification gate. |
| `pkg/bloody_http/` | `caps: [.Net]` + `ffi` | Audited OS TLS C23 `extern service` (`c/http_win.c`, `c/http_mac.m`, `c/http_linux.c`) with zero `std.Unsafe`. |
| `pkg/bloody_host/` | Explicit OS caps | Host service adapters (`Git.Hybrid`, `Http.Native`, `Process.System`, `Fs.System`, `Clock.System`, `Diagnostics.Log`). |
| `pkg/bloody_cli/` | Explicit OS caps | `bloody-release` CLI binary and deterministic end-to-end integration test suite (zero Docker required). |
| `tests/fixtures/` | — | 8 Blood package/workspace fixture projects mirroring upstream `release-plz` fixtures. |
| `docs/` | — | Astro 7.3.1 static documentation site (37 documentation pages + landing page). |

## Design & Security Guarantees

- **Blood packages only:** Zero Cargo / `Cargo.toml` / crates.io / sparse-registry / `cargo-semver-checks` backend code.
- **Zero `unsafe` / `std.Unsafe` / `std.rt.*`:** Pure Blood across all `src/` modules, including the C23 HTTP slice-ABI wrapper.
- **Audited OS TLS only:** Live HTTPS requests carrying `SecretToken` flow solely through WinHTTP / `NSURLSession` / `libcurl` — never through Blood's unaudited `pkg/tls`, `pkg/http/tls`, or `std.crypto`.
- **Redacted secrets:** `SecretToken` is non-`Copy` and its `Show` implementation always formats `"<redacted>"`.
- **Deterministic testing:** All upstream behavioral scenarios adapted for Blood packages run with `Forge.InMemory`, `Http.Mock`, and real local `git` bare repositories — no Docker required.

## Verification Commands

```sh
# Type-check the workspace
blood check

# Lint all workspace sources & tests (excludes external deps in .blood/pkgs/)
blood lint --json \
  pkg/bloody_core/src/ pkg/bloody_core/tests/ \
  pkg/bloody_blood/src/ pkg/bloody_blood/tests/ \
  pkg/bloody_http/src/ pkg/bloody_http/tests/ \
  pkg/bloody_host/src/ pkg/bloody_host/tests/ \
  pkg/bloody_cli/src/ pkg/bloody_cli/tests/

# Run full dev and release test suites (including @budget zero-alloc proofs)
blood test --all-reaching
blood test --release --all-reaching

# Build CLI binary and run -O3 benchmarks
mkdir -p target
blood build --opt 3 pkg/bloody_cli -o target/bloody-release
blood bench -k bench_ --samples 7
```

## License

Dual-licensed under [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), matching upstream `release-plz`.
