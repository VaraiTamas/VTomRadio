const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const elements = {};
class Element {
  constructor() {
    this.children = [];
    this.dataset = {};
    this.classList = { toggle() {} };
  }
  set id(value) { elements[value] = this; }
  setAttribute() {}
  appendChild(child) { this.children.push(child); }
}
const document = {
  getElementById(id) { return elements[id] || (elements[id] = new Element()); },
  createElement() { return new Element(); }
};
const html = fs.readFileSync(path.join(__dirname, '..', 'www_work', 'theme-editor.html'), 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const context = vm.createContext({ document });
vm.runInContext(script.slice(0, script.indexOf('document.getElementById("reloadBtn")')), context);

assert.strictEqual(context.parseCsvTheme('playlist_3,12,34,56\n').header_line, '#0C2238');
assert.strictEqual(
  context.parseCsvTheme('header_line,200,100,50\nplaylist_3,12,34,56\n').header_line,
  '#C86432'
);
assert.strictEqual(context.parseCsvTheme('pl_header,17,34,51\n').pl_header, '#112233');
assert.strictEqual(context.parseCsvTheme('pl_footer,131,129,131\n').pl_footer, '#838183');
const legacyTheme = context.normalizeThemeObject(context.parseCsvTheme('pl_header,17,34,51\n'));
assert.strictEqual(legacyTheme.bt_card, '#272727');
assert.strictEqual(legacyTheme.bt_connected, '#4FC47A');
assert.strictEqual(legacyTheme.bt_focus, '#FFFFFF');
assert.strictEqual(legacyTheme.bt_widget_bg, '#000000');
assert.strictEqual(legacyTheme.bt_widget_inactive, '#323232');
assert.strictEqual(legacyTheme.bt_widget_active, '#4B95D6');
assert.strictEqual(legacyTheme.pl_header, '#112233');

context.buildGrid(context.normalizeThemeObject({
  pl_header: '#112233', header_line: '#445566', pl_footer: '#778899',
  bt_card: '#123456', bt_border: '#ABCDEF', bt_connected: '#246810', bt_focus: '#FEDCBA',
  bt_widget_bg: '#102030', bt_widget_inactive: '#405060', bt_widget_active: '#708090'
}));
const grid = elements.themeGrid.children;
assert(!grid.some(element => element.innerHTML === '<span>RSSI WIDGET</span>'));
const playlistIndex = grid.findIndex(element => element.innerHTML === '<span>PLAYLIST</span>');
const playlist = grid.slice(playlistIndex + 1, playlistIndex + 9);
assert.deepStrictEqual(playlist.map(item => item.children[0].textContent), [
  'HEADER', 'HEADER_LINE', 'PLAYLIST_3', 'PLAYLIST_2', 'PLAYLIST_1',
  'PL_CURRENT', 'PL_CURRENT_FILL', 'FOOTER'
]);
const csv = context.themeToCsv(context.currentThemeObject());
assert(!csv.split('\n').some(row => /^rssi(_bg|_border)?,/.test(row)));
const btWidgetIndex = grid.findIndex(element => element.innerHTML === '<span>BT WIDGET</span>');
assert(btWidgetIndex >= 0);
assert.deepStrictEqual(grid.slice(btWidgetIndex + 1, btWidgetIndex + 4).map(item => item.children[0].textContent), [
  'BACKGROUND', 'INACTIVE', 'ACTIVE'
]);
const btIndex = grid.findIndex(element => element.innerHTML === '<span>BT CARDS</span>');
assert(btIndex >= 0);
assert.deepStrictEqual(grid.slice(btIndex + 1, btIndex + 12).map(item => item.children[0].textContent), [
  'BACKGROUND', 'CARD', 'BORDER', 'FOCUS', 'TEXT', 'MUTED', 'CONNECTED', 'ICON', 'BUTTON', 'CODEC_BG', 'CODEC_TEXT'
]);
const roundTrip = context.normalizeThemeObject(context.parseCsvTheme(csv));
assert.strictEqual(roundTrip.bt_card, '#123456');
assert.strictEqual(roundTrip.bt_border, '#ABCDEF');
assert.strictEqual(roundTrip.bt_connected, '#246810');
assert.strictEqual(roundTrip.bt_focus, '#FEDCBA');
assert.strictEqual(roundTrip.bt_widget_bg, '#102030');
assert.strictEqual(roundTrip.bt_widget_inactive, '#405060');
assert.strictEqual(roundTrip.bt_widget_active, '#708090');
assert(!csv.split('\n').some(row => row.startsWith('playlist_0,')));
assert(!csv.split('\n').some(row => row.startsWith('pl_current_bg,')));
for (const row of ['pl_header,17,34,51', 'header_line,68,85,102', 'pl_footer,119,136,153']) {
  assert(csv.split('\n').includes(row), `Missing theme row: ${row}`);
}

(async () => {
  const submittedHeader = '#1234AB';
  elements.c_pl_header.value = submittedHeader;
  const submittedFooter = '#838183';
  elements.c_pl_footer.value = submittedFooter;
  let savedCsv;
  context.fetch = async (url, options) => {
    savedCsv = options.body;
    return { ok: true, json: async () => ({ pl_footer: submittedFooter }) };
  };
  await context.saveTheme();
  assert(savedCsv.split('\n').includes('pl_header,18,52,171'));
  assert(savedCsv.split('\n').includes('pl_footer,131,129,131'));
  assert(savedCsv.split('\n').includes('bt_card,18,52,86'));
  assert(savedCsv.split('\n').includes('bt_focus,254,220,186'));
  assert(savedCsv.split('\n').includes('bt_widget_bg,16,32,48'));
  assert(savedCsv.split('\n').includes('bt_widget_inactive,64,80,96'));
  assert(savedCsv.split('\n').includes('bt_widget_active,112,128,144'));
  assert.strictEqual(elements.c_pl_header.value, submittedHeader);
  assert.strictEqual(elements.c_pl_footer.value, submittedFooter);
  assert.strictEqual(elements.c_bt_card.value, '#123456');
  assert.strictEqual(elements.c_bt_widget_bg.value, '#102030');
  assert.strictEqual(elements.c_bt_widget_inactive.value, '#405060');
  assert.strictEqual(elements.c_bt_widget_active.value, '#708090');
  console.log('Theme editor tests passed');
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
