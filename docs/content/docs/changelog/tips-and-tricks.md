---
title: "Tips and tricks"
description: "Order changelog sections, deduplicate commits, and exclude merge commits in BloodyRelease templates."
group: Changelog
order: 250
---

## Change section order

By default, groups sort alphabetically. Prefix each group name with an HTML comment to enforce a custom order, then strip comments when rendering the heading:

```toml
[changelog]
commit_parsers = [
  { message = "^feat", group = "<!-- 0 -->New features" },
  { message = "^fix", group = "<!-- 1 -->Bug fixes" },
  { message = "^perf", group = "<!-- 2 -->Performance" },
  { message = "^chore", group = "<!-- 3 -->Miscellaneous" },
]
```

Render the heading with `striptags | trim | upper_first`:

```jinja2
### {{ group | striptags | trim | upper_first }}
```

## Discard duplicate commits

```jinja2
{% for commit in commits | unique(attribute="message") %}
```

## Filter out merge commits

```jinja2
{% for group, commits in commits | filter(attribute="merge_commit", value=false) | group_by(attribute="group") %}
```

## Chain parsers with `continue = true`

Set `continue = true` on an early parser to tag a scope from a footer while letting later parsers assign the group:

```toml
[changelog]
commit_parsers = [
  { footer = "^Component: ?Http$", scope = "http", continue = true },
  { message = "^feat", group = "Added" },
  { message = "^fix", group = "Fixed" },
]
```
