const assert = require('assert/strict');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

class Element {
  constructor() {
    this.children = [];
    this.value = '';
    this.dataset = {};
    this.classes = new Set();
    this.classList = {
      add: name => this.classes.add(name),
      toggle: (name, on) => on ? this.classes.add(name) : this.classes.delete(name)
    };
  }
  addEventListener() {}
  appendChild(child) { this.children.push(child); }
  set innerHTML(html) { this.children = []; this.html = html; }
}

const elements = {};
const el = id => elements[id] || (elements[id] = new Element());
const context = {
  document: { getElementById: el, createElement: () => new Element(), addEventListener() {} },
  window: { addEventListener() {}, fetch() { throw Error('Unexpected request'); } },
  location: { host: 'radio' }, AbortController, setTimeout
};
el('srvRoot').maxLength = 47;
const html = fs.readFileSync(path.join(__dirname, '..', 'www_work', 'dlna.html'), 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
vm.runInNewContext(script.split('/* ---------- INIT ---------- */')[0], context);

async function test() {
  const entries = [
    { type: 'container', id: '004', title: 'Albums' },
    { type: 'container', id: '4$1', title: 'Artists' },
    { type: 'item', id: '7', title: 'Intro.mp3' }
  ];
  context.tryLoadExistingDlnaPlaylist = async () => false;
  context.waitDlnaJobDone = async () => ({ ok: true, msg: 'init ok' });
  context.fetch = async () => ({ ok: true, json: async () => ({ items: entries }) });
  await context.loadCategories();
  const [albums, artists, track] = el('catList').children;
  assert.deepEqual([albums, artists, track].map(row => row.textContent), ['📁 Albums', '📁 Artists', 'Intro.mp3']);
  assert.deepEqual(albums.children.map(badge => badge.textContent), ['ID: 004']);
  assert.equal(artists.children.length + track.children.length, 0);

  const browsed = [];
  context.loadMoreDlnaItems = async () => { browsed.push(context.navCurrent().id); };
  context.resetItemFilter = () => {};
  const click = row => row.onclick({ stopPropagation() {} });
  await click(albums);
  assert.equal(el('catInput').value, '📁 Albums');
  assert.equal(el('setRootBtn').classes.has('hidden'), false);
  for (const row of [artists, track]) {
    await click(row);
    assert.equal(el('setRootBtn').classes.has('hidden'), true);
    el('setRootBtn').onclick();
    assert.equal(el('srvRoot').value, '');
  }
  assert.deepEqual(browsed, ['004', '4$1', '7']);

  el('srvRoot').value = '4.1';
  context.fetch = () => assert.fail('A decimal ID must not be submitted');
  await context.saveAndConnect();
  assert.match(el('srvMsg').html, /digits only/);
}

test().catch(error => { console.error(error); process.exitCode = 1; });
