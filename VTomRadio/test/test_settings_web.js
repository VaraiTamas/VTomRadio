const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const options = fs.readFileSync(path.join(__dirname, '..', 'www_work', 'options.html'), 'utf8');
const toggle = options.match(/<div class="checkbox" id="showssid" data-command="([^"]+)">([\s\S]*?)<\/div>\s*([^<]+)/);
assert(toggle, 'SSID switch must be present in system settings');
assert.strictEqual(toggle[1], 'showssid');
assert(toggle[3].includes('Show SSID in IP box'));
assert(!options.includes('id="rssiastext"'), 'The replaced RSSI switch must not be shown');

class Element {
  constructor() {
    const classes = new Set(['checkbox']);
    this.classList = {
      contains: name => classes.has(name),
      add: name => classes.add(name),
      remove: name => classes.delete(name),
      toggle(name) {
        if (classes.has(name)) classes.delete(name);
        else classes.add(name);
      }
    };
  }
}

const element = new Element();
const sent = [];
const context = {
  console, HTMLElement: Element, URLSearchParams,
  window: {location: {hostname: 'radio', search: '', pathname: '/settings.html'}, addEventListener() {}},
  document: {getElementById: id => id === 'showssid' ? element : null},
  WebSocket: {OPEN: 1},
  setTimeout() {}, clearTimeout() {}
};
vm.createContext(context);
vm.runInContext(fs.readFileSync(path.join(__dirname, '..', 'www_work', 'script.js'), 'utf8'), context);
context.websocket = {readyState: 1, send: message => sent.push(message)};

context.onMessage({data: JSON.stringify({showssid: 1})});
assert(element.classList.contains('checked'), 'Loading the saved enabled setting checks the switch');
context.checkboxClick(element, toggle[1]);
assert.strictEqual(sent.pop(), 'showssid=0', 'Turning off SSID sends the persistent setting command');
assert(!element.classList.contains('checked'));

context.onMessage({data: JSON.stringify({showssid: 0})});
assert(!element.classList.contains('checked'), 'Reloading the saved disabled setting keeps it off');
context.checkboxClick(element, toggle[1]);
assert.strictEqual(sent.pop(), 'showssid=1');

context.onMessage({data: JSON.stringify({showssid: 1})});
assert(element.classList.contains('checked'), 'Reloading or resetting restores the enabled display');
console.log('Settings SSID switch tests passed');
