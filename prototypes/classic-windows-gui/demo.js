"use strict";

const byId = (id) => document.getElementById(id);
const stage = byId("stage");
const demoWindow = byId("demo-window");
const form = byId("track-form");
const notesLayer = byId("note-layer");
const velocity = byId("velocity-bars");
const roll = byId("roll-scroll");
const range = byId("roll-range");
const ruler = byId("ruler");
const stepsPerBar = 8;
const barCount = 8;
const totalSteps = stepsPerBar * barCount;
const pitches = ["D5", "C♯5", "C5", "B4", "A♯4", "A4", "G♯4", "G4", "F♯4", "F4", "E4", "D♯4", "D4", "C♯4"];
const themeDescriptions = {
  "95": "Windows 95  /  単色のキャプション、常時凸のツールボタン",
  "98": "Windows 98  /  グラデーション対応、通常時は平坦なツールボタン",
  "2000": "Windows 2000  /  温かみのある灰色、Tahoma 系の UI 書体",
};

const trackNames = { lead: "Glass Keys", bass: "Low Current", drums: "Machine Room" };
const initialTracks = {
  lead: { name: trackNames.lead, channel: 1, monitor: "output", mute: false, loop: true, start: 1, end: 4 },
  bass: { name: trackNames.bass, channel: 2, monitor: "output", mute: false, loop: true, start: 1, end: 4 },
  drums: { name: trackNames.drums, channel: 10, monitor: "off", mute: false, loop: true, start: 1, end: 8 },
};

// Each entry gives an eighth-note step, a displayed pitch row, a duration and velocity.
const patterns = {
  lead: [
    [0, 10, 2, 89], [2, 7, 2, 75], [4, 5, 3, 91], [6, 9, 2, 65],
    [8, 10, 2, 83], [10, 7, 2, 71], [12, 2, 4, 110], [12, 5, 4, 92],
    [16, 3, 2, 88], [18, 5, 2, 70], [20, 7, 2, 83], [22, 5, 2, 94],
    [24, 2, 4, 94], [24, 9, 4, 79], [28, 3, 2, 73], [30, 7, 2, 92],
    [32, 10, 4, 80], [36, 7, 2, 73], [38, 3, 2, 92], [40, 2, 4, 105],
    [44, 5, 4, 89], [48, 8, 2, 80], [50, 7, 2, 75], [52, 5, 4, 84],
    [56, 3, 4, 99], [60, 9, 4, 70],
  ],
  bass: [
    [0, 12, 3, 111], [4, 12, 2, 85], [6, 9, 2, 85], [8, 10, 5, 101],
    [14, 10, 2, 78], [16, 12, 6, 108], [22, 9, 2, 89], [24, 10, 4, 105],
    [28, 7, 2, 102], [30, 9, 2, 90], [32, 12, 6, 108], [40, 10, 6, 101],
    [48, 9, 5, 89], [54, 10, 2, 82], [56, 12, 8, 114],
  ],
  drums: Array.from({ length: 8 }, (_, bar) => [
    [0, 12, 1, 120], [1, 4, 1, 57], [2, 9, 1, 95], [3, 4, 1, 67],
    [4, 12, 1, 109], [5, 4, 1, 57], [6, 9, 1, 92], [7, 4, 1, 75],
  ].map(([step, ...rest]) => [bar * stepsPerBar + step, ...rest])).flat(),
};

let tracks = structuredClone(initialTracks);
const drafts = new Map();
let trackId = "lead";
let selectedNote = 6;
let step = 0;
let playing = false;
let previousFrame = 0;
let animation = 0;

function announce(message) {
  byId("status").textContent = message;
}

function setPressed(action, pressed) {
  stage.querySelectorAll(`[data-action="${action}"][aria-pressed]`).forEach((button) => {
    button.setAttribute("aria-pressed", String(pressed));
  });
}

function themeChanged() {
  const theme = document.querySelector('input[name="theme"]:checked').value;
  const gradientButton = stage.querySelector('[data-action="gradient"]');
  stage.dataset.theme = theme;
  gradientButton.disabled = theme === "95";
  gradientButton.setAttribute("aria-pressed", String(theme !== "95" && !stage.classList.contains("solid-caption")));
  byId("theme-description").textContent = themeDescriptions[theme];
  document.dispatchEvent(new Event("classic-theme-change"));
}

function draftFromForm() {
  return {
    name: byId("track-name").value,
    channel: Number(byId("channel").value),
    monitor: form.elements.monitor.value,
    mute: byId("track-mute").checked,
    loop: byId("track-loop").checked,
    start: byId("loop-start").valueAsNumber,
    end: byId("loop-end").valueAsNumber,
  };
}

function showDraft() {
  const draft = drafts.get(trackId) ?? tracks[trackId];
  byId("track-name").value = draft.name;
  byId("channel").value = draft.channel;
  form.elements.monitor.value = draft.monitor;
  byId("track-mute").checked = draft.mute;
  byId("track-loop").checked = draft.loop;
  byId("loop-start").value = Number.isFinite(draft.start) ? draft.start : "";
  byId("loop-end").value = Number.isFinite(draft.end) ? draft.end : "";
  updateFormActions();
}

function updateFormActions() {
  const draft = draftFromForm();
  const dirty = Object.entries(draft).some(([key, value]) => value !== tracks[trackId][key]);
  if (dirty) {
    drafts.set(trackId, draft);
  } else {
    drafts.delete(trackId);
  }
  byId("apply").disabled = !dirty;
  byId("revert").disabled = !dirty;
}

function showTab(tabId, focus = false) {
  for (const tab of form.parentElement.querySelectorAll("[data-tab]")) {
    const selected = tab.dataset.tab === tabId;
    tab.setAttribute("aria-selected", String(selected));
    tab.tabIndex = selected ? 0 : -1;
    byId(tab.getAttribute("aria-controls")).hidden = !selected;
    if (selected && focus) tab.focus();
  }
}

function updateTrackLabels() {
  const track = tracks[trackId];
  document.querySelectorAll("[data-track] .tree-label").forEach((label) => {
    const button = label.closest("button");
    label.textContent = tracks[button.dataset.track].name;
    button.setAttribute("aria-pressed", String(button.dataset.track === trackId));
  });
  byId("editor-track").textContent = track.name;
  byId("status-track").textContent = `Ch. ${String(track.channel).padStart(2, "0")} · ${track.name}`;
  byId("notes").classList.toggle("muted", track.mute);
  setPressed("loop", track.loop);
  Array.from(ruler.children).forEach((button, index) => {
    const inLoop = track.loop && index + 1 >= track.start && index + 1 <= track.end;
    button.classList.toggle("in-loop", inLoop);
  });
}

function renderTrack() {
  byId("notes").dataset.track = trackId;
  notesLayer.replaceChildren();
  velocity.replaceChildren();
  patterns[trackId].forEach(([start, pitch, duration, strength], index) => {
    const note = document.createElement("button");
    note.className = "note";
    note.dataset.note = index;
    note.style.left = `${100 * start / totalSteps}%`;
    note.style.width = `calc(${100 * duration / totalSteps}% - 2px)`;
    note.style.top = `calc(${100 * pitch / pitches.length}% + 1px)`;
    note.title = describeNote(start, pitch, strength);
    note.setAttribute("aria-label", note.title);
    notesLayer.append(note);

    const bar = document.createElement("span");
    bar.className = "velocity-bar";
    bar.style.left = note.style.left;
    bar.style.height = `${100 * strength / 127}%`;
    velocity.append(bar);
  });
  selectNote(selectedNote);
  updateTrackLabels();
  showDraft();
}

function describeNote(start, pitch, strength) {
  return `${pitches[pitch]} · Bar ${Math.floor(start / stepsPerBar) + 1}, beat ${Math.floor(start % stepsPerBar / 2) + 1} · Velocity ${strength}`;
}

function selectNote(index) {
  selectedNote = index;
  Array.from(notesLayer.children).forEach((note, i) => {
    note.setAttribute("aria-pressed", String(i === index));
    note.tabIndex = i === Math.max(0, index) ? 0 : -1;
    velocity.children[i].classList.toggle("selected", i === index);
  });
}

function focusNote(index) {
  const note = notesLayer.children[index];
  selectNote(index);
  note.focus();
  announce(note.title);
}

function updatePosition() {
  const safeStep = Math.min(step, totalSteps - 0.001);
  byId("playhead").style.left = `${safeStep / totalSteps * 100}%`;
  const bar = String(Math.floor(safeStep / stepsPerBar) + 1).padStart(3, "0");
  const beat = String(Math.floor(safeStep % stepsPerBar / 2) + 1).padStart(2, "0");
  const text = `${bar} : ${beat}`;
  if (byId("position").textContent !== text) byId("position").textContent = text;
}

function followPosition() {
  const offset = (step / totalSteps) * roll.scrollWidth;
  if (offset < roll.scrollLeft || offset > roll.scrollLeft + roll.clientWidth - 8) {
    roll.scrollLeft = Math.floor(offset);
  }
}

function setPlaying(value) {
  playing = value;
  byId("play").setAttribute("aria-pressed", String(value));
  byId("play").firstElementChild.className = value ? "pause" : "play";
  byId("play-label").textContent = value ? "Pause" : "Play";
  cancelAnimationFrame(animation);
  previousFrame = 0;
  if (value) animation = requestAnimationFrame(tick);
}

function loopBounds() {
  const { loop, start, end } = tracks[trackId];
  return loop ? [(start - 1) * stepsPerBar, end * stepsPerBar] : [0, totalSteps];
}

function tick(now) {
  if (!playing) return;
  const tempo = Math.min(300, Math.max(30, Number(byId("tempo").value) || 120));
  if (previousFrame) step += (now - previousFrame) / 1000 * tempo / 30;
  previousFrame = now;
  const [start, end] = loopBounds();
  if (step >= end && !tracks[trackId].loop) {
    step = end;
    setPlaying(false);
    updatePosition();
    announce("End of sequence");
    return;
  }
  if (step >= end) step = start + (step - start) % (end - start);
  updatePosition();
  followPosition();
  animation = requestAnimationFrame(tick);
}

function syncScrollControl() {
  const overflow = Math.max(0, roll.scrollWidth - roll.clientWidth);
  range.disabled = overflow === 0;
  range.max = Math.max(1, overflow);
  range.value = roll.scrollLeft;
  range.style.setProperty("--thumb-width", `${Math.max(12, 100 * roll.clientWidth / Math.max(1, roll.scrollWidth))}%`);
  document.querySelectorAll("[data-scroll]").forEach((button) => {
    button.disabled = Number(button.dataset.scroll) < 0 ? roll.scrollLeft <= 0 : roll.scrollLeft >= overflow - 1;
  });
}

function setVelocityVisible(visible) {
  velocity.hidden = !visible;
  byId("velocity-label").hidden = !visible;
  roll.closest(".roll").classList.toggle("velocity-off", !visible);
  setPressed("velocity", visible);
}

function setInspectorVisible(visible) {
  const inspector = byId("inspector");
  if (!visible && inspector.contains(document.activeElement)) {
    stage.querySelector(".inspector-tool").focus();
  }
  inspector.hidden = !visible;
  setPressed("inspector", visible);
}

let openMenu = null;

function closeMenu(restoreFocus = false) {
  if (!openMenu) return;
  const trigger = openMenu;
  byId(trigger.getAttribute("aria-controls")).hidden = true;
  trigger.setAttribute("aria-expanded", "false");
  openMenu = null;
  if (restoreFocus) trigger.focus();
}

function toggleMenu(trigger) {
  const wasOpen = openMenu === trigger;
  closeMenu();
  if (wasOpen) return;
  const popup = byId(trigger.getAttribute("aria-controls"));
  openMenu = trigger;
  trigger.setAttribute("aria-expanded", "true");
  popup.hidden = false;
  popup.querySelector("button:not(:disabled)")?.focus();
}

function resetDemo() {
  setPlaying(false);
  tracks = structuredClone(initialTracks);
  drafts.clear();
  trackId = "lead";
  selectedNote = 6;
  step = 0;
  roll.scrollLeft = 0;
  byId("tempo").value = 120;
  stage.classList.remove("solid-caption", "inactive");
  demoWindow.classList.remove("expanded");
  byId("expand").setAttribute("aria-pressed", "false");
  setPressed("inactive", false);
  setVelocityVisible(true);
  setInspectorVisible(true);
  showTab("general");
  themeChanged();
  renderTrack();
  updatePosition();
  announce("Session reset");
}

const actions = {
  reset: resetDemo,
  inspector: () => setInspectorVisible(byId("inspector").hidden),
  velocity: () => setVelocityVisible(velocity.hidden),
  gradient: () => {
    stage.classList.toggle("solid-caption");
    themeChanged();
  },
  inactive: () => {
    setPressed("inactive", stage.classList.toggle("inactive"));
    themeChanged();
  },
  play: () => {
    if (!playing) {
      const [start, end] = loopBounds();
      if (step < start || step >= end) step = start;
      updatePosition();
      followPosition();
    }
    setPlaying(!playing);
    announce(playing ? "Playing · visual preview" : "Paused");
  },
  rewind: () => {
    step = loopBounds()[0];
    updatePosition();
    followPosition();
    announce("Returned to start");
  },
  stop: () => {
    setPlaying(false);
    actions.rewind();
    announce("Stopped");
  },
  loop: () => {
    const track = tracks[trackId];
    track.loop = !track.loop;
    const draft = drafts.get(trackId);
    if (draft) draft.loop = track.loop;
    updateTrackLabels();
    showDraft();
    announce(track.loop ? "Loop enabled" : "Loop disabled");
  },
};

document.querySelectorAll('input[name="theme"]').forEach((input) => input.addEventListener("change", themeChanged));
byId("ui-scale").addEventListener("change", (event) => stage.style.setProperty("--ui-scale", event.target.value));
byId("tempo").addEventListener("change", (event) => {
  const input = event.target;
  input.value = Math.min(300, Math.max(30, input.valueAsNumber || 120));
});

for (let bar = 0; bar < barCount; bar += 1) {
  const button = document.createElement("button");
  button.textContent = bar + 1;
  button.setAttribute("aria-label", `Go to bar ${bar + 1}`);
  button.addEventListener("click", () => {
    step = bar * stepsPerBar;
    updatePosition();
    announce(`Bar ${bar + 1}`);
  });
  ruler.append(button);
}
for (const pitch of pitches) {
  const key = document.createElement("div");
  key.className = pitch.includes("♯") ? "pitch-key black" : "pitch-key";
  if (pitch.startsWith("C") && !pitch.includes("♯")) key.textContent = pitch;
  byId("pitch-keys").append(key);
}
for (let channel = 1; channel <= 16; channel += 1) byId("channel").add(new Option(channel, channel));

stage.addEventListener("click", (event) => {
  const button = event.target.closest("button");
  if (!button) return;
  if (button.matches(".menu-trigger")) {
    toggleMenu(button);
    return;
  }
  if (button.dataset.action) {
    closeMenu(true);
    actions[button.dataset.action]();
  }
  if (button.dataset.track && button.dataset.track !== trackId) {
    trackId = button.dataset.track;
    selectedNote = -1;
    renderTrack();
    announce(`${tracks[trackId].name} selected`);
  }
  if (button.dataset.note) {
    const index = Number(button.dataset.note);
    selectNote(index);
    announce(button.title);
  }
  if (button.dataset.tab) showTab(button.dataset.tab);
  if (button.dataset.scroll) roll.scrollLeft += Number(button.dataset.scroll) * 64;
});

document.addEventListener("pointerdown", (event) => {
  if (openMenu && !openMenu.parentElement.contains(event.target)) closeMenu();
});
document.addEventListener("focusin", (event) => {
  if (openMenu && !openMenu.parentElement.contains(event.target)) closeMenu();
});
stage.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && openMenu) closeMenu(true);
  if (event.key === "F4" && !byId("window-body").hidden) {
    event.preventDefault();
    actions.inspector();
  }
  if (event.code === "Space" && !event.repeat && !event.target.closest("button, input, select, summary, a") && !byId("window-body").hidden) {
    event.preventDefault();
    actions.play();
  }
  if (event.altKey && !event.ctrlKey && !event.metaKey && !event.target.matches("input, select") && !byId("window-body").hidden) {
    const menu = { KeyS: "session-menu", KeyV: "view-menu", KeyT: "transport-menu" }[event.code];
    if (menu) {
      event.preventDefault();
      toggleMenu(stage.querySelector(`[aria-controls="${menu}"]`));
    }
  }
  if (event.target.matches("[data-note]") && ["ArrowLeft", "ArrowRight"].includes(event.key)) {
    event.preventDefault();
    const index = Number(event.target.dataset.note) + (event.key === "ArrowLeft" ? -1 : 1);
    focusNote(Math.max(0, Math.min(index, notesLayer.children.length - 1)));
  }
  if (event.target.matches("[data-tab]") && ["ArrowLeft", "ArrowRight", "Home", "End"].includes(event.key)) {
    event.preventDefault();
    const current = event.target.dataset.tab;
    const next = current === "general" ? "loop" : "general";
    showTab(event.key === "Home" ? "general" : event.key === "End" ? "loop" : next, true);
  }
  if (openMenu && ["ArrowUp", "ArrowDown"].includes(event.key)) {
    const items = Array.from(openMenu.parentElement.querySelectorAll(".menu-popup button:not(:disabled)"));
    const index = items.includes(event.target) ? items.indexOf(event.target) : (event.key === "ArrowUp" ? 0 : -1);
    const direction = event.key === "ArrowUp" ? -1 : 1;
    event.preventDefault();
    items[(index + direction + items.length) % items.length]?.focus();
  }
});

byId("collapse").addEventListener("click", () => {
  const body = byId("window-body");
  body.hidden = !body.hidden;
  byId("collapse").setAttribute("aria-expanded", String(!body.hidden));
});
byId("expand").addEventListener("click", () => {
  const expanded = demoWindow.classList.toggle("expanded");
  byId("expand").setAttribute("aria-pressed", String(expanded));
});
range.addEventListener("input", () => { roll.scrollLeft = range.valueAsNumber; });
roll.addEventListener("scroll", syncScrollControl);
new ResizeObserver(syncScrollControl).observe(roll);
const stageScroller = byId("stage-scroller");
const stageSizeObserver = new ResizeObserver(() => {
  byId("stage-hint").hidden = stageScroller.scrollWidth <= stageScroller.clientWidth;
});
stageSizeObserver.observe(stageScroller);
stageSizeObserver.observe(demoWindow);

form.addEventListener("input", updateFormActions);
form.noValidate = true;
form.addEventListener("submit", (event) => {
  event.preventDefault();
  const draft = draftFromForm();
  draft.name = draft.name.trim();
  if (!draft.name) {
    showTab("general");
    byId("track-name").focus();
    announce("Enter a track name");
    return;
  }
  const validBars = Number.isInteger(draft.start) && Number.isInteger(draft.end)
      && draft.start >= 1 && draft.end <= barCount && draft.start <= draft.end;
  if (!validBars) {
    showTab("loop");
    byId("loop-start").focus();
    announce("Enter an ordered loop range within bars 1–8");
    return;
  }
  tracks[trackId] = draft;
  drafts.delete(trackId);
  updateTrackLabels();
  showDraft();
  announce(`Applied to ${draft.name}`);
});
byId("revert").addEventListener("click", () => {
  drafts.delete(trackId);
  showDraft();
  announce("Pending changes reverted");
});

themeChanged();
renderTrack();
updatePosition();
