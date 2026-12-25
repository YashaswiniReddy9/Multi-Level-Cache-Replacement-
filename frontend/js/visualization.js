(function () {
  function render(containerId, entries) {
    const container = document.querySelector(`#${containerId} .entries`);
    container.innerHTML = '';
    entries.forEach(entry => {
      const chip = document.createElement('span');
      chip.className = 'entry-chip' + (entry.dirty ? ' dirty' : '');
      chip.textContent = `${entry.blockId}${entry.dirty ? ' *' : ''}`;
      chip.title = `Priority ${entry.priority}, frequency ${entry.frequency}`;
      container.appendChild(chip);
    });
  }

  window.updateCacheVisualization = function (l1, l2) {
    render('l1Visual', l1);
    render('l2Visual', l2);
  };
})();
