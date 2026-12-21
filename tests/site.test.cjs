// Dependency-free behavioral and static checks. Run with node --test <absolute path>.
const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const docs = path.resolve(__dirname, '../docs');
const html = fs.readFileSync(path.join(docs, 'index.html'), 'utf8');
const css = fs.readFileSync(path.join(docs, 'site.css'), 'utf8');
const js = fs.readFileSync(path.join(docs, 'site.js'), 'utf8');
const text = markup => markup.replace(/<[^>]*>/g, '').trim();
function element(extra = {}) {
  return Object.assign({ value: '', hidden: false, textContent: '', events: {}, children: [],
    addEventListener(name, fn) { this.events[name] = fn; },
    setAttribute(name, value) { this[name] = value; },
    append(child) { this.children.push(child); },
    focus() { this.focused = true; }
  }, extra);
}
function setup() {
  const list = html.split('id="template-list"')[1].split('</section>')[0];
  const cards = [...list.matchAll(/<article>([\s\S]*?)<\/article>/g)].map(([, markup]) => {
    const genre = text(markup.match(/<p class="genre">([\s\S]*?)<\/p>/)[1]);
    const nodes = [...markup.matchAll(/<(?:h3|p)\b[^>]*>([\s\S]*?)<\/(?:h3|p)>/g)]
      .map(([, content]) => ({ textContent: text(content) }));
    return element({ querySelector: () => ({ textContent: genre }), querySelectorAll: () => nodes });
  });
  const ids = Object.fromEntries(['template-search', 'template-genre', 'template-count', 'template-empty', 'screen', 'caption'].map(id => [id, element()]));
  ids.screen.parentElement = element();
  const buttons = ['scene', 'flow', 'code', 'game'].map(view => element({ dataset: { view } }));
  const form = element({ hidden: true });
  const document = {
    getElementById: id => ids[id],
    querySelector: () => form,
    querySelectorAll: selector => selector === '[data-view]' ? buttons : cards,
    createElement: () => element()
  };
  vm.runInNewContext(js, { document });
  return { ids, cards, buttons, form };
}
test('template search, genre intersection, count, empty state and reset', () => {
  const { ids, cards, form } = setup();
  const search = ids['template-search'], genre = ids['template-genre'];
  const count = ids['template-count'], empty = ids['template-empty'];
  assert.equal(cards.length, 25);
  assert.equal(form.hidden, false);
  assert.equal(count.textContent, '25 of 25 templates');
  assert.equal(genre.children.length, new Set(genre.children.map(o => o.value)).size);
  genre.value = 'Physics'; genre.events.change();
  assert.equal(cards.filter(c => !c.hidden).length, 4);
  search.value = '  MOON   fuel '; search.events.input();
  assert.equal(count.textContent, '1 of 25 templates');
  genre.value = 'Strategy'; genre.events.change();
  assert.equal(count.textContent, '0 of 25 templates');
  assert.equal(empty.hidden, false);
  let prevented = false;
  form.events.reset({ preventDefault() { prevented = true; } });
  assert.ok(prevented && search.focused);
  assert.equal(search.value, ''); assert.equal(genre.value, '');
  assert.equal(empty.hidden, true);
  assert.ok(cards.every(c => !c.hidden));
  search.value = '<script>'; search.events.input();
  assert.equal(count.textContent, '0 of 25 templates');
  form.events.submit({ preventDefault() { prevented = true; } });
});
test('Clover Cottage is discoverable in the Cozy category', () => {
  const { ids, cards } = setup();
  ids['template-genre'].value = 'Cozy';
  ids['template-genre'].events.change();
  ids['template-search'].value = 'clover';
  ids['template-search'].events.input();
  assert.equal(cards.filter(c => !c.hidden).length, 1);
  assert.equal(ids['template-count'].textContent, '1 of 25 templates');
});
test('all four screenshot selectors update image, link, caption and pressed state', () => {
  const { buttons, ids } = setup();
  for (const button of buttons) {
    button.events.click();
    assert.equal(ids.screen.src, `screens/${button.dataset.view}.png`);
    assert.equal(ids.screen.parentElement.href, ids.screen.src);
    assert.ok(ids.screen.alt.length > 15);
    assert.match(ids.caption.textContent, /^Sunfall Relay/);
    assert.equal(button['aria-pressed'], 'true');
    assert.equal(buttons.filter(b => b['aria-pressed'] === 'true').length, 1);
    assert.ok(fs.existsSync(path.join(docs, ids.screen.src)));
  }
});
test('static assets, unique IDs, accessible controls and layout safeguards', () => {
  const ids = [...html.matchAll(/\bid="([^"]+)"/g)].map(m => m[1]);
  assert.equal(ids.length, new Set(ids).size);
  assert.ok(!ids.includes('workshop'));
  for (const [, target] of html.matchAll(/(?:src|href)="([^"]+)"/g)) {
    if (/^https?:/.test(target)) continue;
    if (target.startsWith('#')) assert.ok(ids.includes(target.slice(1)), target);
    else assert.ok(fs.existsSync(path.resolve(docs, target)), target);
  }
  for (const id of ['template-search', 'template-genre']) assert.ok(html.includes(`for="${id}"`));
  assert.match(html, /role="status" aria-live="polite"/);
  assert.match(html, /Windows 11 x64/);
  assert.doesNotMatch(css, /gradient\(/);
  assert.match(css, /\[hidden\]\{display:none!important\}/);
  assert.match(css, /\.games \.cards\{[^}]*gap:28px 24px/);
});
test('shared script tolerates pages without gallery or template controls', () => {
  vm.runInNewContext(js, { document: {
    getElementById: () => null, querySelector: () => null, querySelectorAll: () => []
  } });
});
