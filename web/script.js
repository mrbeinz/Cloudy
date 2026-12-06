// Fetch latest release + lifetime download count from GitHub API,
// wire the download button and the counter.
(async function () {
  const owner  = 'mrbeinz';
  const repo   = 'Cloudy';
  const btn    = document.getElementById('download-btn');
  const sub    = document.getElementById('cta-sub');
  const count  = document.getElementById('dl-count');

  function fmt(n) {
    if (n == null) return '—';
    if (n >= 1000000) return (n / 1000000).toFixed(1) + 'M';
    if (n >= 1000)    return (n / 1000).toFixed(1) + 'K';
    return String(n);
  }

  // Latest release — wire the big Download button
  try {
    const latestRes = await fetch(
      `https://api.github.com/repos/${owner}/${repo}/releases/latest`,
      { headers: { 'Accept': 'application/vnd.github+json' } }
    );
    if (latestRes.ok) {
      const latest = await latestRes.json();
      const assets = latest.assets || [];
      const zip = assets.find(a => /\.zip$/i.test(a.name));
      const exe = assets.find(a => /\.exe$/i.test(a.name));
      const chosen = zip || exe;
      if (chosen) {
        btn.href = chosen.browser_download_url;
        const sizeMb = (chosen.size / 1024 / 1024).toFixed(1);
        sub.textContent = `${latest.tag_name} · ${sizeMb} MB`;
      }
    }
  } catch (_) { /* fallback href already points at /releases/latest */ }

  // Lifetime download count — sum every asset of every release
  try {
    const allRes = await fetch(
      `https://api.github.com/repos/${owner}/${repo}/releases?per_page=100`,
      { headers: { 'Accept': 'application/vnd.github+json' } }
    );
    if (allRes.ok) {
      const releases = await allRes.json();
      let total = 0;
      for (const rel of releases) {
        for (const a of (rel.assets || [])) total += (a.download_count || 0);
      }
      count.textContent = fmt(total);
    }
  } catch (_) { count.textContent = '—'; }
})();
