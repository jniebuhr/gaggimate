import { useEffect, useRef, useState } from 'preact/hooks';

function toNumericBound(bound) {
  if (bound === undefined || bound === null || bound === '') return undefined;
  const num = Number(bound);
  return Number.isFinite(num) ? num : undefined;
}

function formatValue(value) {
  if (value === undefined || value === null || Number.isNaN(value)) return '';
  return String(value);
}

function stepDecimals(step) {
  const s = String(step);
  const idx = s.indexOf('.');
  return idx === -1 ? 0 : s.length - idx - 1;
}

export function parseDecimalDraft(raw, min) {
  if (typeof raw !== 'string') return { valid: false, value: null };
  const trimmed = raw.trim().replace(',', '.');
  const minBound = toNumericBound(min);
  const allowNegative = minBound === undefined || minBound < 0;
  const pattern = allowNegative ? /^-?\d*\.?\d*$/ : /^\d*\.?\d*$/;
  if (!pattern.test(trimmed)) return { valid: false, value: null };
  if (trimmed === '' || trimmed === '.' || trimmed === '-' || trimmed === '-.') {
    return { valid: true, value: null };
  }
  const num = Number(trimmed);
  return Number.isFinite(num) ? { valid: true, value: num } : { valid: false, value: null };
}

export function clampDecimal(num, min, max) {
  const minBound = toNumericBound(min);
  const maxBound = toNumericBound(max);
  let out = num;
  if (minBound !== undefined && out < minBound) out = minBound;
  if (maxBound !== undefined && out > maxBound) out = maxBound;
  return out;
}

export function getDecimalValidityMessage(raw, min, max, allowEmpty = false) {
  if (allowEmpty && typeof raw === 'string' && raw.trim() === '') {
    return '';
  }
  const parsed = parseDecimalDraft(raw, min);
  if (!parsed.valid || parsed.value === null) {
    return 'Please enter a valid number.';
  }
  const minBound = toNumericBound(min);
  const maxBound = toNumericBound(max);
  if (minBound !== undefined && parsed.value < minBound) {
    return `Value must be greater than or equal to ${minBound}.`;
  }
  if (maxBound !== undefined && parsed.value > maxBound) {
    return `Value must be less than or equal to ${maxBound}.`;
  }
  return '';
}

function resolveStepBase(draft, value, min) {
  const parsed = parseDecimalDraft(draft, min);
  if (parsed.valid && parsed.value !== null) {
    return parsed.value;
  }
  const fallback = Number(value);
  return Number.isFinite(fallback) ? fallback : 0;
}

export function DecimalInput({
  value,
  onChange,
  min,
  max,
  step = '0.1',
  allowEmpty = false,
  ...rest
}) {
  const inputRef = useRef(null);
  const [focused, setFocused] = useState(false);
  const [draft, setDraft] = useState(() => formatValue(value));

  const displayed = focused ? draft : formatValue(value);

  useEffect(() => {
    if (inputRef.current) {
      inputRef.current.setCustomValidity(
        getDecimalValidityMessage(displayed, min, max, allowEmpty),
      );
    }
  }, [displayed, min, max, allowEmpty]);

  const handleInput = e => {
    const raw = e.target.value;
    const parsed = parseDecimalDraft(raw, min);
    if (!parsed.valid) {
      const caret = Math.max(0, (e.target.selectionStart ?? draft.length) - 1);
      e.target.value = draft;
      if (typeof e.target.setSelectionRange === 'function') {
        e.target.setSelectionRange(caret, caret);
      }
      return;
    }
    setDraft(raw);
    e.target.setCustomValidity(getDecimalValidityMessage(raw, min, max, allowEmpty));
    if (parsed.value !== null) {
      onChange(parsed.value);
    } else if (allowEmpty && raw.trim() === '') {
      onChange(0);
    }
  };

  const handleBlur = e => {
    setFocused(false);
    const parsed = parseDecimalDraft(draft, min);
    if (parsed.valid && parsed.value !== null) {
      const clamped = clampDecimal(parsed.value, min, max);
      if (clamped !== value) {
        onChange(clamped);
      }
      const nextText = formatValue(clamped);
      setDraft(nextText);
      e.target.setCustomValidity(getDecimalValidityMessage(nextText, min, max, allowEmpty));
    } else if (allowEmpty && draft.trim() === '') {
      setDraft('');
      e.target.setCustomValidity('');
    } else {
      const restored = formatValue(value);
      setDraft(restored);
      e.target.setCustomValidity(getDecimalValidityMessage(restored, min, max, allowEmpty));
    }
  };

  const handleKeyDown = e => {
    if (e.isComposing || (e.key !== 'ArrowUp' && e.key !== 'ArrowDown')) return;
    const stepNum = toNumericBound(step);
    if (stepNum === undefined || stepNum <= 0) return;
    e.preventDefault();
    const base = resolveStepBase(draft, value, min);
    const delta = e.key === 'ArrowUp' ? stepNum : -stepNum;
    const decimals = stepDecimals(step);
    const next = clampDecimal(Number((base + delta).toFixed(decimals)), min, max);
    onChange(next);
    const nextText = formatValue(next);
    setDraft(nextText);
    e.target.setCustomValidity(getDecimalValidityMessage(nextText, min, max, allowEmpty));
  };

  return (
    <input
      {...rest}
      ref={inputRef}
      type='text'
      inputMode='decimal'
      value={displayed}
      onFocus={() => {
        setFocused(true);
        setDraft(formatValue(value));
      }}
      onInput={handleInput}
      onBlur={handleBlur}
      onKeyDown={handleKeyDown}
    />
  );
}
