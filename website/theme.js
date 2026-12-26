// Sets the theme before the page paints, so there is no flash of the wrong one.
(function () {
  var saved = null;
  try { saved = localStorage.getItem('theme'); } catch (e) { /* storage blocked: follow the system */ }
  if (saved === 'light' || saved === 'dark') document.documentElement.dataset.theme = saved;
})();
