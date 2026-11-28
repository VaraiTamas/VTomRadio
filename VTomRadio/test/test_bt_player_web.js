const assert = require('assert');
const fs = require('fs');
const vm = require('vm');
const path = require('path');

class Element {
  constructor(classes = []) {
    this.classes = new Set(classes);
    this.classList = {
      contains: name => this.classes.has(name),
      add: name => this.classes.add(name),
      remove: name => this.classes.delete(name),
      toggle: (name, force) => {
        const enabled = force === undefined ? !this.classes.has(name) : force;
        if (enabled) this.classes.add(name);
        else this.classes.delete(name);
      }
    };
    this.dataset = {};
  }
  setAttribute(name, value) {
    this[name] = value;
    if (name === 'class') this.classes = new Set(value.split(' '));
  }
  getAttribute(name) { return this[name]; }
}

const ids = [
  'src-web', 'src-sd', 'src-dlna', 'src-bt', 'bitinfo', 'snuffle',
  'timelinesvg', 'soundsvg', 'toggleplaylist', 'editplaylist', 'volslider',
  'sdslider', 'playbutton', 'pleditorwrap', 'plsvg', 'editbacksvg',
  'searchradio', 'playlist', 'customfilter', 'filterlabel', 'volpbutton',
  'playerwrap', 'signal-label', 'rssi'
];
const elements = Object.fromEntries(ids.map(id => [id, new Element()]));
for (const id of ['editplaylist', 'searchradio', 'playlist', 'customfilter', 'filterlabel'])
  elements[id].classList.add('bt-radio-only');
for (const id of ['searchradio', 'customfilter', 'filterlabel', 'volpbutton'])
  elements[id].classList.add('modeweb');
elements.playerwrap.classList.add('classchange');
const document = {
  getElementById: id => elements[id] || null,
  querySelectorAll: selector => Object.values(elements).filter(el => el.classList.contains(selector.slice(1)))
};
const context = {
  document, HTMLElement: Element, URLSearchParams, console, btSupported: 0,
  window: { location: { hostname: 'radio', search: '', pathname: '/' }, addEventListener() {} },
  setTimeout() { return 1; }, clearTimeout() {}
};
vm.createContext(context);
vm.runInContext(fs.readFileSync(path.join(__dirname, '..', 'www_work', 'script.js'), 'utf8'), context);
context.initBluetoothSourceButton();
assert(elements['src-bt'].classList.contains('disabled'));
assert.strictEqual(elements['src-bt']['aria-disabled'], 'true');
context.btSupported = 1;
context.initBluetoothSourceButton();
assert(!elements['src-bt'].classList.contains('disabled'));
assert.strictEqual(elements['src-bt']['aria-disabled'], 'false');

const message = data => context.onMessage({data: JSON.stringify(data)});
const signalLabel = elements['signal-label'];
const signalValue = elements.rssi;
delete elements['signal-label'];
delete elements.rssi;
message({btSignalActive: true, payload: [{id: 'rssi', value: -44}, {id: 'btrssi', value: -69}]});
elements['signal-label'] = signalLabel;
elements.rssi = signalValue;
context.updatePlayerSignal();
assert.strictEqual(elements['signal-label'].textContent, 'BT-signal:');
assert.strictEqual(elements.rssi.textContent, '-69');
message({btSignalActive: false, payload: [{id: 'rssi', value: -45}, {id: 'btrssi', value: -127}]});
assert.strictEqual(elements['signal-label'].textContent, 'WiFi-signal:');
assert.strictEqual(elements.rssi.textContent, '-45');
message({btSignalActive: true, payload: [{id: 'rssi', value: -45}, {id: 'btrssi', value: -68}]});
assert.strictEqual(elements['signal-label'].textContent, 'BT-signal:');
assert.strictEqual(elements.rssi.textContent, '-68');
message({btSignalActive: false, payload: [{id: 'rssi', value: -45}, {id: 'btrssi', value: -127}]});
message({payload: [{id: 'rssi', value: -45}, {id: 'btrssi', value: -127}]});
assert.strictEqual(elements['signal-label'].textContent, 'WiFi-signal:');
assert.strictEqual(elements.rssi.textContent, '-45');
message({playermode: 'modebt'});
assert.strictEqual(elements['signal-label'].textContent, 'BT-signal:');
assert.strictEqual(elements.rssi.textContent, '-');
message({payload: [{id: 'rssi', value: -51}, {id: 'btrssi', value: -68}]});
assert.strictEqual(elements.rssi.textContent, '-68');
message({payload: [{id: 'rssi', value: -53}, {id: 'btrssi', value: 0}]});
assert.strictEqual(elements.rssi.textContent, '-');
message({payload: [{id: 'rssi', value: -53}, {id: 'btrssi', value: -127}]});
assert.strictEqual(elements.rssi.textContent, '-');
message({payload: [{id: 'rssi', value: -54}, {id: 'btrssi', value: -72}]});
assert.strictEqual(elements.rssi.textContent, '-72');
for (const id of ['playlist', 'customfilter', 'filterlabel', 'searchradio', 'editplaylist'])
  assert(elements[id].classList.contains('hidden'), id);
assert(!elements.volpbutton.classList.contains('hidden'));
assert(elements['src-bt'].classList.contains('active'));
message({payload: [{id: 'playerwrap', value: 'playing'}]});
assert(elements.playerwrap.classList.contains('playing'));
message({payload: [{id: 'playerwrap', value: 'stopped'}]});
assert(elements.playerwrap.classList.contains('stopped'));
message({playermode: 'modeweb'});
assert.strictEqual(elements['signal-label'].textContent, 'WiFi-signal:');
assert.strictEqual(elements.rssi.textContent, '-54');
for (const id of ['playlist', 'customfilter', 'filterlabel', 'searchradio', 'editplaylist'])
  assert(!elements[id].classList.contains('hidden'), id);
assert(elements['src-web'].classList.contains('active'));
message({playermode: 'modebt'});
assert.strictEqual(elements.rssi.textContent, '-');
message({playermode: 'modesd'});
assert(elements.customfilter.classList.contains('hidden'));
assert(!elements.playlist.classList.contains('hidden'));
assert(elements['src-sd'].classList.contains('active'));
message({playermode: 'modedlna'});
assert(!elements.playlist.classList.contains('hidden'));
assert(elements.searchradio.classList.contains('hidden'));
assert(elements['src-dlna'].classList.contains('active'));
console.log('Bluetooth player UI tests passed');
