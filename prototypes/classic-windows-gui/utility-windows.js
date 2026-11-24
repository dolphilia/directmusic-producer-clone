(() => {
  const byId = (id) => document.getElementById(id);
  const stage = byId('utility-stage');
  const desk = byId('utility-desk');
  const main = byId('utility-main');
  const minimize = byId('utility-minimize');
  const restore = byId('utility-restore');
  const hideOnSwitch = byId('utility-hide');
  const foreground = [...document.querySelectorAll('input[name="foreground"]')];
  const status = byId('utility-status');
  const announce = (message) => { status.textContent = message; };
  const panels = ['tool', 'palette'].map((name) => ({
    window: byId(`utility-${name}`),
    open: byId(`open-utility-${name}`),
    close: byId(`close-utility-${name}`),
    closed: false,
  }));

  function updateVisibility() {
    const temporarilyHidden = main.hidden || (stage.dataset.front === 'other' && hideOnSwitch.checked);
    restore.disabled = !main.hidden;
    for (const panel of panels) {
      panel.window.hidden = panel.closed || temporarilyHidden;
      panel.open.disabled = !panel.closed;
    }
  }

  function showApp(app) {
    if (app === 'main') main.hidden = false;
    stage.dataset.front = app;
    foreground.find((input) => input.value === app).checked = true;
    updateVisibility();
  }

  function switchApp(app) {
    showApp(app);
    announce(app === 'main' ? 'メインが前面にあります。' : '別のアプリが前面にあります。');
  }

  foreground.forEach((input) => input.addEventListener('change', () => switchApp(input.value)));
  byId('utility-other').addEventListener('click', () => switchApp('other'));
  for (const window of [main, ...panels.map((panel) => panel.window)]) {
    const activate = () => {
      if (stage.dataset.front !== 'main') switchApp('main');
    };
    window.addEventListener('pointerdown', activate);
    window.addEventListener('focusin', activate);
  }

  hideOnSwitch.addEventListener('change', () => {
    updateVisibility();
    announce(hideOnSwitch.checked ? 'アプリ切替時に補助窓を隠します。' : 'アプリ切替時も補助窓の表示を保ちます。');
  });

  minimize.addEventListener('click', () => {
    main.hidden = true;
    showApp('other');
    restore.focus();
    announce('メインと補助窓を最小化しました。');
  });
  restore.addEventListener('click', () => {
    showApp('main');
    minimize.focus();
    announce('メインを復元しました。');
  });

  let drag;
  for (const panel of panels) {
    const caption = panel.window.querySelector('.caption');
    const title = caption.querySelector('strong').textContent;
    panel.close.addEventListener('click', () => {
      panel.closed = true;
      updateVisibility();
      panel.open.focus();
      announce(`${title}を閉じました。`);
    });
    panel.open.addEventListener('click', () => {
      panel.closed = false;
      showApp('main');
      panel.close.focus();
      announce(`${title}を開きました。`);
    });
    caption.addEventListener('pointerdown', (event) => {
      if (event.button !== 0 || !event.isPrimary || event.target.closest('button')) return;
      event.preventDefault();
      const bounds = panel.window.getBoundingClientRect();
      drag = { panel: panel.window, id: event.pointerId, x: event.clientX - bounds.left, y: event.clientY - bounds.top };
      caption.setPointerCapture(event.pointerId);
    });
  }
  document.addEventListener('pointermove', (event) => {
    if (event.pointerId !== drag?.id) return;
    const { panel, x, y } = drag;
    const area = desk.getBoundingClientRect();
    const left = Math.max(0, Math.min(area.width - panel.offsetWidth, event.clientX - area.left - x));
    const top = Math.max(0, Math.min(area.height - panel.offsetHeight, event.clientY - area.top - y));
    panel.style.setProperty('--float-left', `${left / area.width * 100}%`);
    panel.style.setProperty('--float-top', `${top}px`);
  });
  function stopDrag(event) {
    if (event.pointerId === drag?.id) drag = undefined;
  }
  document.addEventListener('pointerup', stopDrag);
  document.addEventListener('pointercancel', stopDrag);
  window.addEventListener('blur', () => { drag = undefined; });

  const canvas = byId('utility-canvas');
  const tools = [...stage.querySelectorAll('button[data-tool]')];
  tools.forEach((button) => button.addEventListener('click', () => {
    tools.forEach((tool) => tool.setAttribute('aria-pressed', String(tool === button)));
    canvas.toggleAttribute('data-drawing', button.dataset.tool === 'draw');
    announce(`ツール · ${button.textContent}`);
  }));
  stage.querySelectorAll('button[data-overlay]').forEach((button) => button.addEventListener('click', () => {
    const enabled = button.getAttribute('aria-pressed') === 'false';
    button.setAttribute('aria-pressed', String(enabled));
    canvas.toggleAttribute(`data-hide-${button.dataset.overlay}`, !enabled);
    announce(`${button.textContent}を${enabled ? '表示' : '非表示'}にしました。`);
  }));

  switchApp(foreground.find((input) => input.checked).value);
})();
