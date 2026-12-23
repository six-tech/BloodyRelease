---
title: "Security"
description: "Security design of BloodyRelease: audited OS TLS, redacted SecretToken handling, pinned actions, and minimal workflow permissions."
group: GitHub Actions
order: 180
---

## Audited OS TLS transport

Live HTTPS requests carrying forge tokens flow exclusively through `pkg/bloody_http`, a thin C23 `extern service` bound to your operating system's audited TLS library:

- **Windows:** WinHTTP (Schannel)
- **macOS:** `NSURLSession` (`Foundation` framework)
- **Linux:** `libcurl` + OpenSSL with the system CA bundle

BloodyRelease uses **zero** `std.Unsafe`, **zero** `unsafe`, and **never** uses Blood `0.0.19`'s unaudited `pkg/tls`, `pkg/http/tls`, or `std.crypto` for HTTPS or token transport.

## Redacted tokens

`bloody_core.SecretToken` is a non-`Copy` wrapper whose `Show` implementation always formats `"<redacted>"`. Tokens are exposed only when building the HTTP `Authorization` header and never appear in logs, error messages, or command-line arguments.

## Pinning releases and actions in CI

- Pin `BLOOD_VERSION: "0.0.19"` explicitly in workflows rather than floating on `HEAD`.
- Download a specific version tag of `bloody-release` and verify its checksum against `SHA256SUMS.txt`.
- Pin third-party GitHub Actions to full commit SHAs in security-sensitive repositories.
- Grant minimal `permissions:` per job (`contents: read` for CI, `contents: write` + `pull-requests: write` only on `release-pr`).
- Keep `persist-credentials: false` on `actions/checkout` unless signed tags or follow-up Git pushes require credentials (see [Persist credentials](./persist-credentials.md)).

## Local token hygiene

Avoid passing raw secrets directly on the command line where shell history captures them. Export `GITHUB_TOKEN` from a password manager or an ignored `.env` file (never committed to Git).
