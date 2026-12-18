# Aftermarket GitHub Pages

The public site is a dependency-free static page deployed from `docs/`.

## Local preview

Open `docs/index.html` directly in Chromium, or serve the repository root and
visit `/docs/`. All project images and links are relative to the `docs/`
artifact so the same files work locally and at
`https://myrqyry.github.io/aftermarket/`.

## Shared visual contract

`docs/assets/expressive-ui/` is vendored from the canonical Loam web contract.
Keep project-specific palette, composition, and feature styling in
`docs/assets/site.css`.

Refresh or verify the shared files from the Loam workspace:

```bash
node ~/loam/neumorphic-ui/scripts/sync-web-style.mjs \
  ~/loam/obs-ui-augment/docs/assets/expressive-ui

node ~/loam/neumorphic-ui/scripts/sync-web-style.mjs --check \
  ~/loam/obs-ui-augment/docs/assets/expressive-ui
```

## Validation

The Pages workflow runs the dependency-free validator before uploading:

```bash
python3 .github/scripts/check_pages_site.py docs
node --check docs/assets/site.js
git diff --check
```

The validator checks the entry point, required metadata, heading and language
semantics, image alt text, in-page anchors, local HTML assets, and recursively
referenced CSS imports and URLs.

## Deployment

`.github/workflows/pages.yml` uploads `docs/` and deploys through the
repository's `github-pages` environment on changes to the site or workflow.
The repository's Pages source must be GitHub Actions.

## Reusing the pattern

For another plugin:

1. Preserve the validator and deployment workflow.
2. Replace the project copy, identity colors, metadata, canonical URLs, and
   screenshots with current repository evidence.
3. Keep development/release status honest; do not turn an unqualified build
   into a download claim.
4. Run desktop and phone Chromium renders in both supported color schemes.
5. Enable Pages only after the committed artifact and workflow are ready.
