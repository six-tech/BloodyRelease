# BloodyRelease documentation site

The source of https://six-tech.github.io/BloodyRelease/. An [Astro](https://astro.build) static site:
a landing page plus 37 documentation pages with sidebar, table of contents, search (Pagefind),
Mermaid diagrams, and prev/next navigation.

```sh
pnpm install
pnpm dev            # http://localhost:4321/BloodyRelease/
pnpm build          # static site in dist/ plus the search index
pnpm check:links    # verify every internal link and anchor in dist/
```

> **Blood symlink note:** Never leave `docs/node_modules/` inside a Blood workspace while running
> `blood check` or `blood test`. Run Astro builds in a sibling staging copy (or CI) and commit only
> `docs/pnpm-lock.yaml`.

## Where things live

| Path | What |
|---|---|
| `content/index.md` | Landing page: hero, facts, feature cards, quick tour (frontmatter drives the hero) |
| `content/docs/**/*.md` | Documentation pages; `group` and `order` in the frontmatter build the sidebar |
| `site.config.mjs` | Which library this site documents (`bloodyrelease` / `BloodyRelease`) |
| `src/` | Layouts, components, styles, and Markdown plugins |

## Writing pages

Each documentation page needs frontmatter (double-quote any value containing `: `), then Markdown
with no `# H1`:

```yaml
---
title: "Configuration"
description: "Customize BloodyRelease with bloody-release.toml."
group: Guides        # sidebar group, in order of its lowest `order`
order: 210           # ascending across the site; steps of 10
---
```

- Link between pages with relative `.md` paths (`[Configuration](./config.md#the-changelog-section)`).
  The build rewrites links and fails on broken targets; site-root paths are rejected.
- Callouts: `:::tip Title`, paragraph text, `:::` on consecutive lines (`tip`, `info`, `note`,
  `warning`, `danger`, `caution`, `important`, `details`).
- Code fences support `blood`, `toml`, `yaml`, `json`, `bash`, `markdown`, `diff`, `html`, `jinja2`,
  and `text`.
- Diagrams: `mermaid` fences render as SVG in the browser and follow the light/dark theme.

## Deployment

`.github/workflows/docs.yml` builds this directory on pull requests and deploys to GitHub Pages on
pushes to `main`. Pages must be configured with **Source: GitHub Actions** once in repository
settings. `PUBLIC_SITE_BASE=/` builds for a site served from the root.
