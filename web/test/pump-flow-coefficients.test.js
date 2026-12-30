import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';
import test from 'node:test';

// The Lingui macro is Vite-only; plain Node gets a stand-in.
registerHooks({
  resolve(specifier, context, next) {
    if (specifier === '@lingui/core/macro') {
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

const { parseCoeffs } = await import('../src/utils/pumpFlowCalibration.js');

test('the two-value pump model is read as the flows at 1 and 9 bar', () => {
  assert.deepEqual(parseCoeffs('10.2,8.5'), [10.2, 8.5]);
});

test('a polynomial pump model is refused before a run', () => {
  assert.throws(() => parseCoeffs('1,2,3,4'), /"1,2,3,4" are a polynomial model/);
});

test('coefficients that are not numbers are refused', () => {
  assert.throws(() => parseCoeffs(''), /not numeric/);
  assert.throws(() => parseCoeffs('a,b'), /not numeric/);
});
