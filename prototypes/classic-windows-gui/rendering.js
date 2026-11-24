"use strict";

const comparisonScale = byId("comparison-scale");
const comparisonMode = byId("comparison-mode");
const sharpCanvas = byId("sharp");
const referenceCanvas = byId("reference");

function readClassicPalette() {
  const styles = getComputedStyle(stage);
  const read = (name) => styles.getPropertyValue(`--${name}`).trim();
  const inactive = stage.classList.contains("inactive");
  const from = read(inactive ? "inactive" : "active");
  const solid = stage.classList.contains("solid-caption");
  return {
    face: read("face"),
    surface: read("surface"),
    light: read("light"),
    mid: read("mid"),
    shadow: read("shadow"),
    dark: read("dark"),
    from,
    to: solid ? from : read(inactive ? "inactive-end" : "active-end"),
    captionText: inactive ? "#151515" : "#fff",
    font: read("classic-font"),
  };
}

function drawSample(canvas, size, dpr, snapped, palette) {
  const { width, height } = size;
  canvas.width = Math.max(1, Math.round(width * dpr));
  canvas.height = Math.max(1, Math.round(height * dpr));
  const ctx = canvas.getContext("2d");
  const sx = canvas.width / width;
  const sy = canvas.height / height;
  ctx.setTransform(sx, 0, 0, sy, 0, 0);
  const aligned = (edge, scale) => snapped ? Math.round(edge * scale) / scale : edge;

  function rect(x, y, w, h, paint) {
    const left = aligned(x, sx);
    const top = aligned(y, sy);
    ctx.fillStyle = paint;
    ctx.fillRect(left, top, aligned(x + w, sx) - left, aligned(y + h, sy) - top);
  }

  function frame(x, y, w, h, pressed = false) {
    const outer = pressed ? [palette.shadow, palette.light] : [palette.light, palette.dark];
    const inner = pressed ? [palette.dark, palette.mid] : [palette.mid, palette.shadow];
    for (const [index, [topLeft, bottomRight]] of [outer, inner].entries()) {
      const left = x + index;
      const top = y + index;
      const right = x + w - index;
      const bottom = y + h - index;
      rect(left, top, right - left, 1, topLeft);
      rect(left, top + 1, 1, bottom - top - 1, topLeft);
      rect(right - 1, top + 1, 1, bottom - top - 1, bottomRight);
      rect(left + 1, bottom - 1, right - left - 1, 1, bottomRight);
    }
  }

  function label(message, x, y, color = "#141414", bold = false) {
    ctx.fillStyle = color;
    ctx.font = `${bold ? "bold " : ""}11px ${palette.font}`;
    ctx.textBaseline = "alphabetic";
    ctx.fillText(message, x, y);
  }

  const panelWidth = Math.min(296, width - 12);
  const panelX = Math.floor((width - panelWidth) / 2);
  const panelY = 13;
  rect(0, 0, width, height, "#e1e6dc");
  rect(panelX, panelY, panelWidth, 86, palette.face);
  frame(panelX, panelY, panelWidth, 86);
  const caption = ctx.createLinearGradient(panelX + 4, 0, panelX + panelWidth - 4, 0);
  caption.addColorStop(0, palette.from);
  caption.addColorStop(0.91, palette.to);
  rect(panelX + 4, panelY + 4, panelWidth - 8, 19, caption);
  label("Track settings", panelX + 8, panelY + 17, palette.captionText, true);

  const buttonX = panelX + 10;
  const buttonY = panelY + 35;
  rect(buttonX, buttonY, 62, 23, palette.dark);
  rect(buttonX + 1, buttonY + 1, 60, 21, palette.face);
  frame(buttonX + 1, buttonY + 1, 60, 21);
  label("Apply", buttonX + 17, buttonY + 15);

  const checkX = buttonX + 75;
  const middle = buttonY + 5;
  rect(checkX, middle, 13, 13, palette.surface);
  frame(checkX, middle, 13, 13, true);
  for (const [dx, dy, length] of [[3, 6, 2], [4, 7, 2], [5, 8, 2], [6, 7, 2], [7, 6, 2], [8, 5, 2], [9, 4, 2]]) {
    rect(checkX + dx, middle + dy, 1, length, "#141414");
  }
  label("Loop", checkX + 17, buttonY + 15);
  const fieldX = checkX + 58;
  const fieldWidth = Math.min(86, panelX + panelWidth - 8 - fieldX);
  if (fieldWidth >= 36) {
    rect(fieldX, buttonY + 1, fieldWidth, 21, palette.surface);
    frame(fieldX, buttonY + 1, fieldWidth, 21, true);
    label("120", fieldX + 6, buttonY + 15);
  }
  label("MIDI channel  01", buttonX, buttonY + 39);

  return { x: buttonX, y: buttonY + 1 };
}

function canvasContentSize(canvas) {
  const style = getComputedStyle(canvas);
  return {
    width: canvas.clientWidth - parseFloat(style.paddingLeft) - parseFloat(style.paddingRight),
    height: canvas.clientHeight - parseFloat(style.paddingTop) - parseFloat(style.paddingBottom),
  };
}

function magnify(canvas, target, region, logicalSize) {
  const sx = canvas.width / logicalSize.width;
  const sy = canvas.height / logicalSize.height;
  const left = Math.floor((region.x - 2) * sx);
  const top = Math.floor((region.y - 2) * sy);
  const width = Math.round(32 * sx);
  const height = Math.round(16 * sy);
  target.width = width * 6;
  target.height = height * 6;
  const ctx = target.getContext("2d");
  ctx.imageSmoothingEnabled = false;
  ctx.drawImage(canvas, left, top, width, height, 0, 0, target.width, target.height);
  // Delineate sampled backing pixels, including adjacent pixels of the same colour.
  ctx.fillStyle = "rgb(30 47 37 / 13%)";
  for (let x = 6; x < target.width; x += 6) ctx.fillRect(x, 0, 1, target.height);
  for (let y = 6; y < target.height; y += 6) ctx.fillRect(0, y, target.width, 1);
}

function renderComparison() {
  const sharpSize = canvasContentSize(sharpCanvas);
  const referenceSize = canvasContentSize(referenceCanvas);
  if (!sharpSize.width || !referenceSize.width) return;
  const hostDpr = window.devicePixelRatio || 1;
  const dpr = comparisonScale.value === "auto" ? hostDpr : Number(comparisonScale.value);
  const palette = readClassicPalette();

  const sharpRegion = drawSample(sharpCanvas, sharpSize, dpr, true, palette);
  magnify(sharpCanvas, byId("sharp-detail"), sharpRegion, sharpSize);
  byId("sharp-size").textContent = `${sharpSize.width} × ${sharpSize.height} CSS px\n${sharpCanvas.width} × ${sharpCanvas.height} backing px`;

  let referenceRegion;
  if (comparisonMode.value === "bitmap") {
    const bitmap = document.createElement("canvas");
    referenceRegion = drawSample(bitmap, referenceSize, 1, true, palette);
    referenceCanvas.width = Math.round(referenceSize.width * dpr);
    referenceCanvas.height = Math.round(referenceSize.height * dpr);
    const ctx = referenceCanvas.getContext("2d");
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(bitmap, 0, 0, referenceCanvas.width, referenceCanvas.height);
    byId("compare-heading").textContent = "1× ビットマップ拡大";
    byId("compare-description").textContent = "1× で描いた同じ部品を、最近傍補間で指定 DPR まで拡大する。";
    byId("reference-size").textContent = `${bitmap.width} × ${bitmap.height} 元の px\n${referenceCanvas.width} × ${referenceCanvas.height} backing px`;
  } else {
    referenceRegion = drawSample(referenceCanvas, referenceSize, dpr, false, palette);
    byId("compare-heading").textContent = "整列なしで再描画";
    byId("compare-description").textContent = "共通の解像度で描き、ベベルの端点は論理座標のままにする。";
    byId("reference-size").textContent = `${referenceSize.width} × ${referenceSize.height} CSS px\n${referenceCanvas.width} × ${referenceCanvas.height} backing px`;
  }
  magnify(referenceCanvas, byId("reference-detail"), referenceRegion, referenceSize);
  const format = (value) => Number(value.toFixed(3));
  byId("render-note").textContent = `端末 DPR ${format(hostDpr)}× ／ 描画先 DPR ${format(dpr)}×。拡大図のマス目は描画先の 1 ピクセルです。`;
  if (hostDpr !== dpr) byId("render-note").textContent += " 画面上の見本には端末側の再サンプリングが加わります。";
}

let scheduled = 0;
function scheduleComparison() {
  if (scheduled) return;
  scheduled = requestAnimationFrame(() => {
    scheduled = 0;
    renderComparison();
  });
}

function observeDisplayScale() {
  const dprQuery = matchMedia(`(resolution: ${window.devicePixelRatio}dppx)`);
  dprQuery.addEventListener("change", () => {
    scheduleComparison();
    observeDisplayScale();
  }, { once: true });
}

const comparisonObserver = new ResizeObserver(scheduleComparison);
comparisonObserver.observe(sharpCanvas);
comparisonObserver.observe(referenceCanvas);
comparisonScale.addEventListener("change", scheduleComparison);
comparisonMode.addEventListener("change", scheduleComparison);
document.addEventListener("classic-theme-change", scheduleComparison);
window.addEventListener("resize", scheduleComparison);
window.addEventListener("focus", scheduleComparison);
observeDisplayScale();
document.fonts.ready.then(scheduleComparison);
