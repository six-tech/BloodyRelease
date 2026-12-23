---
title: "generate-schema"
description: "Generate the JSON Schema for bloody-release.toml configuration validation and IDE autocomplete."
group: CLI Usage
order: 100
---

The `bloody-release generate-schema` command emits a JSON Schema describing every valid section and field of `bloody-release.toml` (written to `.schema/latest.json` by default, or stdout when redirected).

```sh
bloody-release generate-schema
```

Use the generated schema in editors that support TOML JSON Schema validation (such as Even Better TOML / Taplo) to catch typos, unknown fields, and invalid enum values before running CI.

See [Configuration](../config.md) for the complete reference of all supported keys.
