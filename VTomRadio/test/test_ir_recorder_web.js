const assert = require('assert/strict');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const read = name => fs.readFileSync(path.join(__dirname, '..', 'www_work', name), 'utf8');
const buttons = [...read('irrecord.html').matchAll(/(<div class="irbutton\b[^>]*>)([^<]*)/g)].map(([, tag, label]) => {
  const classes = new Set();
  return {
    innerHTML: label.trim(),
    dataset: {id: tag.match(/data-id="(\d+)"/)?.[1]},
    classList: {add: c => classes.add(c), remove: c => classes.delete(c), contains: c => classes.has(c)}
  };
});
const messages = [];
const context = {
  document: {
    getElementsByClassName: () => buttons,
    getElementById: () => ({classList: {add() {}, remove() {}}})
  },
  websocket: {send: message => messages.push(message)}
};
vm.runInNewContext(read('ir.js'), context);
context.checkSelect = () => {}; // Bank selection is independent of the button ID.

const bottom = buttons.slice(-3);
assert.deepEqual(bottom.map(b => b.innerHTML), ['MENU', '0', 'SRC']);
for (const button of bottom) context.irbuttonClick.call(button);
context.irbuttonClick.call(bottom[2]); // Deselecting ends recording and saves.
assert.deepEqual(messages, ['irbtn=19', 'irbtn=18', 'irbtn=20', 'irbtn=-1']);
