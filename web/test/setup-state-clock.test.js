import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';
import test from 'node:test';

// setupState.js only needs the settings fetch from ApiService, which does not load in plain Node.
const apiService = `
  export const prefetchSettings = () => globalThis.fetchSettings();
  export const invalidateSettingsCache = () => {};
  export const updateSettingsCache = () => {};
`;
registerHooks({
  resolve(specifier, context, next) {
    if (specifier.endsWith('/services/ApiService.js'))
      return { url: `data:text/javascript,${encodeURIComponent(apiService)}`, shortCircuit: true };
    return next(specifier, context);
  },
});
globalThis.localStorage = { getItem: () => null, setItem: () => {} };

const { checkSetup } = await import('../src/pages/SetupWizard/setupState.js');
const { clock24hSignal, setClock24h } = await import('../src/utils/dashboardManager.js');

test('the clock format is known once the app has read the settings', async () => {
  globalThis.fetchSettings = async () => ({ setupDone: true, clock24hFormat: true });
  await checkSetup();
  assert.equal(clock24hSignal.value, true);

  globalThis.fetchSettings = async () => ({ setupDone: true, clock24hFormat: false });
  await checkSetup();
  assert.equal(clock24hSignal.value, false);
});

test('settings without a clock format leave it as it is', async () => {
  setClock24h(true);
  globalThis.fetchSettings = async () => ({ setupDone: true });
  await checkSetup();
  assert.equal(clock24hSignal.value, true);
});
