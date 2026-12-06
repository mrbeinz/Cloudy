// Fetch the latest Cloudy release from GitHub and wire the download buttons + version badge.
(async function() {
  const api = 'https://api.github.com/repos/mrbeinz/Cloudy/releases/latest';
  const label  = document.getElementById('version-label');
  const btn    = document.getElementById('download-btn');
  const btn2   = document.getElementById('download-btn-2');
  const size   = document.getElementById('cta-size');
  const size2  = document.getElementById('cta-size-2');

  function humanBytes(n) {
    if (!n) return '';
    if (n > 1024 * 1024) return (n / 1024 / 1024).toFixed(1) + ' MB';
    return (n / 1024).toFixed(0) + ' KB';
  }

  try {
    const r = await fetch(api, { headers: { 'Accept': 'application/vnd.github+json' }});
    if (!r.ok) throw new Error('bad status ' + r.status);
    const j = await r.json();
    const tag = j.tag_name || 'latest';
    label.textContent = tag + ' · live on GitHub';

    // Prefer the .zip asset (SmartScreen-friendly), fall back to .exe
    const assets = j.assets || [];
    const zip = assets.find(a => /\.zip$/i.test(a.name));
    const exe = assets.find(a => /\.exe$/i.test(a.name));
    const chosen = zip || exe;
    if (chosen) {
      btn.href = chosen.browser_download_url;
      if (btn2) btn2.href = chosen.browser_download_url;
      const sizeStr = humanBytes(chosen.size);
      if (sizeStr) {
        size.textContent  = '(' + chosen.name + ' · ' + sizeStr + ')';
        if (size2) size2.textContent = '(' + sizeStr + ')';
      }
    }
  } catch (err) {
    label.textContent = 'latest release · on GitHub';
    // keep default href pointing at /releases/latest — still works
  }
})();
