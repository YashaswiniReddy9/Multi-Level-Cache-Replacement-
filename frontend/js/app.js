(function () {
  const nav = document.getElementById('mainNav');
  nav.addEventListener('click', event => {
    const button = event.target.closest('[data-page]');
    if (!button) return;
    document.querySelectorAll('.nav-link').forEach(item => item.classList.remove('active'));
    document.querySelectorAll('.page').forEach(page => page.classList.remove('active'));
    button.classList.add('active');
    document.getElementById(button.dataset.page).classList.add('active');
  });

  document.getElementById('applyConfig').addEventListener('click', async () => {
    try {
      await CacheAPI.config({
        l1Capacity: Number(document.getElementById('l1Capacity').value),
        l2Capacity: Number(document.getElementById('l2Capacity').value),
        l1Policy: document.getElementById('l1Policy').value,
        l2Policy: document.getElementById('l2Policy').value,
        mode: document.getElementById('cacheMode').value,
        l1Cost: Number(document.getElementById('l1Cost').value),
        l2Cost: Number(document.getElementById('l2Cost').value),
        memoryCost: Number(document.getElementById('memoryCost').value),
        writeCost: Number(document.getElementById('writeCost').value)
      });
      alert('Configuration applied.');
    } catch (error) { alert(error.message); }
  });

  async function refreshDashboard() {
    try {
      const [metrics, l1, l2, status] = await Promise.all([
        CacheAPI.metrics(), CacheAPI.l1(), CacheAPI.l2(), CacheAPI.status()
      ]);
      document.getElementById('serverStatus').textContent =
        status.running ? (status.paused ? 'Paused' : 'Running') : 'Ready';
      document.getElementById('dashRequests').textContent = metrics.totalRequests;
      document.getElementById('dashHit').textContent =
        (metrics.hitRatio * 100).toFixed(2) + '%';
      document.getElementById('dashMiss').textContent =
        (metrics.missRatio * 100).toFixed(2) + '%';
      document.getElementById('dashCost').textContent =
        metrics.averageAccessCost.toFixed(3);
      document.getElementById('dashL1').textContent = l1.length + ' entries';
      document.getElementById('dashL2').textContent = l2.length + ' entries';
      if (window.updateCacheVisualization) {
        window.updateCacheVisualization(l1, l2);
      }
      if (window.updateAnalytics) window.updateAnalytics(metrics);
    } catch (_) {
      document.getElementById('serverStatus').textContent = 'Server unavailable';
    }
  }

  document.getElementById('generateTrace').addEventListener('click', async () => {
    try {
      const result = await CacheAPI.generate({
        kind: document.getElementById('traceKind').value,
        count: Number(document.getElementById('traceCount').value),
        addressRange: Number(document.getElementById('addressRange').value),
        writeRatio: Number(document.getElementById('writeRatio').value),
        priorityMax: Number(document.getElementById('priorityMax').value),
        seed: Number(document.getElementById('traceSeed').value)
      });
      document.getElementById('traceMessage').textContent =
        `Generated ${result.count} requests.`;
    } catch (error) {
      document.getElementById('traceMessage').textContent = error.message;
    }
  });

  document.getElementById('importCsv').addEventListener('click', async () => {
    const file = document.getElementById('csvFile').files[0];
    if (!file) {
      document.getElementById('traceMessage').textContent = 'Choose a CSV file first.';
      return;
    }
    try {
      const result = await CacheAPI.importCSV(await file.text());
      document.getElementById('traceMessage').textContent =
        `Imported ${result.count} requests.`;
    } catch (error) {
      document.getElementById('traceMessage').textContent = error.message;
    }
  });

  document.getElementById('downloadTrace').addEventListener('click', () => {
    window.location.href = '/api/trace/export';
  });

  document.getElementById('downloadJson').addEventListener('click', () => {
    window.location.href = '/api/report/export';
  });

  document.getElementById('downloadCsv').addEventListener('click', async () => {
    window.location.href = '/api/report/export/csv';
  });

  setInterval(refreshDashboard, 500);
  refreshDashboard();
})();
