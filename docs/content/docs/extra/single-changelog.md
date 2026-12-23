---
title: "Single changelog"
description: "Keep one root CHANGELOG.md for either a flagship Blood package or every package in a workspace."
group: Extra
order: 320
---

## Track only one package

Disable changelogs globally and enable a root `CHANGELOG.md` solely for your main package (optionally pulling commits from sibling packages via `changelog_include`):

```toml
[workspace]
changelog_update = false

[[package]]
name = "bloody_cli"
changelog_update = true
changelog_path = "./CHANGELOG.md"
changelog_include = ["bloody_core", "bloody_blood", "bloody_http", "bloody_host"]
```

## Combine all workspace packages into one file

Point every package at `./CHANGELOG.md` and include `{{ package }}` in the release heading template:

```toml
[workspace]
changelog_path = "./CHANGELOG.md"

[changelog]
body = """
## `{{ package }}` - [{{ version }}]{%- if release_link -%}({{ release_link }}){% endif %} - {{ timestamp | date(format="%Y-%m-%d") }}
{% for group, commits in commits | group_by(attribute="group") %}
### {{ group | upper_first }}
{% for commit in commits %}
- {% if commit.scope %}*({{ commit.scope }})* {% endif %}{% if commit.breaking %}[**breaking**] {% endif %}{{ commit.message }}
{% endfor -%}
{% endfor %}
"""
```

BloodyRelease coordinates shared-changelog writes in topological release order so dependent packages appear cleanly above the libraries they depend on without clobbering earlier entries.

You can still override `changelog_path` on an individual `[[package]]` entry to give one package its own separate `CHANGELOG.md`.
