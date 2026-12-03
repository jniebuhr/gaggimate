import assert from 'node:assert/strict';
import test from 'node:test';
import { finishedGrindSummary, processKind } from '../src/utils/finishedProcess.js';

const EMPTY = { elapsedMs: null, weight: null, target: null };

test('processKind classifies grind, brew and everything else', () => {
  assert.equal(processKind({ s: 'grind' }), 'grind');
  assert.equal(processKind({ s: 'brew' }), 'brew');
  assert.equal(processKind({ s: 'infusion' }), null);
  assert.equal(processKind({}), null);
  assert.equal(processKind({ e: 1000 }), null);
  assert.equal(processKind(null), null);
  assert.equal(processKind(undefined), null);
});

test('finishedGrindSummary handles non-object input', () => {
  for (const input of [null, undefined, {}, 'grind', [], 42]) {
    assert.deepEqual(finishedGrindSummary(input), EMPTY);
  }
});

test('finishedGrindSummary full volumetric grind', () => {
  assert.deepEqual(
    finishedGrindSummary({ s: 'grind', e: 19000, a: 0, tt: 'volumetric', pt: 18, pp: 18.1 }),
    { elapsedMs: 19000, weight: 18.1, target: { unit: 'g', value: 18 } },
  );
});

test('finishedGrindSummary drops zero or negative ground weight', () => {
  assert.equal(finishedGrindSummary({ tt: 'volumetric', pp: 0 }).weight, null);
  assert.equal(finishedGrindSummary({ tt: 'volumetric', pp: -1 }).weight, null);
});

test('finishedGrindSummary accepts a numeric-string weight', () => {
  assert.equal(finishedGrindSummary({ tt: 'volumetric', pp: '18.1' }).weight, 18.1);
});

test('finishedGrindSummary ignores non-numeric fields', () => {
  const r = finishedGrindSummary({ tt: 'volumetric', e: 'abc', pp: 'x', pt: 'y' });
  assert.deepEqual(r, EMPTY);
  assert.deepEqual(finishedGrindSummary({ tt: 'time', e: {}, pt: 'abc' }), EMPTY);
});

test('finishedGrindSummary rejects implausible elapsed time', () => {
  assert.equal(finishedGrindSummary({ e: 4294967000 }).elapsedMs, null);
  assert.equal(finishedGrindSummary({ e: -1 }).elapsedMs, null);
  assert.equal(finishedGrindSummary({ e: 0 }).elapsedMs, null);
  assert.equal(finishedGrindSummary({ e: 3600001 }).elapsedMs, null);
  assert.equal(finishedGrindSummary({ e: 3600000 }).elapsedMs, 3600000);
});

test('finishedGrindSummary time grind: target in seconds, no weight', () => {
  const r = finishedGrindSummary({ s: 'grind', tt: 'time', e: 5500, pt: 5500, pp: 12 });
  assert.deepEqual(r.target, { unit: 's', value: 5.5 });
  assert.equal(r.weight, null);
  assert.equal(r.elapsedMs, 5500);
});

test('finishedGrindSummary has no target without a positive pt or known type', () => {
  assert.equal(finishedGrindSummary({ tt: 'volumetric', pt: 0 }).target, null);
  assert.equal(finishedGrindSummary({ tt: 'time', pt: -5 }).target, null);
  assert.equal(finishedGrindSummary({ tt: 'other', pt: 18 }).target, null);
  assert.equal(finishedGrindSummary({ pt: 18 }).target, null);
});
