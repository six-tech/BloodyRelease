---
title: "Keep workflows up to date"
description: "Configure Dependabot to keep GitHub Actions pinned by BloodyRelease workflows current."
group: GitHub Actions
order: 160
---

Add `.github/dependabot.yml` to receive weekly pull requests whenever pinned GitHub Actions (such as `actions/checkout`, `actions/cache`, or `actions/deploy-pages`) publish updates:

```yaml
version: 2
updates:
  - package-ecosystem: "github-actions"
    directory: "/"
    schedule:
      interval: "weekly"
```

Review each Dependabot PR against your CI checks before merging.
