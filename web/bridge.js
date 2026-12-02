/* Emscripten calls these hooks with its live, project-relative virtual filesystem. */
Module['preRun'] = Module['preRun'] || [];
Module['preRun'].push(function () {
  addRunDependency('loose-studio');
  const get = async (path) => {
    const response = await fetch(path);
    if (!response.ok) throw new Error(path + ' (' + response.status + ')');
    return response;
  };
  (async () => {
    const manifest = await (await get('content.json')).json();
    if (manifest.api !== 1) throw new Error('Unsupported content manifest');
    await Promise.all(manifest.files.map(async (path) => {
      const bytes = new Uint8Array(await (await get(path)).arrayBuffer());
      FS.mkdirTree('/' + path.substring(0, path.lastIndexOf('/')));
      FS.writeFile('/' + path, bytes);
    }));
    FS.mkdirTree('/user');
    try {
      FS.mount(IDBFS, {}, '/user');
      await new Promise((resolve, reject) => FS.syncfs(true, (error) => error ? reject(error) : resolve()));
    } catch (error) {
      Module['storageError'] = String(error);
    }
    removeRunDependency('loose-studio');
  })().catch((error) => Module['onAbort'](error.message));
});
let flushing = false, dirty = false;
Module['studioSync'] = function () {
  dirty = true;
  if (flushing) return;
  const flush = () => {
    dirty = false; flushing = true;
    FS.syncfs(false, (error) => {
      flushing = false;
      Module['_lc_browser_sync'](error || Module['storageError'] ? 0 : 1);
      if (dirty) flush();
    });
  };
  flush();
};
Module['studioReady'] = function () {
  document.getElementById('boot').hidden = true;
  Module['canvas'].focus();
  if (Module['benchmark']) requestAnimationFrame(Module['studioBench']);
  if (Module['storageError']) Module['_lc_browser_sync'](0);
  window.addEventListener('resize', () => Module['_lc_browser_resize'](window.innerWidth, window.innerHeight));
  document.addEventListener('visibilitychange', () => Module['_lc_browser_visibility'](document.hidden ? 1 : 0));
  window.addEventListener('pagehide', () => Module['_lc_browser_visibility'](1));
  window.addEventListener('pageshow', () => Module['_lc_browser_visibility'](0));
};
Module['studioOpen'] = function (kind) {
  const input = document.getElementById('import');
  input.value = '';
  input.accept = ['.lcw', '.lcpreset', '.lua'][kind];
  input.onchange = async () => {
    if (!input.files.length) return;
    try {
      const bytes = new Uint8Array(await input.files[0].arrayBuffer());
      FS.writeFile('/tmp/import', bytes);
      Module['ccall']('lc_browser_file', 'number', ['number', 'string'], [kind, '/tmp/import']);
    } finally { if (FS.analyzePath('/tmp/import').exists) FS.unlink('/tmp/import'); }
  };
  input.click();
};
Module['studioDownload'] = function (kind) {
  const names = ['liquid-color.lcw','artist.lcpreset','','artwork.png','studio.png'];
  const url = URL.createObjectURL(new Blob([FS.readFile('/tmp/export')], {type:kind >= 3 ? 'image/png' : 'application/octet-stream'}));
  const link = document.createElement('a');
  link.href = url; link.download = names[kind]; link.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
  FS.unlink('/tmp/export');
};

Module['studioEdit'] = function (param, label, value) {
  const elem = (id) => document.getElementById(id);
  const dialog = elem('entry'), input = elem('entryValue');
  elem('entryLabel').textContent = label;
  elem('entryError').textContent = '';
  input.inputMode = param < 0 ? 'text' : 'decimal';
  input.value = value;
  elem('entryCancel').onclick = () => dialog.close();
  elem('entryForm').onsubmit = (event) => {
    event.preventDefault();
    if (Module['ccall']('lc_browser_edit','number',['number','string'],[param,input.value])) dialog.close();
    else elem('entryError').textContent = 'Enter a value within the displayed range.';
  };
  dialog.showModal(); input.focus(); input.select();
};

Module['studioBench'] = function () {
  const cases = [];
  let scene = 0, frame = 0, previous = 0, firstTick = 0, intervals = [];
  const step = (stamp) => {
    if (frame === 5) firstTick = Module['_lc_browser_metric'](1);
    if (frame > 5) intervals.push(stamp - previous);
    previous = stamp;
    Module['_lc_browser_benchmark'](scene, frame);
    if (++frame <= 105) { requestAnimationFrame(step); return; }
    intervals.sort((a,b) => a-b);
    cases.push({ wet: scene ? 'whole sheet' : '10%', p50_ms: intervals[49], p95_ms: intervals[94],
      p99_ms: intervals[98], simulation_ticks: Module['_lc_browser_metric'](1)-firstTick,
      wasm_heap_bytes: Module['_lc_browser_metric'](18) });
    if (++scene < 2) { frame=0; intervals=[]; requestAnimationFrame(step); return; }
    Module['_lc_browser_benchmark'](-1,0);
    const result = { browser: navigator.userAgent, watercolor: Module.washBenchmark, acrylic: Module.acrylicBenchmark, oil: Module.oilBenchmark, output:Module['_lc_browser_metric'](17),
      viewport:[window.innerWidth,window.innerHeight], cases };
    const report = document.getElementById('benchReport');
    report.textContent=JSON.stringify(result,null,2); report.hidden=false;
    document.getElementById('progress').textContent='Frame-time benchmark complete';
    document.getElementById('boot').hidden=false;
  };
  requestAnimationFrame(step);
};
