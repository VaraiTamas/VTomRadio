const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const options = fs.readFileSync(path.join(__dirname, '..', 'www_work', 'options.html'), 'utf8');
// A number input hides a decimal comma from the script in some browser locales.
for (const id of ['wlat', 'wlon']) {
  assert(new RegExp(`<input type="text" id="${id}"`).test(options), `${id} must be a text input`);
}

class Field {
  constructor() {
    this.value = '';
    this.validationMessage = '';
    this.reported = '';
  }
  setCustomValidity(message) { this.validationMessage = message; }
  reportValidity() {
    this.reported = this.validationMessage;
    return !this.validationMessage;
  }
}

const fields = {wlat: new Field(), wlon: new Field()};
const sent = [];
const context = {
  console, HTMLElement: class {}, URLSearchParams,
  window: {location: {hostname: 'radio', search: '', pathname: '/settings.html'}, addEventListener() {}},
  document: {getElementById: id => fields[id] || null},
  WebSocket: {OPEN: 1},
  setTimeout() {}, clearTimeout() {}
};
vm.createContext(context);
vm.runInContext(fs.readFileSync(path.join(__dirname, '..', 'www_work', 'script.js'), 'utf8'), context);
context.websocket = {readyState: 1, send: message => sent.push(message)};

function applyWeather(lat, lon) {
  fields.wlat.value = lat;
  fields.wlon.value = lon;
  Object.values(fields).forEach(field => { field.reported = ''; });
  sent.length = 0;
  context.applyWeather();
  return sent.slice();
}

assert.deepStrictEqual(applyWeather('46,3873', '-122.41942'),
  ['lat=46.3873', 'lon=-122.4194', 'applyweather=1'], 'Apply sends normalized coordinates and the refresh command');
assert.strictEqual(fields.wlat.value, '46.3873', 'The normalized latitude is shown');
assert.strictEqual(fields.wlon.value, '-122.4194', 'The normalized longitude is shown');
assert.deepStrictEqual(applyWeather('-46,3873', '18,1513'),
  ['lat=-46.3873', 'lon=18.1513', 'applyweather=1'], 'A decimal comma works in both fields');
assert.deepStrictEqual(applyWeather('-0.00001', '180'),
  ['lat=0', 'lon=180', 'applyweather=1'], 'No negative zero is sent and the limits are valid');

for (const [lat, lon, id, label] of [
  ['91', '18', 'wlat', 'Latitude'],
  ['', '18', 'wlat', 'Latitude'],
  ['46', '180.0001', 'wlon', 'Longitude'],
  ['46', 'abc', 'wlon', 'Longitude']
]) {
  assert.deepStrictEqual(applyWeather(lat, lon), [], `lat=${lat} lon=${lon} must not be sent`);
  assert(fields[id].reported.startsWith(label), `${label} error must be shown for lat=${lat} lon=${lon}`);
}
assert.deepStrictEqual(applyWeather('46', '18'), ['lat=46', 'lon=18', 'applyweather=1'], 'A corrected value is sent');
assert.strictEqual(fields.wlat.validationMessage, '', 'A corrected value clears the previous error');
assert.strictEqual(fields.wlon.validationMessage, '', 'A corrected value clears the previous error');
console.log('Weather settings tests passed');
