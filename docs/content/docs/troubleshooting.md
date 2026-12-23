---
title: "Troubleshooting"
description: "Fix common issues with libcurl headers, scoped blood lint, timeouts, docs/node_modules symlinks, and verbose logging."
group: Reference
order: 290
---

## Missing `curl/curl.h` when building on Linux

`pkg/bloody_http/c/http_linux.c` links against `libcurl` + OpenSSL for audited OS TLS. Install both `clang` and `libcurl4-openssl-dev`:

```sh
sudo apt-get update && sudo apt-get install -y clang libcurl4-openssl-dev
```

## `blood lint --json` reports advice inside `.blood/pkgs/`

Blood `0.0.19` lints fetched external dependencies when invoked without explicit paths (for example, 9 advice items inside upstream `regex`). Scope linting to workspace source and test folders:

```sh
blood lint --json \
  pkg/bloody_core/src/ pkg/bloody_core/tests/ \
  pkg/bloody_blood/src/ pkg/bloody_blood/tests/ \
  pkg/bloody_http/src/ pkg/bloody_http/tests/ \
  pkg/bloody_host/src/ pkg/bloody_host/tests/ \
  pkg/bloody_cli/src/ pkg/bloody_cli/tests/
```

## `blood check` fails on `docs/node_modules/...: is a symbolic link`

Blood walks the workspace tree for symlinks before filtering batches. Never leave `docs/node_modules/` inside the repository while running `blood`. Build Astro docs inside a sibling staging directory (or CI) and delete `docs/node_modules/` before running `blood` locally.

## `bloody-release release` hangs or times out

Lower [`publish_timeout`](./config.md#publish_timeout) (for example `"30s"` or `"2m"`) in `bloody-release.toml` and rerun with `-vv` to pinpoint which forge or `git` step stalled.

## See `DEBUG` logs

Default verbosity is `INFO`. Increase it with `-v`:

```sh
bloody-release -v update     # Verbose INFO
bloody-release -vv update    # DEBUG logs
bloody-release -vvv update   # TRACE logs
```

You can also control verbosity via the `BLOODY_RELEASE_LOG` environment variable:

```sh
BLOODY_RELEASE_LOG=DEBUG bloody-release update
BLOODY_RELEASE_LOG=TRACE bloody-release release --dry-run
```
