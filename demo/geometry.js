export async function loadGeometry(pointCount) {
  const response = await fetch(new URL("./geometry.wasm", import.meta.url));
  if (!response.ok) throw new Error(`Geometry download failed (HTTP ${response.status})`);

  // The WASI C runtime links these stdio functions. The browser has no file descriptors.
  const badFileDescriptor = () => 8;
  const { instance } = await WebAssembly.instantiate(await response.arrayBuffer(), {
    wasi_snapshot_preview1: {
      fd_close: badFileDescriptor,
      fd_seek: badFileDescriptor,
      fd_write: badFileDescriptor,
    },
  });
  const engine = instance.exports;
  engine._initialize();

  // Get a fresh view for each call because the C++ fitter can grow linear memory.
  const selection = () => new Uint8Array(engine.memory.buffer, engine.grid_buffer(), pointCount);
  const shape = () => new Float64Array(engine.memory.buffer, engine.shape_buffer(), 5);

  return {
    rasterize({ x, y, radius }) {
      const count = engine.rasterize_grid(x, y, radius);
      const [inner, outer] = shape();
      return { count, inner, outer, points: selection().slice() };
    },
    fitCurve(selected, ellipse) {
      selection().set(selected);
      const status = engine.fit_grid(ellipse ? 1 : 0);
      return { status, shape: status === 0 ? shape().slice() : null };
    },
  };
}
