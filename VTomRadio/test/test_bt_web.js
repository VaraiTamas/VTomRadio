const assert = require('assert');
const fs = require('fs');
const vm = require('vm');
const path = require('path');

class Element {
  constructor() {
    this.children = [];
    this.listeners = {};
    this.value = '';
    this.textContent = '';
    this.disabled = false;
    this.dataset = {};
    this.style = {};
    this.classList = {
      classes: new Set(['hidden']),
      toggle(name, force) {
        if (force) this.classes.add(name);
        else this.classes.delete(name);
      },
      contains(name) { return this.classes.has(name); }
    };
  }
  get firstElementChild() { return this.children[0]; }
  addEventListener(name, fn) { this.listeners[name] = fn; }
  append(...children) { children.forEach(child => this.appendChild(child)); }
  appendChild(child) { child.parent = this; this.children.push(child); }
  remove() { this.parent.children = this.parent.children.filter(child => child !== this); }
  replaceChildren() { this.children = []; }
  setAttribute(name, value) { this[name] = value; }
  removeAttribute(name) { delete this[name]; }
  showModal() { this.open = true; }
  close() { this.open = false; }
}

const ids = [
  'group_bt', 'bt-input-settings', 'bt-output-settings', 'bt-role', 'bt-alias', 'bt-route', 'bt-feedback', 'bt-paired',
  'bt-devices', 'bt-devices-empty', 'bt-discovered', 'bt-discovered-empty',
  'bt-device-dialog', 'bt-dialog-name', 'bt-dialog-address', 'bt-dialog-forget', 'bt-dialog-close',
  'bt-output-refresh', 'bt-role-apply', 'bt-alias-apply', 'bt-discoverable', 'bt-discoverable-status',
  'bt-input-refresh',
  'bt-route-apply', 'bt-scan', 'bt-scan-stop'
  , 'bt-autoconn', 'bt-autoconn-status', 'bt-devices-busy'
  , 'bt-trim', 'bt-trim-value', 'bt-trim-reset', 'bt-trim-feedback'
];
const elements = Object.fromEntries(ids.map(id => [id, new Element()]));
elements['bt-trim'].value = '0';
elements['bt-trim'].min = '-20';
elements['bt-trim'].max = '6';
elements['bt-discoverable'].disabled = true;
const document = {
  activeElement: null,
  getElementById: id => elements[id],
  createElement: () => new Element(),
  createElementNS: () => new Element()
};
const context = {
  document, HTMLElement: Element, URLSearchParams, console,
  window: { location: { hostname: 'radio', search: '', pathname: '/settings.html' },
    addEventListener() {} },
  setTimeout() { return 1; }
};
vm.createContext(context);
vm.runInContext(fs.readFileSync(path.join(__dirname, '..', 'www_work', 'script.js'), 'utf8'), context);
function reconnect() {
  context.loaded = true;
  context.onOpen();
  assert.strictEqual(context.wsQueue.shift(), 'getbtinput=1');
  assert.strictEqual(context.wsQueue.shift(), 'getbtoutput=1');
}
context.initBluetoothSettings();
assert.strictEqual(elements['bt-trim'].disabled, true);
assert.strictEqual(elements['bt-role-apply'].disabled, true);
assert.strictEqual(elements['bt-route-apply'].disabled, true);
assert.strictEqual(elements['bt-discoverable'].disabled, true);
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
context.bluetoothMessage({btinput: {role: 'sink/input', inputActive: true, alias: 'Radio', discoverable: 1, volume: 12}});
assert.strictEqual(elements['bt-role'].value, '0');
assert.strictEqual(elements['bt-role-apply'].disabled, true);
elements['bt-role'].value = '1';
elements['bt-role'].listeners.change();
assert.strictEqual(elements['bt-role-apply'].disabled, false);
context.bluetoothMessage({btinput: {role: 'sink/input', inputActive: true, alias: 'Radio', discoverable: 1, volume: 12}});
assert.strictEqual(elements['bt-role'].value, '1');
elements['bt-role'].value = '0';
elements['bt-role'].listeners.change();
assert.strictEqual(elements['bt-role-apply'].disabled, true);
assert.strictEqual(elements['bt-alias'].value, 'Radio');
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
elements['bt-alias'].value = 'New Radio';
elements['bt-alias'].listeners.input();
assert.strictEqual(elements['bt-alias-apply'].disabled, false);
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'Radio'}});
assert.strictEqual(elements['bt-alias'].value, 'New Radio');
elements['bt-alias'].value = 'Radio';
elements['bt-alias'].listeners.input();
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
elements['bt-alias'].value = 'New Radio';
elements['bt-alias'].listeners.input();
elements['bt-alias-apply'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btalias=New Radio');
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'Radio'}});
assert.strictEqual(elements['bt-alias'].value, 'New Radio');
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'Radio', error: true, message: 'Name rejected'}});
assert.strictEqual(elements['bt-alias-apply'].disabled, false);
elements['bt-alias-apply'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btalias=New Radio');
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'New Radio', pending: true}});
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
elements['bt-alias'].value = 'Another name';
elements['bt-alias'].listeners.input();
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'New Radio', pending: false}});
assert.strictEqual(elements['bt-alias'].value, 'Another name');
assert.strictEqual(elements['bt-alias-apply'].disabled, false);
elements['bt-alias'].value = 'New Radio';
elements['bt-alias'].listeners.input();
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
elements['bt-alias'].value = '  Trimmed  ';
elements['bt-alias'].listeners.input();
elements['bt-alias-apply'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btalias=  Trimmed  ');
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'Trimmed'}});
assert.strictEqual(elements['bt-alias'].value, 'Trimmed');
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
elements['bt-alias'].value = 'Requested';
elements['bt-alias'].listeners.input();
elements['bt-alias-apply'].listeners.click();
elements['bt-alias'].value = 'Later edit';
elements['bt-alias'].listeners.input();
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'Requested'}});
assert.strictEqual(elements['bt-alias'].value, 'Later edit');
assert.strictEqual(elements['bt-alias-apply'].disabled, false);
assert.strictEqual(context.wsQueue.pop(), 'btalias=Requested');
elements['bt-alias-apply'].listeners.click();
context.window.location.pathname = '/bt.html';
context.onClose();
assert.strictEqual(elements['bt-alias-apply'].disabled, true);
assert.strictEqual(context.wsQueue.length, 0);
reconnect();
context.window.location.pathname = '/settings.html';
context.bluetoothMessage({btinput: {role: 'sink/input', alias: 'Requested', discoverable: 1}});
assert.strictEqual(elements['bt-alias'].value, 'Later edit');
assert.strictEqual(elements['bt-alias-apply'].disabled, false);
assert.strictEqual(elements['bt-discoverable']['aria-checked'], 'true');
assert.strictEqual(elements['bt-discoverable-status'].textContent, '');
assert.strictEqual(elements['bt-discoverable'].disabled, false);
elements['bt-discoverable'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btpair=0');
assert.strictEqual(elements['bt-discoverable'].disabled, true);
elements['bt-discoverable'].listeners.click();
assert.strictEqual(context.wsQueue.length, 0);
context.bluetoothMessage({btinput: {role: 'sink/input', discoverable: 1, controlPending: true}});
assert.strictEqual(elements['bt-discoverable']['aria-checked'], 'true');
assert.strictEqual(elements['bt-discoverable'].disabled, true);
context.bluetoothMessage({btinput: {role: 'sink/input', discoverable: 0, controlPending: false}});
assert.strictEqual(elements['bt-discoverable']['aria-checked'], 'false');
assert.strictEqual(elements['bt-discoverable-status'].textContent, '');
assert.strictEqual(elements['bt-discoverable'].disabled, false);
elements['bt-discoverable'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btpair=1');
context.bluetoothMessage({btinput: {role: 'sink/input', discoverable: 0, controlPending: false,
  error: true, message: 'Bluetooth module is busy; try again shortly.'}});
assert.strictEqual(elements['bt-discoverable']['aria-checked'], 'false');
assert.strictEqual(elements['bt-discoverable'].disabled, false);
assert.strictEqual(elements['bt-feedback'].textContent, 'Bluetooth module is busy; try again shortly.');
elements['bt-discoverable'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btpair=1');
context.bluetoothMessage({btinput: {role: 'sink/input', discoverable: 1, controlPending: false}});
assert.strictEqual(elements['bt-discoverable']['aria-checked'], 'true');
assert.strictEqual(elements['bt-discoverable'].disabled, false);
context.window.location.pathname = '/bt.html';
context.onClose();
assert.strictEqual(elements['bt-discoverable-status'].textContent, '(unknown)');
assert.strictEqual(elements['bt-discoverable'].disabled, true);
reconnect();
context.window.location.pathname = '/settings.html';
context.bluetoothMessage({btinput: {role: 'sink/input', discoverable: -1}});
assert.strictEqual(elements['bt-discoverable-status'].textContent, '(unknown)');
assert.strictEqual(elements['bt-discoverable'].disabled, true);
assert(!elements['bt-input-settings'].classList.contains('hidden'));
assert(elements['bt-output-settings'].classList.contains('hidden'));
context.bluetoothMessage({btoutput: {role: 'sink/input', route: 1, rolePending: true}});
assert.strictEqual(elements['bt-route'].value, '1');
context.bluetoothMessage({btinput: {role: 'source/output', controlPending: false}});
context.bluetoothMessage({btoutput: {role: 'source/output', inputActive: false,
  route: 1, ready: true, btEnabled: 1, a2dp: 0, address: ''}});
assert.strictEqual(elements['bt-route-apply'].disabled, true);
assert(elements['bt-devices-busy'].classList.contains('hidden'));
context.bluetoothMessage({btoutput: {role: 'source/output', route: 0, ready: false, routePending: true, btEnabled: 0}});
assert(!elements['bt-devices-busy'].classList.contains('hidden'));
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true, btEnabled: 1, a2dp: 0, address: ''}});
assert(elements['bt-devices-busy'].classList.contains('hidden'));
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, autoConnect: 1}});
assert.strictEqual(elements['bt-autoconn']['aria-checked'], 'true');
assert(elements['bt-autoconn'].classList.classes.has('checked'));
assert.strictEqual(elements['bt-autoconn-status'].textContent, '');
assert.strictEqual(elements['bt-autoconn'].disabled, false);
elements['bt-autoconn'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btautoconn=0');
assert.strictEqual(elements['bt-autoconn'].disabled, true);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, autoConnect: 0}});
assert.strictEqual(elements['bt-autoconn']['aria-checked'], 'false');
assert(!elements['bt-autoconn'].classList.classes.has('checked'));
assert.strictEqual(elements['bt-autoconn'].disabled, false);
elements['bt-autoconn'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btautoconn=1');
context.bluetoothMessage({btscan: {event: 'error', message: 'Bluetooth module is busy; try again shortly.'}});
assert.strictEqual(elements['bt-autoconn'].disabled, false);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 2, autoConnect: 3}});
assert.strictEqual(elements['bt-autoconn']['aria-checked'], 'false');
assert.strictEqual(elements['bt-autoconn'].disabled, true);
assert.strictEqual(elements['bt-autoconn-status'].textContent, '(off in Local DAC only mode)');
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, autoConnect: 3}});
assert.strictEqual(elements['bt-autoconn']['aria-checked'], 'true');
assert.strictEqual(elements['bt-autoconn'].disabled, false);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, autoConnect: 3, a2dp: 5}});
assert.strictEqual(elements['bt-autoconn']['aria-checked'], 'true');
assert.strictEqual(elements['bt-autoconn'].disabled, true);
assert.strictEqual(elements['bt-autoconn-status'].textContent, '(disconnect the speaker to change)');
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, autoConnect: 3, a2dp: 1}});
assert.strictEqual(elements['bt-autoconn'].disabled, false);
assert.strictEqual(elements['bt-autoconn-status'].textContent, '');
elements['bt-route'].value = '2';
elements['bt-route'].listeners.change();
assert.strictEqual(elements['bt-route-apply'].disabled, false);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1}});
assert.strictEqual(elements['bt-route'].value, '2');
elements['bt-route'].value = '1';
elements['bt-route'].listeners.change();
assert.strictEqual(elements['bt-route-apply'].disabled, true);
elements['bt-route'].value = '2';
elements['bt-route'].listeners.change();
elements['bt-route-apply'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btsourcelocal=2');
assert.strictEqual(elements['bt-route-apply'].disabled, true);
elements['bt-route'].value = '0';
elements['bt-route'].listeners.change();
context.bluetoothMessage({btoutput: {role: 'source/output', route: 2, routePending: true}});
assert.strictEqual(elements['bt-route'].value, '0');
assert.strictEqual(elements['bt-route-apply'].disabled, true);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 2, routePending: false}});
assert.strictEqual(elements['bt-route-apply'].disabled, false);
elements['bt-route-apply'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btsourcelocal=0');
context.bluetoothMessage({btscan: {event: 'error', message: 'Output route rejected'}});
assert.strictEqual(elements['bt-route-apply'].disabled, false);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 0}});
assert.strictEqual(elements['bt-route-apply'].disabled, true);
context.bluetoothMessage({btoutput: {role: 'source/output', inputActive: false,
  route: 1, ready: true, btEnabled: 1, a2dp: 0, address: ''}});
assert.strictEqual(elements['bt-route'].value, '1');
assert.strictEqual(elements['bt-route-apply'].disabled, true);
assert(elements['bt-input-settings'].classList.contains('hidden'));
assert(!elements['bt-output-settings'].classList.contains('hidden'));
context.bluetoothMessage({btpaired: {event: 'device', address: 'AABBCC112233', name: 'Speaker', profile: 64}});
let row = elements['bt-devices'].children[0];
const status = row => row.children[0].children[1].children[1].children.map(child => child.textContent).join('');
const name = row => row.children[0].children[1].children[0].children[0].textContent;
const codec = row => row.children[0].children[1].children[0].children[1];
const stateLabel = row => row.children[0].children[1].children[1].children[0];
assert.strictEqual(status(row), 'Paired');
assert(codec(row).classList.contains('hidden'));
assert(!stateLabel(row).classList.contains('bt-device-connected'));
assert(row.children[0].children[0].innerHTML.includes('M4 13'));
const inputRow = elements['bt-paired'].children[0];
context.bluetoothMessage({btpaired: {event: 'clear'}});
context.bluetoothMessage({btpaired: {event: 'device', address: 'AABBCC112233',
  name: 'Updated speaker', profile: 64}});
assert.strictEqual(elements['bt-devices'].children[0], row);
assert.strictEqual(elements['bt-paired'].children[0], inputRow);
assert.strictEqual(name(row), 'Speaker');
context.bluetoothMessage({btpaired: {event: 'done', count: 1}});
assert.strictEqual(elements['bt-devices'].children[0], row);
assert.strictEqual(elements['bt-paired'].children[0], inputRow);
assert.strictEqual(name(row), 'Updated speaker');
context.bluetoothMessage({btpaired: {event: 'clear'}});
context.bluetoothMessage({btpaired: {event: 'error', message: 'Refresh failed'}});
assert.strictEqual(elements['bt-devices'].children[0], row);
assert.strictEqual(name(row), 'Updated speaker');
context.bluetoothMessage({btpaired: {event: 'device', address: 'AABBCC112233', name: 'Speaker', profile: 64}});
row.children[0].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btconnect=AABBCC112233');
row.children[1].listeners.click();
assert(elements['bt-device-dialog'].open);
assert.strictEqual(elements['bt-dialog-address'].textContent, 'AABBCC112233');
assert.strictEqual(context.wsQueue.length, 0);
elements['bt-dialog-close'].listeners.click();
assert(!elements['bt-device-dialog'].open);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 3, address: 'aabbcc112233', name: 'Speaker',
  battery: 4, batteryAddress: 'AABBCC112233', codec: 'aptX HD', sampleRate: 48000}});
assert.strictEqual(status(row), 'Connected | Battery 80%');
assert(stateLabel(row).classList.contains('bt-device-connected'));
assert.strictEqual(codec(row).textContent, 'aptX HD');
assert(!codec(row).classList.contains('hidden'));
assert.strictEqual(row.children[0].children[1].children[0].children[2].textContent, '48000 Hz');
row.children[0].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btdisconnect=1');
assert.strictEqual(elements['bt-scan'].disabled, true);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 3, address: ''}});
assert.strictEqual(status(row), 'Unknown');
assert(codec(row).classList.contains('hidden'));
assert.strictEqual(row.children[0].children[1].children[0].children[2].textContent, '');
assert(!stateLabel(row).classList.contains('bt-device-connected'));
assert.strictEqual(row.children[0].disabled, true);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 3, address: 'aabbcc112233', name: 'Speaker',
  battery: 3, batteryAddress: '001122334455'}});
assert.strictEqual(status(row), 'Connected');
context.bluetoothMessage({btscan: {event: 'clear'}});
assert.strictEqual(elements['bt-devices'].children.length, 1);
context.bluetoothMessage({btscan: {event: 'device', address: 'AABBCC112233',
  name: '<img src=x>', rssi: -30}});
assert.strictEqual(elements['bt-devices'].children.length, 1);
assert.strictEqual(name(row), 'Speaker');
context.bluetoothMessage({btscan: {event: 'device', address: 'aabbcc112233',
  name: 'Phone', rssi: -48}});
assert.strictEqual(elements['bt-devices'].children.length, 1);
assert(status(row).includes('RSSI -48 dBm'));
context.bluetoothMessage({btscan: {event: 'device', address: '001122334455',
  name: '<img src=x>', rssi: -30}});
assert.strictEqual(elements['bt-devices'].children.length, 1);
assert.strictEqual(elements['bt-discovered'].children.length, 1);
assert.strictEqual(name(elements['bt-discovered'].children[0]), '<img src=x>');
assert.strictEqual(elements['bt-discovered'].children[0].children.length, 1);
elements['bt-discovered'].children[0].children[0].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btconnect=001122334455');
context.bluetoothMessage({btinput: {role: 'source/output', controlPending: true}});
assert.strictEqual(row.children[0].disabled, true);
context.bluetoothMessage({btinput: {role: 'source/output', controlPending: false}});
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 0, address: ''}});
assert.strictEqual(status(row), 'Paired');
assert(codec(row).classList.contains('hidden'));
assert.strictEqual(elements['bt-scan'].disabled, false);
context.bluetoothMessage({btscan: {event: 'scanning', count: 0}});
assert.strictEqual(row.children[0].disabled, true);
assert.strictEqual(elements['bt-scan-stop'].disabled, false);
context.bluetoothMessage({btscan: {event: 'done'}});
assert.strictEqual(row.children[0].disabled, false);
context.bluetoothMessage({btscan: {event: 'scanning'}});
context.bluetoothMessage({btscan: {event: 'timeout', message: 'Scan timed out'}});
assert.strictEqual(elements['bt-scan-stop'].disabled, true);
assert.strictEqual(elements['bt-feedback'].textContent, 'Scan timed out');
context.bluetoothMessage({btpaired: {event: 'clear'}});
assert.strictEqual(elements['bt-devices'].children[0], row);
context.bluetoothMessage({btpaired: {event: 'idle', count: 0}});
assert.strictEqual(elements['bt-devices'].children.length, 0);
assert.strictEqual(elements['bt-discovered'].children.length, 2);
context.bluetoothMessage({btscan: {event: 'clear'}});
assert.strictEqual(elements['bt-discovered'].children.length, 0);
assert(!elements['bt-devices-empty'].classList.contains('hidden'));
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 2, address: '112233445566', name: 'Connecting speaker'}});
row = elements['bt-discovered'].children[0];
assert.strictEqual(status(row), 'Connecting...');
assert.strictEqual(row.children[0].disabled, true);
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 0, address: ''}});
assert.strictEqual(elements['bt-discovered'].children.length, 0);
context.bluetoothMessage({btscan: {event: 'device', address: '112233445566',
  name: 'New speaker', rssi: -50}});
context.bluetoothMessage({btscan: {event: 'paired'}});
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 3, address: '112233445566', codec: 'SBC'}});
context.bluetoothMessage({btpaired: {event: 'clear'}});
context.bluetoothMessage({btpaired: {event: 'device', address: '112233445566',
  name: 'New speaker', profile: 64}});
context.bluetoothMessage({btpaired: {event: 'done', count: 1}});
assert.strictEqual(elements['bt-discovered'].children.length, 0);
assert.strictEqual(elements['bt-devices'].children.length, 1);
row = elements['bt-devices'].children[0];
assert.strictEqual(status(row), 'Connected | RSSI -50 dBm');
assert.strictEqual(codec(row).textContent, 'SBC');
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, ready: true,
  btEnabled: 1, a2dp: 3, address: '112233445566', codec: 'unknown'}});
assert(codec(row).classList.contains('hidden'));
context.bluetoothMessage({btpaired: {event: 'clear'}});
context.bluetoothMessage({btpaired: {event: 'idle', count: 0}});
context.bluetoothMessage({btscan: {event: 'clear'}});
elements['bt-output-refresh'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btinputrefresh=1');
assert.strictEqual(elements['bt-output-refresh']['aria-busy'], 'true');
assert.strictEqual(elements['bt-output-refresh'].disabled, true);
elements['bt-output-refresh'].listeners.click();
assert.strictEqual(context.wsQueue.length, 0);
context.bluetoothMessage({btinput: {role: 'source/output', controlPending: false}});
assert.strictEqual(elements['bt-output-refresh']['aria-busy'], 'true');
context.bluetoothMessage({btinput: {role: 'source/output', controlPending: true}});
context.bluetoothMessage({btpaired: {event: 'clear'}});
context.bluetoothMessage({btpaired: {event: 'idle', count: 0}});
assert.strictEqual(elements['bt-output-refresh']['aria-busy'], 'true');
context.bluetoothMessage({btinput: {role: 'source/output', controlPending: false}});
assert.strictEqual(elements['bt-output-refresh']['aria-busy'], 'false');
assert.strictEqual(elements['bt-output-refresh'].disabled, false);
elements['bt-role'].value = '0';
elements['bt-role'].listeners.change();
elements['bt-role-apply'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btrole=0');
assert.strictEqual(elements['bt-role-apply'].disabled, true);
assert.strictEqual(elements['bt-role'].disabled, true);
context.bluetoothMessage({btinput: {role: 'source/output', rolePending: false,
  error: true, message: 'Role change rejected'}});
assert.strictEqual(elements['bt-feedback'].textContent, 'Role change rejected');
assert.strictEqual(elements['bt-role-apply'].disabled, false);
elements['bt-role-apply'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btrole=0');
context.bluetoothMessage({btoutput: {role: 'source/output', rolePending: true}});
assert.strictEqual(elements['bt-role-apply'].disabled, true);
context.bluetoothMessage({btinput: {role: 'sink/input', rolePending: false, inputActive: true,
  volume: 12, message: 'Bluetooth input settings refreshed.'}});
assert.strictEqual(elements['bt-role-apply'].disabled, true);
assert.strictEqual(elements['bt-role'].disabled, false);
assert.strictEqual(elements['bt-feedback'].textContent, '');
context.bluetoothMessage({btpaired: {event: 'device', address: 'AABBCCDDEEFF', name: 'Phone', profile: 32}});
row = elements['bt-paired'].children[0];
assert(row.children[0].children[0].innerHTML.includes('<rect'));
assert.strictEqual(row.children[0].disabled, true);
context.bluetoothMessage({btinput: {role: 'sink/input', a2dp: 3, inputActive: true,
  address: 'aabbccddeeff', volume: 12, discoverable: 1, codec: 'AAC', sampleRate: 44100}});
context.bluetoothMessage({btscan: {event: 'device', address: 'AABBCCDDEEFF',
  name: 'Phone', rssi: -55}});
assert.strictEqual(status(row), 'Connected | RSSI -55 dBm');
assert.strictEqual(codec(row).textContent, 'AAC');
assert.strictEqual(row.children[0].children[1].children[0].children[2].textContent, '44100 Hz');
assert(stateLabel(row).classList.contains('bt-device-connected'));
assert.strictEqual(elements['bt-input-refresh'].disabled, false);
context.bluetoothMessage({btinput: {role: 'sink/input', a2dp: 3, address: 'aabbccddeeff',
  controlPending: false}});
context.bluetoothMessage({btscan: {event: 'device', address: 'AABBCCDDEEFF',
  name: 'Phone', rssi: -60}});
assert.strictEqual(status(row), 'Connected | RSSI -60 dBm');
assert.strictEqual(elements['bt-input-refresh'].disabled, false);
assert.strictEqual(elements['bt-input-refresh']['aria-busy'], 'false');
row.children[1].listeners.click();
assert.strictEqual(elements['bt-dialog-address'].textContent, 'AABBCCDDEEFF');
elements['bt-dialog-forget'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btforget=AABBCCDDEEFF');
assert(!elements['bt-device-dialog'].open);
elements['bt-input-refresh'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'btinputrefresh=1');
assert.strictEqual(elements['bt-input-refresh']['aria-busy'], 'true');
context.bluetoothMessage({btinput: {role: 'sink/input', controlPending: true}});
context.bluetoothMessage({btpaired: {event: 'error', message: 'Refresh failed'}});
assert.strictEqual(elements['bt-input-refresh']['aria-busy'], 'false');
assert.strictEqual(elements['bt-feedback'].textContent, 'Refresh failed');
context.bluetoothMessage({btinput: {role: 'sink/input', controlPending: false}});
elements['bt-input-refresh'].listeners.click();
assert.strictEqual(elements['bt-input-refresh']['aria-busy'], 'true');
context.bluetoothMessage({btinput: {role: 'sink/input', controlPending: true}});
context.bluetoothMessage({btscan: {event: 'device', address: 'AABBCCDDEEFF',
  name: 'Phone', rssi: -61}});
assert.strictEqual(elements['bt-input-refresh']['aria-busy'], 'true');
assert.strictEqual(elements['bt-input-refresh'].disabled, true);
context.bluetoothMessage({btpaired: {event: 'clear'}});
context.bluetoothMessage({btpaired: {event: 'device', address: '000000000001', name: 'Incomplete'}});
context.window.location.pathname = '/bt.html';
context.onClose();
assert.strictEqual(elements['bt-input-refresh']['aria-busy'], 'false');
assert.strictEqual(elements['bt-input-refresh'].disabled, true);
assert.strictEqual(elements['bt-feedback'].textContent, 'Connection lost while refreshing paired devices.');
assert.strictEqual(context.wsQueue.length, 0);
context.bluetoothMessage({btpaired: {event: 'device', address: '000000000002', name: 'Live update'}});
assert.strictEqual(elements['bt-paired'].children.length, 2);
assert.strictEqual(elements['bt-paired'].children[0], row);
assert.strictEqual(name(elements['bt-paired'].children[1]), 'Live update');

// Input applies immediately; rapid changes keep the latest intent until acknowledged.
reconnect();
const trim = elements['bt-trim'];
const trimFeedback = elements['bt-trim-feedback'];
context.bluetoothMessage({btoutput: {role: 'source/output', route: 1, trimDb: 0}});
assert.strictEqual(trim.disabled, false);
trim.value = '-6';
trim.listeners.input();
assert.strictEqual(elements['bt-trim-value'].textContent, '-6 dB');
assert.strictEqual(context.wsQueue.pop(), 'bttrim=-6');
context.bluetoothMessage({btoutput: {role: 'source/output', trimDb: 0}});
assert.strictEqual(trim.value, '-6');
trim.value = '3';
trim.listeners.input();
trim.value = '4';
trim.listeners.input();
assert.strictEqual(context.wsQueue.length, 0);
context.bluetoothMessage({bttrim: {db: -6, message: 'Saved'}});
assert.strictEqual(trim.value, '4');
assert.strictEqual(elements['bt-trim-value'].textContent, '+4 dB');
assert.strictEqual(context.wsQueue.pop(), 'bttrim=4');
assert.strictEqual(trimFeedback.textContent, 'Saving compensation...');
trim.value = '-6';
trim.listeners.input();
context.bluetoothMessage({bttrim: {db: 4, message: 'Saved'}});
assert.strictEqual(trim.value, '-6');
assert.strictEqual(context.wsQueue.pop(), 'bttrim=-6');
context.bluetoothMessage({bttrim: {db: -6, message: 'Saved'}});
assert.strictEqual(context.wsQueue.length, 0);
assert.strictEqual(trimFeedback.textContent, 'Saved');

// Reset saves without another click, even while a previous change is in flight.
trim.value = '6';
trim.listeners.input();
assert.strictEqual(context.wsQueue.pop(), 'bttrim=6');
elements['bt-trim-reset'].listeners.click();
assert.strictEqual(trim.value, '0');
assert.strictEqual(context.wsQueue.length, 0);
context.bluetoothMessage({bttrim: {db: 6, message: 'Saved'}});
assert.strictEqual(trim.value, '0');
assert.strictEqual(context.wsQueue.pop(), 'bttrim=0');
context.bluetoothMessage({bttrim: {db: 0, message: 'Saved'}});
assert.strictEqual(elements['bt-trim-reset'].disabled, true);
trim.value = '-20';
trim.listeners.input();
assert.strictEqual(context.wsQueue.pop(), 'bttrim=-20');
context.bluetoothMessage({bttrim: {db: -20, message: 'Saved'}});
elements['bt-trim-reset'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'bttrim=0');
context.bluetoothMessage({bttrim: {db: -20, error: true, message: 'Save failed'}});
assert.strictEqual(trim.value, '-20');
assert.strictEqual(trimFeedback.textContent, 'Save failed');
assert.strictEqual(context.wsQueue.length, 0);
elements['bt-trim-reset'].listeners.click();
assert.strictEqual(context.wsQueue.pop(), 'bttrim=0');

// Reconnect restores confirmed state, never silently replays uncertain writes.
context.onClose();
assert.strictEqual(trim.disabled, true);
assert.strictEqual(trimFeedback.textContent, 'Connection lost; compensation save was not confirmed.');
reconnect();
context.bluetoothMessage({btoutput: {role: 'source/output', trimDb: -6}});
assert.strictEqual(trim.value, '-6');
assert.strictEqual(context.wsQueue.length, 0);
trim.value = '7';
trim.listeners.input();
assert.strictEqual(context.wsQueue.length, 0);
assert.strictEqual(trimFeedback.textContent, 'Invalid compensation: use whole dB from -20 to +6.');
context.bluetoothMessage({btinput: {role: 'sink/input'}});
assert.strictEqual(trim.disabled, true);
trim.value = '-10';
trim.listeners.input();
assert.strictEqual(context.wsQueue.length, 0);
console.log('Bluetooth Web UI tests passed');
