// The pump-flow calibration results panel shows the coefficients the run started from, not the settings, which hold
// the new pair once it is saved.
import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';
import test from 'node:test';

// The Lingui macro is Vite-only; plain Node gets a stand-in.
registerHooks({
  resolve(specifier, context, next) {
    if (
      specifier === '@lingui/core/macro' &&
      context.parentURL?.endsWith('/pumpFlowCalibration.js')
    ) {
      return {
        url: `data:text/javascript,${encodeURIComponent(
          'export const t = (strings, ...values) => String.raw({ raw: strings }, ...values);',
        )}`,
        shortCircuit: true,
      };
    }
    return next(specifier, context);
  },
});

const { calibrationResults, parseCoeffs } = await import('../src/utils/pumpFlowCalibration.js');

const oneBar = { factor: 1.1 };
const nineBar = { factor: 0.9 };

test('the results keep the coefficients the run started from beside the new ones', () => {
  const results = calibrationResults('1.000,2.000', oneBar, nineBar);
  assert.equal(results.fromCoeffs, '1.000,2.000');
  assert.equal(results.newCoeffs, '1.100,1.800');
  assert.equal(results.oneBar, oneBar);
  assert.equal(results.nineBar, nineBar);
});

test('coefficients that are not numbers give no results', () => {
  assert.throws(() => calibrationResults('', oneBar, nineBar), /not numeric/);
});

test('the coefficients must be the two-value pair, so a polynomial model is never replaced by one', () => {
  assert.deepEqual(parseCoeffs('10.205,5.521'), [10.205, 5.521]);
  assert.deepEqual(parseCoeffs(' 10.205 , 5.521 '), [10.205, 5.521]);
  assert.throws(() => parseCoeffs('1,2,3,4'), /polynomial model/);
  for (const bad of ['', '10.2', '10.2,', 'a,b', '10.2x,5', undefined]) {
    assert.throws(() => parseCoeffs(bad), /not numeric/, String(bad));
  }
});
