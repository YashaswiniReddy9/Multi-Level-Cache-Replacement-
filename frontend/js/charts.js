(function () {
  const charts = {};
  function chart(id, type, labels, datasets, options = {}) {
    if (typeof Chart === 'undefined') return;
    if (charts[id]) charts[id].destroy();
    charts[id] = new Chart(document.getElementById(id), {type, data:{labels,datasets}, options});
  }

  window.updateAnalytics = function (metrics) {
    chart('hitMissChart','doughnut',['Hits','Misses'],[
      {data:[metrics.overallHits || 0, metrics.overallMisses || 0], backgroundColor:['#35d399','#ff6577']}
    ],{plugins:{legend:{labels:{color:'#dcecff'}}}});
    chart('levelChart','bar',['L1','L2'],[
      {label:'Hits',data:[metrics.l1Hits,metrics.l2Hits],backgroundColor:'#38a7ff'},
      {label:'Misses',data:[metrics.l1Misses,metrics.l2Misses],backgroundColor:'#ff6577'}
    ],{plugins:{legend:{labels:{color:'#dcecff'}}}});
    chart('evictionChart','bar',['L1 Evictions','L2 Evictions'],[
      {label:'Evictions',data:[metrics.l1Evictions,metrics.l2Evictions],backgroundColor:'#53d7ff'}
    ],{plugins:{legend:{labels:{color:'#dcecff'}}}});
    chart('costChart','bar',['Average Access Cost','Simulated Cost'],[
      {label:'Cost',data:[metrics.averageAccessCost,metrics.simulatedCost],backgroundColor:'#9a79ff'}
    ],{plugins:{legend:{labels:{color:'#dcecff'}}}});
  };

  document.getElementById('runComparison').addEventListener('click', async () => {
    try {
      const rows = await CacheAPI.compare();
      chart('comparisonHitChart','bar',
        rows.map(row => `${row.policy}/${row.mode}`),
        [{label:'Hit Ratio',data:rows.map(row => row.hitRatio * 100),
          backgroundColor:'#35d399'}],
        {scales:{y:{beginAtZero:true,max:100}},plugins:{legend:{labels:{color:'#dcecff'}}}});
      chart('comparisonCostChart','bar',
        rows.map(row => `${row.policy}/${row.mode}`),
        [{label:'Average Cost',data:rows.map(row => row.averageAccessCost),
          backgroundColor:'#38a7ff'}],
        {plugins:{legend:{labels:{color:'#dcecff'}}}});
      const table = document.getElementById('comparisonTable');
      table.innerHTML = '<table><thead><tr><th>Policy</th><th>Mode</th><th>Hit Ratio</th><th>Miss Ratio</th><th>Evictions</th><th>Average Cost</th><th>Time (ms)</th></tr></thead><tbody>' +
        rows.map(row => `<tr><td>${row.policy}</td><td>${row.mode}</td><td>${(row.hitRatio*100).toFixed(2)}%</td><td>${(row.missRatio*100).toFixed(2)}%</td><td>${row.evictions}</td><td>${row.averageAccessCost.toFixed(3)}</td><td>${row.executionTimeMs.toFixed(3)}</td></tr>`).join('') +
        '</tbody></table>';
    } catch (error) { alert(error.message); }
  });
})();
