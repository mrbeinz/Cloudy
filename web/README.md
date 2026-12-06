# Cloudy website

A single-page static landing site for Cloudy. Lives in `web/` so it ships from the main repo, builds on every push.

## Deploy to Render (one-time, ~2 min)

1. Go to [render.com](https://render.com) → New +  → **Static Site**
2. Connect your GitHub, pick `mrbeinz/Cloudy`
3. In the "Advanced" section:
   - **Root Directory:** `web`
   - **Build Command:** (leave blank)
   - **Publish Directory:** `.`
4. Click **Create Static Site**

Render auto-redeploys on every push to main. Free tier is fine for this kind of site.

### Or use `render.yaml` (zero-config)

The included `render.yaml` sets everything up automatically. On Render:
- New + → **Blueprint**
- Connect the repo
- Render reads `web/render.yaml` and sets up `cloudy-site` as a static site

## Local preview

```bash
cd web
python3 -m http.server 8000
```

Open http://localhost:8000.

## What it does

- Fetches the latest release from `api.github.com/repos/mrbeinz/Cloudy/releases/latest`
- Wires both Download buttons at the live `cloudy.zip` asset
- Shows the current version tag in the hero badge

The page is fully static — no backend needed, no secrets.
