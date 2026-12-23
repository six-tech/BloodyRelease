---
title: "GitLab CI"
description: "Run BloodyRelease in GitLab CI/CD using project access tokens, --forge gitlab, and libcurl dev headers."
group: Guides
order: 200
---

BloodyRelease supports GitLab Merge Requests and Releases via `--forge gitlab`.

## 1. Create a GitLab token

1. Open your group or repository in GitLab.
2. Navigate to **Settings -> Access tokens -> Add new token**.
3. Assign the **Maintainer** role and grant `api` and `write_repository` scopes.
4. Store the token as a masked CI/CD variable named `BLOODY_RELEASE_TOKEN` under **Settings -> CI/CD -> Variables**.
5. Optionally look up the bot username under **Manage -> Members** and store its email (`$USERNAME@noreply.gitlab.com`) as `BLOODY_RELEASE_BOT_EMAIL`.

## 2. Configure `.gitlab-ci.yml`

```yaml
variables:
  BLOOD_VERSION: "0.0.19"
  GIT_DEPTH: "0"

stages:
  - release

.bloody_setup:
  image: ubuntu:24.04
  before_script:
    - apt-get update && apt-get install -y curl git clang libcurl4-openssl-dev ca-certificates
    - curl -fsSL https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh | sh -s -- --version "$BLOOD_VERSION"
    - export PATH="$HOME/.blood/bin:$PATH"
    - curl -fsSL https://github.com/six-tech/BloodyRelease/releases/latest/download/bloody-release -o /usr/local/bin/bloody-release
    - chmod +x /usr/local/bin/bloody-release

bloody_release:
  stage: release
  extends: .bloody_setup
  rules:
    - if: $CI_COMMIT_BRANCH == $CI_DEFAULT_BRANCH
  script:
    - bloody-release release --forge gitlab --git-token "$BLOODY_RELEASE_TOKEN"

bloody_release_pr:
  stage: release
  extends: .bloody_setup
  resource_group: bloody-release-pr
  rules:
    - if: $CI_COMMIT_BRANCH == $CI_DEFAULT_BRANCH
  script:
    - bloody-release release-pr --forge gitlab --git-token "$BLOODY_RELEASE_TOKEN"
```

## Notes

- `GIT_DEPTH: "0"` ensures full commit and tag history is available.
- `resource_group: bloody-release-pr` plays the same role as GitHub Actions `concurrency` so parallel pipelines do not race to open duplicate Merge Requests.
- Self-hosted GitLab instances work automatically via the repository's Git remote URL parsed by `RepoUrl`.
