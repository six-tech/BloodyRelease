---
title: "Installation"
description: "Prerequisites and instructions for building and installing the bloody-release CLI and using bloody_core as a Blood dependency."
group: CLI Usage
order: 30
---

Make sure `git` is installed and available on `PATH` before running `bloody-release`.

## Prerequisites by platform

`pkg/bloody_http` wraps your operating system's audited TLS stack behind a thin C23 `extern service`:

- **Linux (`ubuntu-24.04`):** Install `clang` and `libcurl4-openssl-dev` (`sudo apt-get install -y clang libcurl4-openssl-dev`).
- **macOS (`macos-15`):** Apple's `Foundation` framework (`NSURLSession`) is preinstalled with Xcode Command Line Tools.
- **Windows:** WinHTTP (Schannel) is built into the OS; no extra TLS library install is required.

Install Blood `0.0.19` using the official installer:

```sh
curl -fsSL https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh | sh -s -- --version 0.0.19
```

## Download a prebuilt release binary

Tagged releases on [GitHub Releases](https://github.com/six-tech/BloodyRelease/releases) publish:

- `bloody-release` — optimized `ubuntu-24.04` CLI binary built with `blood build --opt 3 pkg/bloody_cli`
- `bloody-release-<version>.tar.gz` — tagged source archive
- `SHA256SUMS.txt` — SHA-256 checksums for verification

```sh
sha256sum -c SHA256SUMS.txt --ignore-missing
chmod +x bloody-release
sudo mv bloody-release /usr/local/bin/
```

## Build from source

Clone the repository and compile `pkg/bloody_cli` in release mode:

```sh
git clone https://github.com/six-tech/BloodyRelease.git
cd BloodyRelease
blood build --opt 3 pkg/bloody_cli -o dist/bloody-release
./dist/bloody-release --help
```

## Use as a Blood library dependency

To embed BloodyRelease's pure `caps: []` domain types, SemVer calculator, changelog engine, or forge protocol codecs in another Blood project:

```sh
blood pkg add github:six-tech/BloodyRelease@v0.1.0 --path pkg/bloody_core
```

Or add it directly in `package.blood`:

```blood
Dep {
    name: "bloody_core"
    source: .Git {
        url: "https://github.com/six-tech/BloodyRelease"
        tag: "v0.1.0"
        path: "pkg/bloody_core"
    }
}
```
