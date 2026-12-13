import { loadGeometry } from "./geometry.js";

const side = 20;
const dots = side * side;
const blue = "#1849c5";
const red = "#c0293d";
const gray = "#adb9c8";
const canvas = document.querySelector("#grid");
const ctx = canvas.getContext("2d");
const status = document.querySelector("#grid-status");
const rasterGuide = document.querySelector("#raster-guide");
const fitGuide = document.querySelector("#fit-guide");
const modeButtons = document.querySelectorAll("[data-mode]");

let mode = "raster";
let geometry;
let loadFailed = false;
const raster = { circle: null, result: null, pointer: null };
const fit = { selected: new Uint8Array(dots), shape: null, message: "", keyboardDot: null };

function gridLayout(size) {
  const margin = Math.min(23, size / 15);
  return { margin, spacing: (size - 2 * margin) / (side - 1) };
}

function eventPoint(event) {
  const rect = canvas.getBoundingClientRect();
  const { margin, spacing } = gridLayout(rect.width);
  return {
    x: (event.clientX - rect.left - margin) / spacing,
    y: (event.clientY - rect.top - margin) / spacing,
    spacing,
  };
}

function fillDot(x, y, radius, color) {
  ctx.fillStyle = color;
  ctx.beginPath();
  ctx.arc(x, y, radius, 0, Math.PI * 2);
  ctx.fill();
}

function strokeEllipse(x, y, a, b, angle, color, width) {
  ctx.strokeStyle = color;
  ctx.lineWidth = width;
  ctx.beginPath();
  ctx.ellipse(x, y, a, b, angle, 0, Math.PI * 2);
  ctx.stroke();
}

function draw() {
  const size = canvas.getBoundingClientRect().width;
  if (size < 1) return;

  const backing = Math.max(1, Math.round(size * window.devicePixelRatio));
  if (canvas.width !== backing || canvas.height !== backing) {
    canvas.width = backing;
    canvas.height = backing;
  }

  const scale = backing / size;
  ctx.setTransform(scale, 0, 0, scale, 0, 0);
  ctx.clearRect(0, 0, size, size);
  const { margin, spacing } = gridLayout(size);
  const pixel = value => margin + value * spacing;
  const dotRadius = Math.min(4.4, Math.max(1.6, spacing * 0.16));
  const selection = mode === "raster" ? raster.result?.points : fit.selected;

  for (let index = 0; index < dots; ++index) {
    fillDot(pixel(index % side), pixel(Math.floor(index / side)),
      dotRadius, selection?.[index] ? blue : gray);
  }

  const circle = mode === "raster" ? raster.circle : null;
  if (circle?.radius > 0) {
    const x = pixel(circle.x);
    const y = pixel(circle.y);
    const radius = circle.radius * spacing;
    strokeEllipse(x, y, radius, radius, 0, blue, 2.8);
    if (raster.result?.count) {
      for (const bound of [raster.result.inner, raster.result.outer]) {
        const r = bound * spacing;
        if (r > 0) strokeEllipse(x, y, r, r, 0, red, 1.15);
        else fillDot(x, y, 1.15, red);
      }
    }
  }

  if (mode === "fit" && fit.shape) {
    const [x, y, a, b, angle] = fit.shape;
    strokeEllipse(pixel(x), pixel(y), a * spacing, b * spacing, angle, blue, 2.8);
  }

  if (mode === "fit" && fit.keyboardDot !== null && document.activeElement === canvas) {
    const x = pixel(fit.keyboardDot % side);
    const y = pixel(Math.floor(fit.keyboardDot / side));
    strokeEllipse(x, y, dotRadius + 4, dotRadius + 4, 0, blue, 1.6);
  }
}

function countSelected() {
  return fit.selected.reduce((count, point) => count + point, 0);
}

function statusText() {
  if (loadFailed) return "The geometry could not load. Refresh the page to try again.";
  if (!geometry) return "Loading geometry…";
  if (mode === "fit") {
    const count = countSelected();
    return fit.message || `${count} ${count === 1 ? "point" : "points"} selected`;
  }
  if (raster.pointer !== null) return "Release to highlight the nearest points.";
  const count = raster.result?.count ?? 0;
  if (count) return `${count} ${count === 1 ? "point" : "points"} highlighted`;
  if (raster.circle?.radius > 0) return "The circle misses the grid.";
  return "Drag on the grid to draw a circle.";
}

function update() {
  const message = statusText();
  if (status.textContent !== message) status.textContent = message;
  draw();
}

function clearRaster() {
  const pointer = raster.pointer;
  raster.pointer = null;
  if (pointer !== null && canvas.hasPointerCapture(pointer)) canvas.releasePointerCapture(pointer);
  raster.circle = null;
  raster.result = null;
  update();
}

function clearFit() {
  fit.selected.fill(0);
  fit.shape = null;
  fit.message = "";
  fit.keyboardDot = null;
  update();
}

function setMode(nextMode) {
  if (mode === nextMode) return;
  if (raster.pointer !== null) clearRaster();
  mode = nextMode;
  const fitting = mode === "fit";
  rasterGuide.hidden = fitting;
  fitGuide.hidden = !fitting;
  canvas.setAttribute("aria-describedby", `grid-status ${fitting ? "fit-hint" : "raster-hint"}`);
  for (const button of modeButtons) {
    button.setAttribute("aria-pressed", String(button.dataset.mode === mode));
  }
  update();
}

function toggleDot(index) {
  fit.selected[index] ^= 1;
  fit.shape = null;
  fit.message = "";
  update();
}

function hitDot({ x, y, spacing }) {
  const column = Math.round(x);
  const row = Math.round(y);
  if (column < 0 || column >= side || row < 0 || row >= side
      || Math.hypot(x - column, y - row) > Math.min(0.4, 10 / spacing)) return null;
  return row * side + column;
}

function updateRadius(point) {
  raster.circle.radius = Math.hypot(point.x - raster.circle.x, point.y - raster.circle.y);
}

function generateFit(kind) {
  if (!geometry || mode !== "fit") return;
  const ellipse = kind === "ellipse";
  const result = geometry.fitCurve(fit.selected, ellipse);
  fit.shape = result.shape;
  switch (result.status) {
    case 0: {
      const count = countSelected();
      fit.message = `${ellipse ? "Ellipse" : "Circle"} fitted to ${count} points.`;
      break;
    }
    case 1:
      fit.message = ellipse ? "Select at least 5 points to fit an ellipse." : "Select at least 3 points to fit a circle.";
      break;
    case 2:
      fit.message = ellipse ? "Choose points that define a single ellipse." : "Select points from more than one line.";
      break;
    default:
      fit.message = "Try selecting points spread farther apart.";
  }
  update();
}

canvas.addEventListener("pointerdown", event => {
  if (!geometry || event.button !== 0 || !event.isPrimary) return;
  canvas.focus({ preventScroll: true });
  const point = eventPoint(event);
  if (mode === "fit") {
    fit.keyboardDot = null;
    const index = hitDot(point);
    if (index !== null) toggleDot(index);
    else draw();
    return;
  }
  raster.pointer = event.pointerId;
  raster.circle = { x: point.x, y: point.y, radius: 0 };
  raster.result = null;
  canvas.setPointerCapture(event.pointerId);
  update();
});

canvas.addEventListener("pointermove", event => {
  if (event.pointerId !== raster.pointer) return;
  updateRadius(eventPoint(event));
  draw();
});

canvas.addEventListener("pointerup", event => {
  if (event.pointerId !== raster.pointer) return;
  updateRadius(eventPoint(event));
  raster.pointer = null;
  raster.result = raster.circle.radius > 0 ? geometry.rasterize(raster.circle) : null;
  update();
});

for (const eventName of ["pointercancel", "lostpointercapture"]) {
  canvas.addEventListener(eventName, event => {
    if (event.pointerId === raster.pointer) clearRaster();
  });
}

const arrowMoves = new Map([
  ["ArrowLeft", [-1, 0]], ["ArrowRight", [1, 0]],
  ["ArrowUp", [0, -1]], ["ArrowDown", [0, 1]],
]);
canvas.addEventListener("keydown", event => {
  if (!geometry || mode !== "fit") return;
  const move = arrowMoves.get(event.key);
  if (!move && event.key !== " ") return;
  event.preventDefault();
  fit.keyboardDot ??= Math.floor(side / 2) * (side + 1);
  if (!move) {
    toggleDot(fit.keyboardDot);
    return;
  }
  const x = Math.min(side - 1, Math.max(0, fit.keyboardDot % side + move[0]));
  const y = Math.min(side - 1, Math.max(0, Math.floor(fit.keyboardDot / side) + move[1]));
  fit.keyboardDot = y * side + x;
  draw();
});
canvas.addEventListener("focus", draw);
canvas.addEventListener("blur", draw);

for (const button of modeButtons) {
  button.addEventListener("click", () => setMode(button.dataset.mode));
}
for (const button of document.querySelectorAll("[data-fit]")) {
  button.addEventListener("click", () => generateFit(button.dataset.fit));
}
document.querySelector("#clear-raster").addEventListener("click", clearRaster);
document.querySelector("#clear-fit").addEventListener("click", clearFit);

const dialog = document.querySelector("#demo-dialog");
const video = document.querySelector("#demo-video");
document.querySelector("#open-demo").addEventListener("click", () => {
  dialog.showModal();
  video.play().catch(() => {}); // Native playback controls are available if autoplay is blocked.
});
dialog.addEventListener("click", event => {
  if (event.target === dialog) dialog.close();
});
dialog.addEventListener("close", () => video.pause());

document.addEventListener("keydown", event => {
  if (!geometry || mode !== "fit" || dialog.open || event.altKey || event.ctrlKey || event.metaKey) return;
  switch (event.key.toLowerCase()) {
    case "g": generateFit("circle"); break;
    case "e": generateFit("ellipse"); break;
    case "c": clearFit(); break;
  }
});

new ResizeObserver(draw).observe(canvas);
update();
try {
  geometry = await loadGeometry(dots);
} catch (error) {
  console.error(error);
  loadFailed = true;
}
update();
