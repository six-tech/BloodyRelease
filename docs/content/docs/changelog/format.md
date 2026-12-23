---
title: "Format"
description: "Conventional Commits parsing, Tera-compatible template syntax, context variables, footers, and breaking-change detection."
group: Changelog
order: 230
---

By default, BloodyRelease formats changelogs according to [Keep a Changelog 1.1.0](https://keepachangelog.com/en/1.1.0/). Customize any part in the [`[changelog]`](../config.md#the-changelog-section) section of `bloody-release.toml`.

## Conventional Commits & SemVer bumps

- `fix:` — Bug fix (patch bump).
- `feat:` — New feature (minor bump on `1.x+`; patch on `0.x` unless `features_always_increment_minor = true`).
- `<type>!:` or `BREAKING CHANGE:` footer — Breaking change (major bump on `1.x+`; minor on `0.x` unless `breaking_always_increment_major = true`).
- Non-conventional commits — Patch bump, grouped under `### Other` by default.

## Body template syntax

BloodyRelease's iterative template engine (`pkg/bloody_core/src/template.blood`) supports:

- Variable interpolation: `{{ version }}`, `{{ commit.message }}`
- Conditionals: `{% if %}`, `{% elif %}`, `{% else %}`, `{% endif %}`
- Loops: `{% for item in items %} ... {% endfor %}`
- Assignments: `{% set x = ... %}`
- Whitespace trimming: `{{-`, `-}}`, `{%-`, `-%}`
- Built-in filters: `upper_first`, `trim`, `striptags`, `truncate`, `date`, `group_by`, `filter`, `sort`, `unique`, `length`

## Template context

```json
{
  "version": "0.2.0",
  "package": "bloody_core",
  "release_link": "https://github.com/six-tech/BloodyRelease/compare/bloody_core-v0.1.0...bloody_core-v0.2.0",
  "remote": {
    "owner": "six-tech",
    "repo": "BloodyRelease",
    "link": "https://github.com/six-tech/BloodyRelease",
    "contributors": [{ "username": "maintainer" }]
  },
  "commits": [
    {
      "id": "e795460c9bb7275294d1fa53a9d73258fb51eb10",
      "group": "added",
      "scope": "config",
      "message": "support verify_lint toggle",
      "raw_message": "feat(config): support verify_lint toggle",
      "body": "",
      "footers": [
        {
          "token": "Signed-off-by",
          "separator": ": ",
          "value": "Alice <alice@example.com>",
          "breaking": false
        }
      ],
      "breaking_description": "",
      "breaking": false,
      "conventional": true,
      "merge_commit": false,
      "links": [{ "text": "RFC9110", "href": "https://datatracker.ietf.org/doc/html/rfc9110" }],
      "author": { "name": "Alice", "email": "alice@example.com" },
      "committer": { "name": "Alice", "email": "alice@example.com" },
      "remote": { "username": "alice", "pr_number": 42 }
    }
  ],
  "commit_id": "a440c6eb26404be4877b7e3ad592bfaa5d4eb210",
  "timestamp": 1798051200,
  "previous": { "version": "0.1.0" }
}
```

## Footers and breaking changes

Commit footers follow Git trailer syntax (`<token>: <value>` or `<token> #<value>`). A commit has `breaking = true` when either:

- It uses `!` after type/scope (`feat(api)!: rename config field`), or
- It includes a `BREAKING CHANGE:` (or `BREAKING-CHANGE:`) footer.

`breaking_description` holds the footer description when present, or the commit summary otherwise. Combine with [`protect_breaking_commits = true`](../config.md#the-changelog-section) so breaking commits are never skipped by `commit_parsers`.

## `author` vs `committer`

In Git history, `author` wrote the original patch while `committer` applied or merged it. Both are exposed separately in the template context.
