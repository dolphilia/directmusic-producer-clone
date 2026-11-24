(() => {
  const byId = (id) => document.getElementById(id);
  const stages = document.querySelectorAll('.stage[data-theme]');
  const status = byId('lab-status');
  const announce = (message) => { status.textContent = message; };

  // Touch may defer :active until the browser distinguishes a tap from a scroll.
  let touchPress;
  document.addEventListener('pointerdown', (event) => {
    const button = event.target.closest('button.win-button:enabled');
    if (!button || event.pointerType !== 'touch' || !event.isPrimary) return;
    touchPress = { button, pointerId: event.pointerId };
    button.setAttribute('data-pointer-down', '');
  });
  document.addEventListener('pointermove', (event) => {
    if (event.pointerId !== touchPress?.pointerId) return;
    const underPointer = document.elementFromPoint(event.clientX, event.clientY);
    touchPress.button.toggleAttribute('data-pointer-down', touchPress.button.contains(underPointer));
  });
  function releaseTouchPress(event) {
    if (event.pointerId !== touchPress?.pointerId) return;
    touchPress.button.removeAttribute('data-pointer-down');
    touchPress = undefined;
  }
  document.addEventListener('pointerup', releaseTouchPress);
  document.addEventListener('pointercancel', releaseTouchPress);

  const appearances = document.querySelectorAll('input[name="appearance"]');
  function setAppearance(version) {
    stages.forEach((stage) => { stage.dataset.theme = version; });
    byId('lab-theme').textContent = `Windows ${version}`;
    byId('toolbar-note').textContent = version === '95'
      ? 'このプリセットは通常時から凸枠を表示します。'
      : 'フラット枠はポインターを重ねると浮き出ます。';
  }

  appearances.forEach((input) => input.addEventListener('change', () => setAppearance(input.value)));
  setAppearance(document.querySelector('input[name="appearance"]:checked').value);

  const commandForm = byId('command-form');
  const exampleName = byId('example-name');
  commandForm.addEventListener('submit', (event) => {
    event.preventDefault();
    const name = exampleName.value.trim();
    announce(name ? `OK · 「${name}」を確定` : 'OK · 空の名前を確定');
  });
  byId('cancel-command').addEventListener('click', () => {
    commandForm.reset();
    announce('キャンセル · 名前を初期値に戻しました');
  });
  commandForm.addEventListener('keydown', (event) => {
    if (event.key === 'Escape' && !event.isComposing) byId('cancel-command').click();
  });

  const gridChoice = byId('grid-choice');
  const gridTool = byId('grid-tool');
  const mixedChoice = byId('mixed-choice');
  const mixedLabels = ['オフ', 'オン', '混在'];
  let mixedIndex = 2;

  function setGrid(enabled) {
    gridChoice.checked = enabled;
    gridTool.setAttribute('aria-pressed', String(enabled));
  }

  function updateMixedChoice() {
    mixedChoice.checked = mixedIndex === 1;
    mixedChoice.indeterminate = mixedIndex === 2;
    byId('mixed-state').textContent = mixedLabels[mixedIndex];
  }

  gridChoice.addEventListener('change', () => {
    setGrid(gridChoice.checked);
    announce(gridChoice.checked ? 'グリッドを表示' : 'グリッドを非表示');
  });
  gridTool.addEventListener('click', () => {
    setGrid(!gridChoice.checked);
    announce(gridChoice.checked ? 'グリッドを表示' : 'グリッドを非表示');
  });
  mixedChoice.addEventListener('change', () => {
    mixedIndex = (mixedIndex + 1) % mixedLabels.length;
    updateMixedChoice();
    announce(`揃えを継承 · ${mixedLabels[mixedIndex]}`);
  });
  document.querySelectorAll('input[name="orientation"]').forEach((input) => {
    input.addEventListener('change', () => announce(`配置方向 · ${input.value}`));
  });
  setGrid(gridChoice.checked);
  updateMixedChoice();

  byId('play-demo').addEventListener('click', () => announce('再生ボタンを実行'));
  byId('stop-demo').addEventListener('click', () => announce('停止ボタンを実行'));
  const loop = byId('loop-demo');
  loop.addEventListener('click', () => {
    const enabled = loop.getAttribute('aria-pressed') === 'false';
    loop.setAttribute('aria-pressed', String(enabled));
    announce(`ループ · ${enabled ? 'オン' : 'オフ'}`);
  });

  const split = byId('split-control');
  const menuButton = byId('open-menu');
  const menu = byId('kind-menu');
  const menuItems = [...menu.querySelectorAll('button')];
  let itemKind = menuItems[0].textContent;

  function openMenu(index) {
    menu.hidden = false;
    menuButton.setAttribute('aria-expanded', 'true');
    menuItems[index].focus();
  }

  function closeMenu(restoreFocus = false) {
    if (menu.hidden) return;
    menu.hidden = true;
    menuButton.setAttribute('aria-expanded', 'false');
    if (restoreFocus) menuButton.focus();
  }

  function addItem() {
    announce(`新規 · ${itemKind}を追加`);
  }

  byId('add-demo').addEventListener('click', () => {
    closeMenu();
    addItem();
  });
  menuButton.addEventListener('click', () => {
    if (menu.hidden) openMenu(0);
    else closeMenu(true);
  });
  menuButton.addEventListener('keydown', (event) => {
    if (event.key !== 'ArrowDown' && event.key !== 'ArrowUp') return;
    event.preventDefault();
    openMenu(event.key === 'ArrowDown' ? 0 : menuItems.length - 1);
  });
  menu.addEventListener('keydown', (event) => {
    const index = menuItems.indexOf(document.activeElement);
    switch (event.key) {
      case 'ArrowDown': menuItems[(index + 1) % menuItems.length].focus(); break;
      case 'ArrowUp': menuItems[(index + menuItems.length - 1) % menuItems.length].focus(); break;
      case 'Home': menuItems[0].focus(); break;
      case 'End': menuItems.at(-1).focus(); break;
      case 'Escape': closeMenu(true); break;
      default: return;
    }
    event.preventDefault();
  });
  menuItems.forEach((item) => item.addEventListener('click', () => {
    itemKind = item.textContent;
    addItem();
    closeMenu(true);
  }));
  split.addEventListener('focusout', (event) => {
    if (!split.contains(event.relatedTarget)) closeMenu();
  });
  document.addEventListener('pointerdown', (event) => {
    if (!split.contains(event.target)) closeMenu();
  });

  const scrollPosition = byId('scroll-position');
  const scrollBack = byId('scroll-back');
  const scrollNext = byId('scroll-next');

  function updateScroll() {
    byId('scroll-value').textContent = scrollPosition.value;
    scrollBack.disabled = scrollPosition.value === scrollPosition.min;
    scrollNext.disabled = scrollPosition.value === scrollPosition.max;
  }

  scrollPosition.addEventListener('input', updateScroll);
  scrollBack.addEventListener('click', () => {
    scrollPosition.stepDown();
    updateScroll();
    announce(`スクロール位置 · ${scrollPosition.value} / ${scrollPosition.max}`);
  });
  scrollNext.addEventListener('click', () => {
    scrollPosition.stepUp();
    updateScroll();
    announce(`スクロール位置 · ${scrollPosition.value} / ${scrollPosition.max}`);
  });
  updateScroll();

  const miniWindow = byId('mini-window');
  const miniBody = byId('mini-window-body');
  const minimize = byId('minimize-window');
  const enlarge = byId('enlarge-window');
  const reopen = byId('reopen-window');

  function setWindowButton(button, label) {
    button.setAttribute('aria-label', label);
    button.title = label;
  }

  function setCollapsed(collapsed) {
    miniBody.hidden = collapsed;
    minimize.setAttribute('aria-expanded', String(!collapsed));
    setWindowButton(minimize, collapsed ? '最小化から復元' : '最小化');
    minimize.firstElementChild.className = collapsed ? 'glyph glyph-restore' : 'glyph minimize';
  }

  function setMaximized(maximized) {
    miniWindow.dataset.size = maximized ? 'maximized' : 'normal';
    setWindowButton(enlarge, maximized ? '最大化から復元' : '最大化');
    enlarge.firstElementChild.className = maximized ? 'glyph glyph-restore' : 'glyph maximize';
  }

  function restoreWindow() {
    miniWindow.hidden = false;
    reopen.hidden = true;
    setCollapsed(false);
    setMaximized(false);
  }

  minimize.addEventListener('click', () => {
    setCollapsed(!miniBody.hidden);
    announce(miniBody.hidden ? '見本窓を最小化' : '見本窓を復元');
  });
  enlarge.addEventListener('click', () => {
    const maximized = miniWindow.dataset.size === 'maximized';
    setCollapsed(false);
    setMaximized(!maximized);
    announce(maximized ? '見本窓を復元' : '見本窓を最大化');
  });
  byId('close-window').addEventListener('click', () => {
    miniWindow.hidden = true;
    reopen.hidden = false;
    reopen.focus();
    announce('見本窓を閉じました');
  });
  reopen.addEventListener('click', () => {
    restoreWindow();
    minimize.focus();
    announce('見本窓を開きました');
  });

  byId('reset-lab').addEventListener('click', () => {
    commandForm.reset();
    setGrid(true);
    mixedIndex = 2;
    updateMixedChoice();
    document.querySelector('input[name="orientation"][value="横"]').checked = true;
    loop.setAttribute('aria-pressed', 'false');
    closeMenu();
    itemKind = menuItems[0].textContent;
    scrollPosition.value = scrollPosition.defaultValue;
    updateScroll();
    restoreWindow();
    announce('操作見本を初期状態に戻しました');
  });
})();
