# Bravo website

Static site for `bravo.emu.vercel.app` (or any static host). No build step:
`index.html` + `assets/` + `vercel.json`. Release downloads live in
`releases/beta_1.0.0/` (copied from the repo-root `releases/` folder).

## Design

- Palette (project branding): bg `#171A21`, cream `#F1EBDD`, lime `#B7F34C`, pink `#FF5C8D`.
- Layout references (visual inspiration only, all assets original/free):
  ntch.design, ivan.technology/works, vadimcarazan.com, zujistudio.com,
  memoryquest.nl, freecode.sh. Screenshots are real launcher captures from
  this repo.
- Fonts: system stack (no webfont downloads, nothing to license).

## Deploy to Vercel

```bat
cd website
vercel --prod
```

Then attach the project domain `bravo.emu.vercel.app` in the Vercel dashboard
(Settings → Domains), or rename the project to `bravo-emu` to get that
subdomain automatically.

## Refreshing the release files

Rebuild, then copy the four release artifacts into `releases/beta_1.0.0/`:

- `Bravo_Setup_beta_1.0.0.exe`
- `Bravo_Windows_portable_beta_1.0.0.zip`
- `Bravo_R36S_beta_1.0.0.zip`
- `Bravo_Source_beta_1.0.0.zip`
