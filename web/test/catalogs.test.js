// The build strips a message's English text and looks it up in its locale's catalog by ID, so a `t` or `<Trans>`
// string that was never extracted shows in the UI as that ID (e.g. "ezWXUC"). This collects the messages from the
// sources as `npm run i18n:extract` would, writing nothing, and checks that every catalog holds them. Whether they are
// translated is not checked: an empty translation shows the English text.
import assert from 'node:assert/strict';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { getCatalogs } from '@lingui/cli/api';
import { getConfig } from '@lingui/conf';

const config = getConfig({ cwd: fileURLToPath(new URL('..', import.meta.url)) });

test('every message in the sources is in every catalog', async () => {
  const missing = [];
  for (const catalog of await getCatalogs(config)) {
    const messages = await catalog.collect();
    // A source that cannot be parsed or an include that matches nothing would otherwise pass.
    assert.ok(messages && Object.keys(messages).length > 0, 'no messages collected from src/');
    for (const locale of config.locales) {
      const translated = await catalog.read(locale);
      assert.ok(translated, `the ${locale} catalog is missing`);
      for (const [id, { message, origin }] of Object.entries(messages)) {
        if (!Object.hasOwn(translated, id)) {
          missing.push(`${locale}: ${id} ${JSON.stringify(message ?? id)} (${origin?.[0]?.[0]})`);
        }
      }
    }
  }
  assert.ok(
    missing.length === 0,
    `Not in the catalogs: run "npm run i18n:extract" in web/ and commit the result.\n${missing.join('\n')}`,
  );
});
