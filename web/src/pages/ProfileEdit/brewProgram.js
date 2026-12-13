// Keep in sync with BrewProgram.h. The firmware validates again on import.
const inputs = new Set([
  'baseFlow',
  'pressureLimit',
  'temperature',
  'outflow',
  'pumpFlow',
  'pressure',
  'weight',
  'pumped',
  'retention',
  'phaseWeight',
  'phasePumped',
  'phaseSeconds',
  'shotSeconds',
  'firstDrop',
]);
const binary = new Set(['+', '-', '*', 'min', 'max', '<', '>']);
const outputs = new Set(['flow', 'pressureLimit', 'temperature', 'exitWhen']);

function validExpression(root) {
  let count = 0;
  function visit(node, depth) {
    if (++count > 31) return false;
    if (typeof node === 'number') return Number.isFinite(node) && Math.abs(node) <= 10000;
    if (typeof node === 'string') return inputs.has(node);
    if (!Array.isArray(node) || depth >= 4) return false;
    const [op, ...args] = node;
    if (op === 'if' ? args.length !== 3 : !binary.has(op) || args.length !== 2) return false;
    return args.every(child => visit(child, depth + 1));
  }
  return visit(root, 0);
}

export function validProgram(program) {
  if (!program || typeof program !== 'object' || Array.isArray(program)) return false;
  const entries = Object.entries(program);
  return (
    entries.length > 0 &&
    entries.every(([key, value]) => outputs.has(key) && validExpression(value))
  );
}

export function adaptiveError(settings, phases) {
  if (!settings?.enabled) return '';
  const drain = settings.mode === 'drain';
  const high = settings.pauseRetentionMl ?? 0;
  const low = settings.resumeRetentionMl ?? 0;
  if ((drain || high || low) && high <= low) return 'Pause retention must exceed resume retention.';
  for (const [i, phase] of phases.entries()) {
    const { pump, adaptive, program } = phase;
    const prefix = `Phase ${i + 1}: `;
    if (
      pump?.target !== 'flow' ||
      !(pump.flow >= 0) ||
      !(pump.pressure >= 0) ||
      (pump.flow > 0 && !pump.pressure)
    ) {
      return `${prefix}Use flow mode with an explicit flow and a positive pressure limit when pumping.`;
    }
    if (program !== undefined && !validProgram(program)) return `${prefix}Invalid JSON program.`;
    if ((drain || program?.flow !== undefined) && adaptive?.targetOutflow > 0) {
      return `${prefix}Set target outflow to 0 for drain mode or a flow program.`;
    }
  }
  return '';
}
