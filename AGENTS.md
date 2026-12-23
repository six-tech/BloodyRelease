# BloodyRelease — Agent Rules & Architecture

Blood-native port of [release-plz v0.5.0](https://github.com/release-plz/release-plz) (`0daa0a154c7e78ad8388c53be3e95db8419664b7`) tailored exclusively for Blood packages (`package.blood` / `workspace.blood` / `package.lock` + Git tags).

## Mandatory Blood Skill Rule

**ALWAYS load and follow the installed `blood` and `bloodport` skills before writing, editing, or debugging ANY `.blood` or `package.blood` file:**
- Load the `blood` skill (`SKILL.md` and `references/language.md`, `references/errors.md`, `references/traps.md`).
- Load the `bloodport` skill (`SKILL.md` and `references/blood-performance-architecture.md`, `references/rust-to-blood-patterns.md`, `references/crate-counterparts.md`).
- Use the `blood` CLI:
  - `blood guide <topic>` (`std`, `language`, `ownership`, `effects`, `packages`, `ffi`, `testing`, `perf`, `traps`)
  - `blood map --sig pkg/bloody_core/src/` / `blood show --docs <sym>`
  - Inner loop: `blood --db .blood/worker-<name> test <file>` (isolated `--db` per parallel worker; default `.blood/store` for final verification)
  - Finish gate: `blood check`, `blood lint --json` (`count: 0`), `blood test --all-reaching` (dev) + `blood test --release --all-reaching` (release), `blood build pkg/bloody_cli`

## Blood Language Rules (Never Violate)

- **Visibility:** Always write explicit `pub` on exported items/fields and `priv` on internal items/fields. Never leave new definitions bare.
- **Idiomatic Blood:**
  - `let i: u64 = 0; i += 1` (never `let mut`).
  - `@derive(Copy, Eq)` / `linear struct` (never `copy struct`).
  - `f(mut x)` / `f(move x)` explicit at call sites (dot-call `mut` is automatic).
  - Trailing `needs { ... } fails { ... }` AFTER `-> ReturnType`.
  - `.Some(x)`, `.None`, `.Ok(x)`, `.Err(e)` (never `Option.Some { value: x }`).
  - `//` and `///` comments ONLY (`/* */` is a syntax error).
  - No `as` casts — use `.to_u64()`, `.to_i64()`, `.to_u32()`, `.to_u16()`, `.to_u8()`, etc.
  - No `unsafe`, `std.Unsafe`, or `std.rt.*` anywhere in `.blood`.
  - No operator overloading on structs — use named methods.
  - No associated types on traits — use concrete types or `service` seams.
  - Second-class closures only (pass inline as call args; parenthesize in `if`/`while`/`for`/`match` headers).
  - Omit trailing `;` unless separating two statements on one line.
  - Use `std.mem.take` / `std.mem.replace` / `Vec.replace` / `Vec.take` instead of moving out of index places.
  - Omit `batches:` in member `package.blood` files inside `workspace.blood`.
  - Never run `blood` while `docs/node_modules/` exists on disk (symlinks break the walker).

## Capability, Security & Non-Goal Rules

- `pkg/bloody_core` and `pkg/bloody_blood` stay strictly `caps: []` (zero ambient OS/network/FS/clock/log imports; use `service` seams and `std.time` pure civil dates).
- Never use Blood's unaudited `pkg/tls`, `pkg/http/tls`, or `std.crypto` for production TLS or tokens. Live HTTPS flows exclusively through `pkg/bloody_http`'s audited C23 OS TLS `extern service` (`WinHTTP` / `NSURLSession` / `libcurl`) using `[u8]` slices + opaque `u64` handles (**zero `std.Unsafe`**).
- Zero Cargo / crates.io / sparse-registry / `Cargo.toml` / `cargo-semver-checks` backend code anywhere in `pkg/`.
- Pass `Shared<Mutex<T>>` directly to stateful `shareable service` mock/host layers and keep `Shared.with_mutex` in named `priv fn` helpers outside `layer` bodies.

## Blood-Native Performance & API Discipline

- **Dense indices & zero-alloc hot paths:** `WorkspaceGraph` uses dense `PackageId(u32)`; `conventional.parse_span`, `next_version.compute_next`, and `release_order.topo_sort_into` are reusable-scratch zero-alloc functions ready for `@budget(max_heap_allocs: 0)` test wrappers.
- **Avoid silent clones:** Annotate `: view str` on borrowed string slices, prefer `get_view`/`keys_view`/`values_view`, reuse `std.bytes.Bytes` (`.clear()`), and avoid `str.clear()` in pure code.
- **Closed state spaces:** `ReleaseMode` is `Enabled { git_tag: bool, git_release: bool } | Disabled`; `SecretToken` is non-`Copy` with `Show` always returning `"<redacted>"`.

## Workspace & Module Map

- `pkg/bloody_core` (`caps: []`) — pure domain foundation, SemVer/conventional commits, `WorkspaceGraph`, Kahn `release_order`, `RepoUrl`, strict TOML `Config`, frozen `services` contracts, `PackageDiff`, `ReleasePlan` SSOT, changelog/Tera engine, and GitHub/GitLab/Gitea protocol codecs.
- `pkg/bloody_blood` (`caps: []`) — pure Blood manifest/workspace discovery, lossless `package.blood` patching, `package.lock` diffing, `.gitignore`-aware `copy_dir`, and Blood verification gate.
- `pkg/bloody_http` (`caps: [.Net]` + `ffi`) — audited OS TLS C23 `extern service` (`WinHTTP`, `NSURLSession`, `libcurl`) behind `service Http`.
- `pkg/bloody_host` — real host service adapters (`Git.Hybrid`, `Http.Native`, `Process.System`, `Fs.System`, `Clock.System`, `Diagnostics.Log`).
- `pkg/bloody_cli` — `bloody-release` CLI binary (`@derive(cli.Command)`) and full workflow integration test suite.
- `tests/fixtures/` — 8 Blood package/workspace fixture projects mirroring upstream `release-plz` fixtures.

## Verification Standard

- All upstream behavioral parity scenarios adapted for Blood packages run deterministically via `Forge.InMemory` + `Http.Mock` + real local `git` bare repos (zero Docker required).
- Final gate on clean default `.blood/store`: `blood check`, `blood lint --json` (`count: 0`), `blood test --all-reaching` (dev), `blood test --release --all-reaching` (release), `blood build pkg/bloody_cli`, and `blood bench -k bench_ --samples 7`.

## Releases (BloodyRelease)

`BloodyRelease` dogfoods itself for releases via `bloody-release.toml` (all 5 workspace packages share `version_group = "bloody-release"` and a single `vX.Y.Z` tag owned by `bloody_core`; `.github/workflows/release.yml` builds and publishes Linux, macOS, and Windows executables + `SHA256SUMS.txt`, so `git_release_enable = false`).

- **Use Conventional Commits** (`feat:`, `fix:`, `perf:`, `feat!:`). **Do not manually bump `package.blood` versions, edit `CHANGELOG.md` release headers, or push `v*.*.*` tags by hand** — let `bloody-release` drive them.
- **Install CLI:** download `bloody-release-{linux-x86_64,macos-arm64,windows-x86_64.exe}` from https://github.com/six-tech/BloodyRelease/releases/latest (or build locally via `blood build --opt 3 pkg/bloody_cli -o target/bloody-release`).
- **Standard commands (run from repo root):**
  - Preview next bump & tags: `bloody-release update --manifest-path workspace.blood --dry-run -o json`
  - Apply version bumps & `CHANGELOG.md`: `bloody-release update --manifest-path workspace.blood`
  - Open/update Release PR: `bloody-release release-pr --manifest-path workspace.blood --git-token "$GIT_TOKEN"`
  - Preview/create release tag (`verify_check`, `verify_lint`, `verify_test` enabled): `bloody-release release --manifest-path workspace.blood --dry-run` (drop `--dry-run` and pass `--git-token "$GIT_TOKEN"` to tag & push)
  - Explicit version override across all 5 packages: `bloody-release set-version <version> --manifest-path workspace.blood`
  - Note: a tag pushed with default `GITHUB_TOKEN` will not trigger downstream `.github/workflows/release.yml`; use a PAT or GitHub App token when automating CI tag pushes.
