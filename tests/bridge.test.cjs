const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const tick = () => new Promise(resolve => setImmediate(resolve));

function load(fail = '') {
  const animation=[];
  const events = {}, files = new Map(), calls = [], barriers = [];
  const input = { files: [], click() { calls.push('picker'); } };
  const page = { import: input, progress: {}, boot: {}, canvas: { focus() { calls.push('focus'); } } };
  Object.assign(page, {entry:{showModal(){calls.push('editor');},close(){calls.push('closed');}},
    benchReport:{},entryValue:{focus(){},select(){}},entryLabel:{},entryError:{},entryCancel:{},entryForm:{}});
  const shared = {
    console, Blob, Uint8Array, Promise,URLSearchParams,location:{search:''},navigator:{userAgent:'test browser'},
    requestAnimationFrame(fn){animation.push(fn);}, setTimeout(fn) { fn(); },
    document: {
      hidden: false, getElementById(key) { return page[key]; },
      createElement() { return { click() { calls.push(this.download); } }; },
      addEventListener(name, fn) { events[name] = fn; }
    },
    window: { innerWidth: 701, innerHeight: 398, addEventListener(name, fn) { events[name] = fn; } },
    URL: { createObjectURL() { return 'blob:art'; }, revokeObjectURL() { calls.push('revoked'); } },
    IDBFS: {}, FS: {
      mkdirTree() {}, mount() { if (fail === 'mount') throw Error('private browsing'); },
      syncfs(read, finish) { if (read) finish(fail === 'read' ? Error('storage') : null); else barriers.push(finish); },
      writeFile(name, bytes) { files.set(name, bytes); }, readFile(name) { return files.get(name); },
      analyzePath(name) { return { exists: files.has(name) }; }, unlink(name) { files.delete(name); }
    },
    async fetch(name) { return { ok: fail !== 'network', status: 404,
      json: async () => ({ api: fail === 'api' ? 0 : 1, files: ['scripts/studio.lua','assets/paper.png'] }),
      arrayBuffer: async () => new Uint8Array([9]).buffer }; },
    addRunDependency(name) { calls.push('begin ' + name); }, removeRunDependency(name) { calls.push('end ' + name); }
  };
  const box = vm.createContext(shared);
  for (const name of ['shell.js','bridge.js']) {
    const file = path.resolve(__dirname,'../web',name);
    vm.runInContext(fs.readFileSync(file, 'utf8'),box,{filename:file});
  }
  const m = box.Module;
  for (const key of ['_lc_browser_resize','_lc_browser_visibility','_lc_browser_sync','ccall']) m[key] = (...args) => calls.push([key,...args]);
  return { m, events, files, calls, barriers, page, input, shared, animation };
}
test('loose files and persistence run before main; lifecycle and file transfers',async () => {
  const {m, events, files, calls, barriers, page, input, shared} = load();
  m.preRun[0](); await tick();
  assert.ok(files.has('/scripts/studio.lua') && calls.includes('end loose-studio'));
  m.studioReady(); assert.ok(page.boot.hidden); events.resize(); events.visibilitychange(); shared.document.hidden=true;events.visibilitychange();events.pagehide();events.pageshow();
  m.studioSync(); m.studioSync();assert.equal(barriers.length,1);barriers.shift()(null);barriers.shift()(Error('quota'));
  assert.ok(calls.some(c=>Array.isArray(c)&&c[0]==='_lc_browser_sync'&&c[1]===0));
  m.studioOpen(2);assert.equal(input.accept,'.lua');await input.onchange();
  input.files=[{arrayBuffer:async()=>new Uint8Array([1,2]).buffer}];await input.onchange();
  assert.ok(!files.has('/tmp/import')&&calls.some(c=>Array.isArray(c)&&c[0]==='ccall'));
  m.studioEdit(1,'Aspect','1');page.entryForm.onsubmit({preventDefault(){}});page.entryCancel.onclick();
  m.ccall=()=>0;m.studioEdit(-1,'Name','My ink');page.entryForm.onsubmit({preventDefault(){}});assert.ok(page.entryError.textContent);
  for(const kind of [0,1,3,4]){files.set('/tmp/export',new Uint8Array([1]));m.studioDownload(kind);}
  assert.ok(calls.includes('studio.png')&&calls.includes('liquid-color.lcw'));
});
test('failed storage preserves the working session; content errors are visible',async () => {
  for(const reason of ['network','api','mount','read']){
    const {m,calls,page}=load(reason);m.preRun[0]();await tick();
    if(reason==='network'||reason==='api')assert.match(page.progress.textContent,/could not open/);
    else {m.studioReady();assert.ok(calls.some(c=>Array.isArray(c)&&c[0]==='_lc_browser_sync'&&c[1]===0));}
  }
});

test('the isolated hardware benchmark reports both wet areas', () => {
  const {m,page,animation}=load();
  m.benchmark=true; m._lc_browser_benchmark=()=>1;
  let clock=0; m._lc_browser_metric=(index)=>index===1?clock:1024;
  m.studioReady();
  while(animation.length){clock+=16;animation.shift()(clock);}
  const result=JSON.parse(page.benchReport.textContent);
  assert.equal(result.cases.length,2);
  assert.equal(result.cases[0].p95_ms,16);
  assert.equal(result.cases[1].wet,'whole sheet');
});
