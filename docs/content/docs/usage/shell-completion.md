---
title: "shell-completion"
description: "Generate Bash, Zsh, and Fish shell completion scripts for bloody-release."
group: CLI Usage
order: 90
---

`bloody-release generate-completions` uses Blood's `cli.complete` support to emit shell completion scripts for `bash`, `zsh`, and `fish`.

Run `bloody-release generate-completions --help` for details.

## zsh

Load completions in the current session:

```sh
autoload -Uz compinit && compinit
source <(bloody-release generate-completions zsh)
```

Install permanently:

```sh
bloody-release generate-completions zsh > _bloody-release
sudo mv _bloody-release /usr/local/share/zsh/site-functions/
```

## bash

Load completions in the current session:

```sh
source <(bloody-release generate-completions bash)
```

Install permanently:

```sh
bloody-release generate-completions bash > ~/.local/share/bash-completion/completions/bloody-release
```

:::caution
The `bash-completion` system package is required for persistent Bash completions.
:::

## fish

Load completions in the current session:

```sh
bloody-release generate-completions fish | source
```

Install permanently:

```sh
bloody-release generate-completions fish > ~/.config/fish/completions/bloody-release.fish
```
