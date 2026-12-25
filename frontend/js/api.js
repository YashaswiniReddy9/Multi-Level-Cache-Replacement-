window.CacheAPI = {
  async request(path, options = {}) {
    const response = await fetch(path, {
      headers: {'Content-Type': 'application/json'},
      ...options
    });
    const text = await response.text();
    let data = {};
    try { data = text ? JSON.parse(text) : {}; } catch (_) {
      data = {text};
    }
    if (!response.ok) throw new Error(data.error || `HTTP ${response.status}`);
    return data;
  },
  config(data) { return this.request('/api/simulation/config', {method:'POST', body:JSON.stringify(data)}); },
  start(data={}) { return this.request('/api/simulation/start', {method:'POST', body:JSON.stringify(data)}); },
  step() { return this.request('/api/simulation/step', {method:'POST', body:'{}'}); },
  pause() { return this.request('/api/simulation/pause', {method:'POST', body:'{}'}); },
  resume() { return this.request('/api/simulation/resume', {method:'POST', body:'{}'}); },
  reset() { return this.request('/api/simulation/reset', {method:'POST', body:'{}'}); },
  status() { return this.request('/api/simulation/status'); },
  metrics() { return this.request('/api/simulation/metrics'); },
  l1() { return this.request('/api/cache/l1'); },
  l2() { return this.request('/api/cache/l2'); },
  generate(data) { return this.request('/api/trace/generate', {method:'POST', body:JSON.stringify(data)}); },
  async importCSV(csv) {
    const response = await fetch('/api/trace/import', {
      method: 'POST',
      headers: {'Content-Type': 'text/csv'},
      body: csv
    });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || `HTTP ${response.status}`);
    return data;
  },
  compare() { return this.request('/api/algorithms/compare'); }
};
