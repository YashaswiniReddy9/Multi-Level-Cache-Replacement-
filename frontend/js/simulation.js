(function () {
  let timer = null;

  async function stepOnce() {
    try {
      const result = await CacheAPI.step();
      const stream = document.getElementById('requestStream');
      const line = document.createElement('div');
      line.innerHTML =
        `<span>Block ${result.request.blockId}</span> · ${result.request.operation} · ` +
        `Priority ${result.request.priority} · ` +
        `<b class="${result.status === 'hit' ? 'hit' : 'miss'}">${result.status.toUpperCase()}</b> · ` +
        `<span class="level">${result.level}</span>` +
        (result.evictedIds.length ? ` · Evicted: ${result.evictedIds.join(', ')}` : '');
      stream.prepend(line);
      if (window.updateCacheVisualization) {
        window.updateCacheVisualization(result.l1, result.l2);
      }
      document.getElementById('lastEvent').textContent =
        `Block ${result.request.blockId}: ${result.status} in ${result.level}`;
      const activity = document.getElementById('activity');
      activity.prepend(line.cloneNode(true));
      while (activity.children.length > 30) activity.lastElementChild.remove();
    } catch (error) {
      stopAuto();
      alert(error.message);
    }
  }

  function stopAuto() {
    if (timer) clearInterval(timer);
    timer = null;
  }

  document.getElementById('startSimulation').addEventListener('click', async () => {
    try {
      await CacheAPI.start({defaultTrace:true});
      await stepOnce();
      stopAuto();
      const speed = Number(document.getElementById('speed').value);
      timer = setInterval(stepOnce, Math.max(20, 1200 / speed));
    } catch (error) { alert(error.message); }
  });
  document.getElementById('pauseSimulation').addEventListener('click', async () => {
    stopAuto();
    await CacheAPI.pause();
  });
  document.getElementById('resumeSimulation').addEventListener('click', async () => {
    await CacheAPI.resume();
    stopAuto();
    const speed = Number(document.getElementById('speed').value);
    timer = setInterval(stepOnce, Math.max(20, 1200 / speed));
  });
  document.getElementById('stepSimulation').addEventListener('click', stepOnce);
  document.getElementById('invalidateBlock').addEventListener('click', async () => {
    const value = prompt('Block ID to invalidate');
    if (value === null || value.trim() === '') return;
    const blockId = Number(value);
    if (!Number.isInteger(blockId) || blockId < 0) {
      alert('Enter a non-negative integer block ID.');
      return;
    }
    try {
      const result = await CacheAPI.request('/api/simulation/invalidate',
        {method:'POST', body:JSON.stringify({blockId})});
      document.getElementById('lastEvent').textContent =
        `Block ${blockId}: ${result.invalidated ? 'invalidated' : 'not found'}`;
    } catch (error) { alert(error.message); }
  });
  document.getElementById('resetSimulation').addEventListener('click', async () => {
    stopAuto();
    await CacheAPI.reset();
    document.getElementById('requestStream').textContent = '';
    document.getElementById('lastEvent').textContent = 'Waiting for simulation';
  });
})();
