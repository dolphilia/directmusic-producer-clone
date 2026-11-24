"use strict";

const beatsPerBar = 4;
const barCount = 8;
const totalBeats = beatsPerBar * barCount;
const bpm = 108;
const secondsPerBeat = 60 / bpm;
const lowPitch = 48;
const highPitch = 79;
const pitchCount = highPitch - lowPitch + 1;
const startPadding = 12;
const pitchClasses = ["C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"];
const cues = { 0: "Intro", 2: "Theme", 4: "Lift", 6: "Return" };
const parts = [
  { name: "Glass Keys", channel: 1, symbol: "♪", fill: "#5fdfca", border: "#a0f2e3", tint: "#dff7f1", ink: "#17685b", wave: "triangle", gain: 0.14 },
  { name: "Warm Pad", channel: 2, symbol: "≋", fill: "#b79bef", border: "#d4c1fb", tint: "#f0e9ff", ink: "#674da3", wave: "sine", gain: 0.065 },
  { name: "Round Bass", channel: 3, symbol: "◆", fill: "#78aaf8", border: "#a7c9ff", tint: "#e8f1ff", ink: "#335eab", wave: "triangle", gain: 0.16 },
];

const byId = id => document.getElementById(id);
const app = document.querySelector(".app");
const stage = byId("stage");
const scene = byId("scene");
const noteLayer = byId("notes");
const roll = stage.closest(".roll");
const keyboard = roll.querySelector(".keyboard");
const measureButtons = [];
const overviewButtons = [];
const keys = new Map();
const visibleNotes = new Map();
let nextNoteId = 1;

function makeNote(part, start, pitch, length, velocity = 84) {
  return { id: nextNoteId++, part, start, pitch, length, velocity };
}

function demoNotes() {
  const melody = [
    [[0, 62, .75], [1, 65, .5], [1.5, 69, .5], [2, 72, 1.25], [3.5, 69, .5]],
    [[0, 64, .75], [1, 72, 1], [2.25, 71, .5], [2.75, 67, .5], [3.5, 64, .5]],
    [[0, 65, .75], [.75, 69, .5], [1.5, 72, .5], [2, 77, 1], [3.25, 76, .5]],
    [[0, 74, .75], [1, 71, .75], [2, 67, .5], [2.5, 71, .5], [3, 74, .75]],
    [[0, 76, 1], [1.25, 77, .5], [2, 76, .5], [2.5, 72, .5], [3, 69, .75]],
    [[0, 72, 1], [1.5, 69, .5], [2, 65, .75], [3, 64, .75]],
    [[0, 67, .75], [1, 71, .5], [1.5, 74, .5], [2.25, 77, 1], [3.5, 76, .5]],
    [[0, 74, .75], [1, 72, .5], [1.5, 69, .5], [2, 62, 1.75]],
  ];
  const chords = [
    [53, 57, 60], [52, 55, 59], [53, 57, 60], [55, 59, 62],
    [53, 57, 62], [53, 57, 60], [55, 59, 62], [53, 57, 62],
  ];
  const bass = [50, 52, 53, 55, 50, 53, 55, 50];
  return melody.flatMap((phrase, bar) => {
    const start = bar * beatsPerBar;
    return [
      ...phrase.map(([time, pitch, length], index) => makeNote(0, start + time, pitch, length, index === 1 ? 88 : 80)),
      ...chords[bar].map(pitch => makeNote(1, start + .25, pitch, 2.75, 65)),
      makeNote(2, start, bass[bar], 1.25, 78),
      makeNote(2, start + 1.5, bass[bar] + 12, .75, 70),
      makeNote(2, start + 3, bass[bar] + 7, .65, 73),
    ];
  });
}

const notes = demoNotes();
const state = {
  part: 0,
  selected: notes.find(note => note.part === 0 && note.start === 5),
  draw: false,
  overlay: true,
  playing: false,
  loop: true,
  audio: true,
  follow: true,
  cursor: 0,
  viewStart: 0,
  visibleBeats: 16,
  snap: .25,
  topDown: false,
};

let pixelsPerBeat = 0;
let stageHeight = 0;
let drag = null;
let frameId = 0;
let previousFrame = 0;
let audioContext;
const voices = new Set();
let lastPosition = "";
let lastBar = -1;

function clamp(value, min, max) {
  return Math.min(max, Math.max(min, value));
}

function labelPitch(pitch) {
  return pitchClasses[pitch % 12] + (Math.floor(pitch / 12) - 1);
}

function positionAt(time) {
  const beat = clamp(time, 0, totalBeats - .0001);
  const bar = Math.floor(beat / beatsPerBar);
  const inBar = beat % beatsPerBar;
  const beatLabel = Math.floor(inBar) + 1;
  const subdivision = Math.floor((inBar % 1) * 4) + 1;
  return { bar, label: String(bar + 1).padStart(2, "0"), beatLabel, subdivision };
}

function shortPosition(time) {
  const { label, beatLabel, subdivision } = positionAt(time);
  return `${label}.${beatLabel}.${subdivision}`;
}

function stylePart(element, part) {
  element.style.setProperty("--symbol-bg", part.tint);
  element.style.setProperty("--symbol-ink", part.ink);
  element.style.setProperty("--note-fill", part.fill);
  element.style.setProperty("--note-border", part.border);
}

function buildParts() {
  parts.forEach((part, index) => {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "part-button";
    button.dataset.part = index;
    button.innerHTML = `
      <span class="part-symbol" aria-hidden="true">${part.symbol}</span>
      <span><strong>${part.name}</strong><small>PChannel ${part.channel}</small></span>
    `;
    stylePart(button, part);
    button.addEventListener("click", () => {
      if (state.part === index) return;
      cancelDrag();
      state.part = index;
      state.selected = null;
      renderParts();
      renderNotes();
      renderKeys();
    });
    byId("parts").append(button);
  });
}

function renderParts() {
  const part = parts[state.part];
  const activePart = byId("active-part");
  activePart.textContent = `PCh ${part.channel}`;
  activePart.title = part.name;
  stylePart(activePart, part);
  for (const button of byId("parts").children) {
    button.setAttribute("aria-pressed", Number(button.dataset.part) === state.part);
  }
}

function buildTimeline() {
  for (let bar = 0; bar < barCount; bar++) {
    const measure = document.createElement("div");
    measure.className = bar % 2 ? "measure alt" : "measure";
    measure.style.setProperty("--time-offset", `${bar / barCount * 100}%`);
    measure.style.height = `${100 / barCount}%`;
    const axis = document.createElement("div");
    axis.className = "measure-axis";
    const button = document.createElement("button");
    button.type = "button";
    button.className = "measure-button";
    const cue = cues[bar] || "";
    button.innerHTML = `${String(bar + 1).padStart(2, "0")}${cue ? `<span class="cue">${cue}</span>` : ""}`;
    button.setAttribute("aria-label", `第${bar + 1}小節${cue ? " " + cue : ""}`);
    button.addEventListener("click", () => seek(bar * beatsPerBar));
    measureButtons.push(button);
    axis.append(button);
    measure.append(axis);
    byId("measures").append(measure);

    const overviewButton = document.createElement("button");
    overviewButton.type = "button";
    overviewButton.textContent = String(bar + 1).padStart(2, "0");
    overviewButton.setAttribute("aria-label", `第${bar + 1}小節へ移動`);
    overviewButton.addEventListener("click", () => seek(bar * beatsPerBar, true));
    overviewButtons.push(overviewButton);
  }

  roll.style.setProperty("--pitch-count", pitchCount);
  for (let pitch = lowPitch; pitch <= highPitch; pitch++) {
    const black = pitchClasses[pitch % 12].includes("♯");
    const octave = pitch % 12 === 0;
    const column = document.createElement("div");
    column.className = "pitch-column";
    column.classList.toggle("black", black);
    column.classList.toggle("octave", octave);
    byId("pitch-grid").append(column);

    const key = document.createElement("button");
    key.type = "button";
    key.className = "key";
    key.classList.toggle("black", black);
    key.classList.toggle("octave", octave);
    key.setAttribute("aria-label", `${labelPitch(pitch)} を試聴`);
    key.title = labelPitch(pitch);
    if (octave) key.textContent = labelPitch(pitch);
    key.addEventListener("click", () => preview(pitch));
    byId("keys").append(key);
    keys.set(pitch, key);
  }
}

function positionNote(element, note) {
  element.style.left = `${(note.pitch - lowPitch + .13) / pitchCount * 100}%`;
  element.style.width = `${.74 / pitchCount * 100}%`;
  element.style.setProperty("--time-offset", `calc(${note.start / totalBeats * 100}% + 1px)`);
  element.style.height = `calc(${note.length / totalBeats * 100}% - 2px)`;
}

function labelNote(element, note) {
  const label = `${labelPitch(note.pitch)} · ${shortPosition(note.start)}`;
  element.setAttribute("aria-label", label);
  element.title = label;
}

function renderNotes() {
  visibleNotes.clear();
  const layer = document.createDocumentFragment();
  const ordered = [...notes].sort((first, second) => Number(first.part === state.part) - Number(second.part === state.part));
  for (const note of ordered) {
    const editable = note.part === state.part;
    if (!editable && !state.overlay) continue;
    const element = document.createElement(editable ? "button" : "div");
    element.className = editable ? "note" : "note ghost";
    stylePart(element, parts[note.part]);
    positionNote(element, note);
    if (editable) {
      element.type = "button";
      element.dataset.note = note.id;
      labelNote(element, note);
      visibleNotes.set(note, element);
      element.addEventListener("click", () => {
        state.selected = note;
        renderSelection();
        preview(note.pitch, note.velocity);
      });
    } else {
      element.setAttribute("aria-hidden", "true");
    }
    layer.append(element);
  }
  noteLayer.replaceChildren(layer);
  renderOverviewNotes();
  renderSelection();
  adjustTabOrder();
}

function renderSelection() {
  const note = state.selected;
  for (const [entry, element] of visibleNotes) element.setAttribute("aria-pressed", entry === note);
  byId("note-details").hidden = !note;
  byId("empty-selection").hidden = Boolean(note);
  if (!note) return;
  byId("note-pitch").textContent = labelPitch(note.pitch);
  byId("note-midi").textContent = `MIDI ${note.pitch}`;
  byId("note-start").textContent = shortPosition(note.start);
  byId("note-length").textContent = `${Number(note.length.toFixed(2))} 拍`;
  byId("velocity").value = note.velocity;
  byId("velocity-value").textContent = note.velocity;
}

function renderOverviewNotes() {
  const layer = document.createDocumentFragment();
  for (const note of notes) {
    const mark = document.createElement("i");
    mark.className = "overview-note";
    mark.style.setProperty("--time-offset", `${note.start / totalBeats * 100}%`);
    mark.style.height = `${note.length / totalBeats * 100}%`;
    mark.style.left = `${note.part * 33 + (note.pitch % 7)}%`;
    mark.style.backgroundColor = parts[note.part].fill;
    layer.append(mark);
  }
  byId("overview-notes").replaceChildren(layer);
}

function getY(beat) {
  const fromStart = startPadding + (beat - state.viewStart) * pixelsPerBeat;
  return state.topDown ? fromStart : stageHeight - fromStart;
}

function adjustTabOrder() {
  if (!pixelsPerBeat) return;
  measureButtons.forEach((button, bar) => {
    const y = getY(bar * beatsPerBar);
    const fromStart = state.topDown ? y : stageHeight - y;
    button.tabIndex = fromStart > -20 && fromStart < stageHeight ? 0 : -1;
  });
  for (const [note, element] of visibleNotes) {
    const start = getY(note.start);
    const end = getY(note.start + note.length);
    element.tabIndex = Math.min(start, end) < stageHeight && Math.max(start, end) > 0 ? 0 : -1;
  }
}

function renderViewport() {
  const offset = startPadding - state.viewStart * pixelsPerBeat;
  scene.style.transform = `translateY(${state.topDown ? offset : -offset}px)`;
  byId("overview-window").style.setProperty("--time-offset", `${state.viewStart / totalBeats * 100}%`);
  const extent = Math.min(state.visibleBeats, totalBeats - state.viewStart);
  byId("overview-window").style.height = `${extent / totalBeats * 100}%`;
  const first = positionAt(state.viewStart).bar + 1;
  const last = positionAt(state.viewStart + extent - .0001).bar + 1;
  byId("visible-bars").textContent = first === last ? `第${first}小節を表示` : `第${first}–${last}小節を表示`;
  adjustTabOrder();
}

function renderPosition() {
  const y = getY(state.cursor);
  const head = byId("playhead");
  head.hidden = y < 0 || y > stageHeight;
  head.style.transform = `translateY(${y}px)`;
  byId("overview-cursor").style.setProperty("--time-offset", `${state.cursor / totalBeats * 100}%`);

  const { bar, label, beatLabel, subdivision } = positionAt(state.cursor);
  const position = `${label}.${beatLabel}.${subdivision}`;
  if (position !== lastPosition) {
    byId("position").innerHTML = `${label}<span>.</span>${beatLabel}<span>.</span>${subdivision}`;
    byId("playhead-position").textContent = `${label}.${beatLabel}`;
    lastPosition = position;
  }
  if (bar !== lastBar) {
    if (lastBar >= 0) {
      measureButtons[lastBar].removeAttribute("aria-current");
      overviewButtons[lastBar].removeAttribute("aria-current");
    }
    measureButtons[bar].setAttribute("aria-current", "true");
    overviewButtons[bar].setAttribute("aria-current", "true");
    lastBar = bar;
  }
}

const previewedPitches = new Map();

function renderKeys() {
  const touched = new Set(previewedPitches.keys());
  if (state.playing) {
    for (const note of notes) {
      if (note.part === state.part && note.start <= state.cursor && state.cursor < note.start + note.length)
        touched.add(note.pitch);
    }
  }
  for (const [pitch, key] of keys) key.classList.toggle("sounding", touched.has(pitch));
}

function openAudio() {
  if (!state.audio) return;
  const Audio = window.AudioContext || window.webkitAudioContext;
  if (!Audio) return;
  audioContext ||= new Audio();
  if (audioContext.state === "suspended") audioContext.resume().catch(() => {});
}

function playTone(part, pitch, duration, velocity) {
  if (!state.audio || !audioContext) return;
  const start = audioContext.currentTime + .008;
  const end = start + duration;
  const oscillator = audioContext.createOscillator();
  const envelope = audioContext.createGain();
  const peak = part.gain * velocity / 127;
  oscillator.type = part.wave;
  oscillator.frequency.value = 440 * 2 ** ((pitch - 69) / 12);
  envelope.gain.setValueAtTime(.0001, start);
  envelope.gain.exponentialRampToValueAtTime(peak, start + Math.min(.023, duration / 2));
  envelope.gain.exponentialRampToValueAtTime(Math.max(.0002, peak * .56), end);
  envelope.gain.exponentialRampToValueAtTime(.0001, end + .06);
  oscillator.connect(envelope).connect(audioContext.destination);
  voices.add(oscillator);
  oscillator.onended = () => {
    voices.delete(oscillator);
    oscillator.disconnect();
    envelope.disconnect();
  };
  oscillator.start(start);
  oscillator.stop(end + .075);
}

function quiet() {
  for (const voice of voices) voice.stop();
  voices.clear();
}

function preview(pitch, velocity = 84) {
  openAudio();
  playTone(parts[state.part], pitch, .24, velocity);
  clearTimeout(previewedPitches.get(pitch));
  previewedPitches.set(pitch, setTimeout(() => {
    previewedPitches.delete(pitch);
    renderKeys();
  }, 250));
  renderKeys();
}

function playCrossings(from, at) {
  for (const note of notes) {
    if (note.start <= from || note.start > at) continue;
    const remaining = note.start + note.length - at;
    if (remaining > .02) playTone(parts[note.part], note.pitch, remaining * secondsPerBeat, note.velocity);
  }
}

function followCursor() {
  if (!state.follow || state.visibleBeats === totalBeats) return;
  // Keep the playhead near the keyboard after the initial lead-in.
  const next = Math.max(0, state.cursor - state.visibleBeats / 8);
  if (next !== state.viewStart) {
    state.viewStart = next;
    renderViewport();
  }
}

function renderTransport() {
  const play = byId("play");
  play.setAttribute("aria-label", state.playing ? "一時停止" : "再生");
  play.firstElementChild.classList.toggle("is-playing", state.playing);
}

function pause() {
  state.playing = false;
  cancelAnimationFrame(frameId);
  quiet();
  renderTransport();
  renderKeys();
}

function frame(now) {
  const previous = state.cursor;
  const next = previous + Math.max(0, now - previousFrame) / (secondsPerBeat * 1000);
  previousFrame = now;
  if (next >= totalBeats) {
    if (!state.loop) {
      state.cursor = totalBeats;
      followCursor();
      renderPosition();
      pause();
      return;
    }
    state.cursor = next % totalBeats;
    playCrossings(-Infinity, state.cursor);
  } else {
    state.cursor = next;
    playCrossings(previous, state.cursor);
  }
  followCursor();
  renderPosition();
  renderKeys();
  frameId = requestAnimationFrame(frame);
}

function togglePlay() {
  if (state.playing) {
    pause();
    return;
  }
  if (state.cursor === totalBeats) seek(0, true);
  openAudio();
  state.playing = true;
  previousFrame = performance.now();
  playCrossings(-Infinity, state.cursor);
  followCursor();
  renderPosition();
  renderTransport();
  renderKeys();
  frameId = requestAnimationFrame(frame);
}

function seek(beat, scroll = false) {
  state.cursor = beat;
  if (state.playing) {
    quiet();
    previousFrame = performance.now();
    playCrossings(-Infinity, beat);
  }
  if (scroll || getY(beat) < 0 || getY(beat) > stageHeight) {
    state.viewStart = clamp(beat, 0, totalBeats - state.visibleBeats);
    renderViewport();
  }
  if (state.playing) followCursor();
  renderPosition();
  renderKeys();
}

function moveViewport(start) {
  if (state.playing && state.follow) toggle("follow", false);
  state.viewStart = clamp(start, 0, totalBeats - state.visibleBeats);
  renderViewport();
  renderPosition();
}

function resize() {
  stageHeight = stage.clientHeight;
  pixelsPerBeat = Math.max(1, stageHeight - startPadding) / state.visibleBeats;
  scene.style.height = `${totalBeats * pixelsPerBeat}px`;
  scene.style.setProperty("--beat-size", `${pixelsPerBeat}px`);
  renderViewport();
  renderPosition();
}

function timeAndPitch(event) {
  const rect = noteLayer.getBoundingClientRect();
  const fromStart = state.topDown ? event.clientY - rect.top : rect.bottom - event.clientY;
  return {
    time: fromStart / pixelsPerBeat,
    pitch: lowPitch + Math.floor((event.clientX - rect.left) / rect.width * pitchCount),
  };
}

function snapTime(beat) {
  return Math.round(beat / state.snap) * state.snap;
}

function insertAt(event) {
  if (!noteLayer.contains(event.target) || event.target.closest(".note")) return;
  const cell = timeAndPitch(event);
  if (cell.time < 0 || cell.time >= totalBeats) return;
  const start = Math.min(Math.floor((cell.time + .0001) / state.snap) * state.snap, totalBeats - state.snap);
  const length = Math.min(.5, totalBeats - start);
  const note = makeNote(state.part, start, clamp(cell.pitch, lowPitch, highPitch), length);
  notes.push(note);
  state.selected = note;
  renderNotes();
  preview(note.pitch, note.velocity);
}

function deleteSelected() {
  if (!state.selected) return;
  cancelDrag();
  const note = state.selected;
  notes.splice(notes.indexOf(note), 1);
  state.selected = null;
  renderNotes();
}

function cancelDrag() {
  if (!drag) return;
  const { element, note, pointer } = drag;
  drag = null;
  positionNote(element, note);
  element.classList.remove("dragging");
  if (element.hasPointerCapture(pointer)) element.releasePointerCapture(pointer);
}

function setMode(draw) {
  state.draw = draw;
  stage.classList.toggle("drawing", draw);
  byId("draw").setAttribute("aria-pressed", draw);
  byId("select").setAttribute("aria-pressed", !draw);
  byId("edit-help").textContent = draw ? "クリックで入力 · ノートをドラッグで移動" : "ドラッグで移動 · ダブルクリックで入力";
}

function toggle(name, on = !state[name]) {
  state[name] = on;
  byId(name).setAttribute("aria-pressed", on);
}

function renderDirection() {
  cancelDrag();
  state.topDown = location.hash === "#view-top-down";
  app.dataset.direction = state.topDown ? "down" : "up";
  byId("time-arrow").textContent = state.topDown ? "↓" : "↑";
  byId("bottom-up").setAttribute("aria-pressed", !state.topDown);
  byId("top-down").setAttribute("aria-pressed", state.topDown);
  if (state.topDown) stage.before(keyboard);
  else stage.after(keyboard);
  const order = state.topDown ? overviewButtons : [...overviewButtons].reverse();
  byId("overview-bars").replaceChildren(...order);
  resize();
}

byId("bottom-up").addEventListener("click", () => { location.hash = ""; });
byId("top-down").addEventListener("click", () => { location.hash = "view-top-down"; });
window.addEventListener("hashchange", renderDirection);

byId("start").addEventListener("click", () => seek(0, true));
byId("play").addEventListener("click", togglePlay);
byId("stop").addEventListener("click", () => {
  pause();
  seek(0, true);
});
byId("loop").addEventListener("click", () => toggle("loop"));
byId("audio").addEventListener("click", () => {
  toggle("audio");
  if (state.audio) openAudio();
  else quiet();
});
byId("follow").addEventListener("click", () => {
  toggle("follow");
  if (state.playing) followCursor();
  renderPosition();
});
byId("select").addEventListener("click", () => setMode(false));
byId("draw").addEventListener("click", () => setMode(true));
byId("snap").addEventListener("change", event => { state.snap = Number(event.target.value); });
byId("zoom").addEventListener("change", event => {
  state.visibleBeats = Number(event.target.value);
  if (state.cursor < state.viewStart || state.cursor >= state.viewStart + state.visibleBeats)
    state.viewStart = state.cursor - state.visibleBeats / 4;
  state.viewStart = clamp(state.viewStart, 0, totalBeats - state.visibleBeats);
  if (state.playing) followCursor();
  resize();
});
byId("overlay").addEventListener("change", event => {
  cancelDrag();
  state.overlay = event.target.checked;
  renderNotes();
});
byId("velocity").addEventListener("input", event => {
  if (!state.selected) return;
  state.selected.velocity = Number(event.target.value);
  byId("velocity-value").textContent = state.selected.velocity;
});
byId("velocity").addEventListener("change", () => {
  if (state.selected) preview(state.selected.pitch, state.selected.velocity);
});
byId("delete").addEventListener("click", deleteSelected);
stage.addEventListener("wheel", event => {
  event.preventDefault();
  if (state.visibleBeats === totalBeats || !event.deltaY) return;
  const delta = event.deltaMode ? event.deltaY / 2 : event.deltaY / pixelsPerBeat;
  moveViewport(state.viewStart + (state.topDown ? delta : -delta));
}, { passive: false });

stage.addEventListener("dblclick", event => {
  if (!state.draw) insertAt(event);
});
stage.addEventListener("click", event => {
  if (state.draw) insertAt(event);
});

stage.addEventListener("pointerdown", event => {
  if (event.button !== 0 || drag) return;
  const element = event.target.closest("button.note");
  if (!element) {
    if (!state.draw && noteLayer.contains(event.target)) {
      state.selected = null;
      renderSelection();
    }
    return;
  }
  const note = notes.find(entry => entry.id === Number(element.dataset.note));
  state.selected = note;
  renderSelection();
  const origin = timeAndPitch(event);
  drag = {
    pointer: event.pointerId, element, note, origin,
    x: event.clientX, y: event.clientY, candidate: null,
  };
  element.setPointerCapture(event.pointerId);
});

stage.addEventListener("pointermove", event => {
  if (!drag || drag.pointer !== event.pointerId) return;
  const distance = Math.hypot(event.clientX - drag.x, event.clientY - drag.y);
  if (!drag.candidate && distance < 4) return;
  const cell = timeAndPitch(event);
  const { note, origin } = drag;
  drag.candidate = {
    start: clamp(snapTime(note.start + cell.time - origin.time), 0, totalBeats - note.length),
    pitch: clamp(note.pitch + cell.pitch - origin.pitch, lowPitch, highPitch),
    length: note.length,
  };
  drag.element.classList.add("dragging");
  positionNote(drag.element, drag.candidate);
});

stage.addEventListener("pointerup", event => {
  if (!drag || drag.pointer !== event.pointerId) return;
  const { element, note, candidate } = drag;
  cancelDrag();
  if (!candidate) return;
  Object.assign(note, candidate);
  positionNote(element, note);
  labelNote(element, note);
  renderSelection();
  renderOverviewNotes();
  adjustTabOrder();
});
stage.addEventListener("pointercancel", cancelDrag);
stage.addEventListener("lostpointercapture", cancelDrag);

document.addEventListener("keydown", event => {
  if (event.key === "Escape") {
    cancelDrag();
    return;
  }
  if (event.target.closest("input, select, textarea") || event.metaKey || event.ctrlKey || event.altKey) return;
  if (event.code === "Space" && !event.target.matches("button:focus-visible")) {
    event.preventDefault();
    if (!event.repeat) togglePlay();
  } else if (event.key === "Backspace" || event.key === "Delete") {
    event.preventDefault();
    deleteSelected();
  }
});

buildParts();
buildTimeline();
renderParts();
renderNotes();
renderDirection();
new ResizeObserver(resize).observe(stage);
