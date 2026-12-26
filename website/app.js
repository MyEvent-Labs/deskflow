(function () {
  'use strict';

  var REPO = 'MyEvent-Labs/kvmspace';
  var RELEASES = 'https://github.com/' + REPO + '/releases';
  var root = document.documentElement;

  // ---- theme toggle -------------------------------------------------------
  var toggle = document.getElementById('theme-toggle');
  var systemDark = window.matchMedia('(prefers-color-scheme: dark)');

  function isDark() {
    return root.dataset.theme ? root.dataset.theme === 'dark' : systemDark.matches;
  }
  function labelToggle() {
    toggle.setAttribute('aria-label', isDark() ? 'Switch to light mode' : 'Switch to dark mode');
  }
  toggle.addEventListener('click', function () {
    var next = isDark() ? 'light' : 'dark';
    root.dataset.theme = next;
    try { localStorage.setItem('theme', next); } catch (e) { /* not saved, still applies to this visit */ }
    labelToggle();
  });
  systemDark.addEventListener('change', labelToggle);
  labelToggle();

  // ---- downloads ----------------------------------------------------------
  var KINDS = [
    { test: /-win-x64\.msi$/, os: 'windows', label: 'Windows 11 and 10', detail: 'Installer, Intel and AMD (x64)' },
    { test: /-win-arm64\.msi$/, os: 'windows-arm', label: 'Windows 11 on Arm', detail: 'Installer, Snapdragon (arm64)' },
    { test: /-win-x64-portable\.zip$/, os: '', label: 'Windows portable', detail: 'Zip, no install, x64' },
    { test: /-win-arm64-portable\.zip$/, os: '', label: 'Windows portable on Arm', detail: 'Zip, no install, arm64' },
    { test: /-macos-arm64\.dmg$/, os: 'mac', label: 'macOS, Apple silicon', detail: 'Disk image, M-series Macs, macOS 14 or later' },
    { test: /-macos-x86_64\.dmg$/, os: 'mac-intel', label: 'macOS, Intel', detail: 'Disk image, Intel Macs, macOS 12 or later' },
    { test: /-arch-x86_64\.pkg\.tar\.zst$/, os: 'arch', label: 'Arch Linux and Omarchy', detail: 'pacman package, x86_64' },
    { test: /ubuntu.*\.deb$/, os: 'deb', label: 'Ubuntu', detail: 'deb package, x86_64' },
    { test: /debian.*\.deb$/, os: '', label: 'Debian', detail: 'deb package, x86_64' },
    { test: /fedora.*\.rpm$/, os: 'rpm', label: 'Fedora', detail: 'rpm package, x86_64' }
  ];

  function detectOs() {
    var ua = navigator.userAgent || '';
    var platform = (navigator.userAgentData && navigator.userAgentData.platform) || navigator.platform || '';
    if (/Win/i.test(platform) || /Windows/i.test(ua)) return 'windows';
    if (/Mac/i.test(platform) || /Macintosh/i.test(ua)) return 'mac';
    if (/Ubuntu/i.test(ua)) return 'deb';
    if (/Fedora/i.test(ua)) return 'rpm';
    if (/Linux/i.test(platform) || /Linux/i.test(ua)) return 'arch';
    return '';
  }

  function megabytes(bytes) {
    return (bytes / 1048576).toFixed(bytes < 10485760 ? 1 : 0) + ' MB';
  }

  var line = document.getElementById('release-line');
  var note = document.getElementById('downloads-note');
  var list = document.getElementById('download-list');
  var primary = document.getElementById('primary-download');

  function showFallback(message) {
    line.textContent = message;
    note.innerHTML = '';
    note.appendChild(document.createTextNode(message + ' '));
    var a = document.createElement('a');
    a.href = RELEASES;
    a.textContent = 'Open the releases page on GitHub.';
    note.appendChild(a);
  }

  function render(release) {
    var version = String(release.tag_name || '').replace(/^v/, '');
    var assets = (release.assets || []).filter(function (a) {
      return typeof a.browser_download_url === 'string' &&
        a.browser_download_url.indexOf('https://github.com/' + REPO + '/') === 0;
    });
    var os = detectOs();
    var shown = 0;

    KINDS.forEach(function (kind) {
      var asset = assets.find(function (a) { return kind.test.test(a.name); });
      if (!asset) return;
      shown += 1;

      var li = document.createElement('li');
      var a = document.createElement('a');
      a.className = 'download';
      a.href = asset.browser_download_url;
      var title = document.createElement('strong');
      title.textContent = kind.label;
      var detail = document.createElement('span');
      detail.textContent = kind.detail + ' · ' + megabytes(asset.size);
      var file = document.createElement('code');
      file.textContent = asset.name;
      a.appendChild(title);
      a.appendChild(detail);
      a.appendChild(file);
      li.appendChild(a);
      list.appendChild(li);

      if (kind.os && kind.os === os) {
        primary.href = asset.browser_download_url;
        primary.textContent = 'Download for ' + kind.label;
      }
    });

    if (!shown) {
      showFallback('Version ' + version + ' has no installers attached yet.');
      return;
    }

    var date = release.published_at ? new Date(release.published_at) : null;
    line.textContent = 'Version ' + version +
      (date && !isNaN(date) ? ', released ' + date.toLocaleDateString(undefined, { year: 'numeric', month: 'long', day: 'numeric' }) : '') +
      (os === 'mac' ? '. Intel Mac? Use the Intel download below.' : '.');
    note.textContent = 'Version ' + version + '. Each file has a SHA-256 checksum on the release page.';
    list.hidden = false;
  }

  fetch('https://api.github.com/repos/' + REPO + '/releases/latest', { headers: { Accept: 'application/vnd.github+json' } })
    .then(function (response) {
      if (response.status === 404) throw new Error('none');
      if (!response.ok) throw new Error('http');
      return response.json();
    })
    .then(render)
    .catch(function (error) {
      showFallback(error.message === 'none'
        ? 'The first release is being prepared.'
        : 'The file list could not be loaded just now.');
    });
})();
