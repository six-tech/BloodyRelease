---
title: "Output"
description: "Parse bloody-release -o json output in GitHub Actions to label merged PRs, export tags, or run follow-up steps."
group: GitHub Actions
order: 140
---

Pass `-o json` to `bloody-release release` or `bloody-release release-pr` to drive follow-up CI steps cleanly with `jq` or `$GITHUB_OUTPUT`.

## `release` output schema

```json
{
  "releases": [
    {
      "package_name": "my_core",
      "prs": [
        {
          "html_url": "https://github.com/six-tech/my-repo/pull/42",
          "number": 42
        }
      ],
      "tag": "my_core-v0.2.0",
      "version": "0.2.0"
    }
  ]
}
```

`tag` is always present even when [`git_tag_enable = false`](../config.md#git_tag_enable). If nothing was released, `releases` is `[]`.

## `release-pr` output schema

```json
{
  "prs": [
    {
      "head_branch": "bloody-release-2026-12-23T18-00-00Z",
      "base_branch": "main",
      "html_url": "https://github.com/six-tech/my-repo/pull/43",
      "number": 43,
      "releases": [
        {
          "package_name": "my_core",
          "version": "0.2.0"
        }
      ]
    }
  ]
}
```

## Example: export outputs to `$GITHUB_OUTPUT`

```yaml
- name: Run bloody-release release
  id: rel
  env:
    GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
  run: |
    set -euo pipefail
    out=$(bloody-release release --forge github -o json)
    echo "json<<EOF" >> "$GITHUB_OUTPUT"
    echo "$out" >> "$GITHUB_OUTPUT"
    echo "EOF" >> "$GITHUB_OUTPUT"
    count=$(echo "$out" | jq '.releases | length')
    echo "count=$count" >> "$GITHUB_OUTPUT"

- name: Label shipped PRs
  if: steps.rel.outputs.count != '0'
  env:
    GH_TOKEN: ${{ secrets.GITHUB_TOKEN }}
    RELEASES: ${{ steps.rel.outputs.json }}
  run: |
    set -euo pipefail
    echo "$RELEASES" | jq -c '.releases[]' | while read -r rel; do
      pkg=$(echo "$rel" | jq -r '.package_name')
      ver=$(echo "$rel" | jq -r '.version')
      label="released:${pkg}-${ver}"
      gh label create "$label" --color BFD4F2 --force
      for num in $(echo "$rel" | jq -r '.prs[].number'); do
        gh pr edit "$num" --add-label "$label"
      done
    done
```

## Example: commit extra files to the release PR

Set `persist-credentials: true` on `actions/checkout` (see [Persist credentials](./persist-credentials.md)), capture the PR number from `bloody-release release-pr -o json`, check out the PR with `gh pr checkout`, commit generated files, and push.
