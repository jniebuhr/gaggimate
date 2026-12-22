import { useEffect, useRef, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';

function toNumericBound(bound) {
  if (bound === undefined || bound === null || bound === '') return undefined;
  const num = Number(bound);
  return Number.isFinite(num) ? num : undefined;
}

export function formatDecimalValue(value) {
  if (value === undefined || value === null || Number.isNaN(value)) return '';
  if (typeof value !== 'number') return String(value);
  const str = String(value);
  if (!str.includes('e') && !str.includes('E')) return str;
  const match = /^(-?)(\d+)(?:\.(\d+))?[eE]([+-]?\d+)$/.exec(str);
  if (!match) return str;
  const [, sign, intPart, fracPart = '', expStr] = match;
  const exp = Number(expStr);
  const digits = intPart + fracPart;
  const pointPos = intPart.length + exp;
  if (pointPos <= 0) {
    return `${sign}0.${'0'.repeat(-pointPos)}${digits}`.replace(/\.?0+$/, '') || '0';
  }
  if (pointPos >= digits.length) {
    return `${sign}${digits}${'0'.repeat(pointPos - digits.length)}`;
  }
  return `${sign}${digits.slice(0, pointPos)}.${digits.slice(pointPos)}`.replace(/\.?0+$/, '');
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
  const pattern = allowNegative ? /^-?\d*(?:\.\d*)?$/ : /^\d*(?:\.\d*)?$/;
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
  const { t } = useLingui();
  const inputRef = useRef(null);
  const [focused, setFocused] = useState(false);
  const [edited, setEdited] = useState(false);
  const [draft, setDraft] = useState(() => formatDecimalValue(value));

  const getValidityMessage = raw => {
    if (allowEmpty && typeof raw === 'string' && raw.trim() === '') {
      return '';
    }
    const parsed = parseDecimalDraft(raw, min);
    if (!parsed.valid || parsed.value === null) {
      return t`Please enter a valid number.`;
    }
    const minBound = toNumericBound(min);
    const maxBound = toNumericBound(max);
    if (minBound !== undefined && parsed.value < minBound) {
      return t`Value must be greater than or equal to ${minBound}.`;
    }
    if (maxBound !== undefined && parsed.value > maxBound) {
      return t`Value must be less than or equal to ${maxBound}.`;
    }
    return '';
  };

  const displayed = focused && edited ? draft : formatDecimalValue(value);

  useEffect(() => {
    if (inputRef.current) {
      inputRef.current.setCustomValidity(getValidityMessage(displayed));
    }
  });

  const handleInput = e => {
    const raw = e.target.value;
    const parsed = parseDecimalDraft(raw, min);
    if (!parsed.valid) {
      const caret = Math.max(0, (e.target.selectionStart ?? displayed.length) - 1);
      e.target.value = displayed;
      if (typeof e.target.setSelectionRange === 'function') {
        e.target.setSelectionRange(caret, caret);
      }
      return;
    }
    setDraft(raw);
    setEdited(true);
    e.target.setCustomValidity(getValidityMessage(raw));
    if (parsed.value !== null) {
      onChange(parsed.value);
    } else if (allowEmpty && raw.trim() === '') {
      onChange(0);
    }
  };

  const handleBlur = e => {
    setFocused(false);
    if (!edited) {
      return;
    }
    setEdited(false);
    const parsed = parseDecimalDraft(draft, min);
    if (parsed.valid && parsed.value !== null) {
      const clamped = clampDecimal(parsed.value, min, max);
      if (clamped !== value) {
        onChange(clamped);
      }
      const nextText = formatDecimalValue(clamped);
      setDraft(nextText);
      e.target.setCustomValidity(getValidityMessage(nextText));
    } else if (allowEmpty && draft.trim() === '') {
      setDraft('');
      e.target.setCustomValidity('');
    } else {
      const restored = formatDecimalValue(value);
      setDraft(restored);
      e.target.setCustomValidity(getValidityMessage(restored));
    }
  };

  const handleKeyDown = e => {
    if (e.isComposing || (e.key !== 'ArrowUp' && e.key !== 'ArrowDown')) return;
    const stepNum = toNumericBound(step);
    if (stepNum === undefined || stepNum <= 0) return;
    e.preventDefault();
    const base = resolveStepBase(displayed, value, min);
    const delta = e.key === 'ArrowUp' ? stepNum : -stepNum;
    const decimals = stepDecimals(step);
    const next = clampDecimal(Number((base + delta).toFixed(decimals)), min, max);
    onChange(next);
    const nextText = formatDecimalValue(next);
    setDraft(nextText);
    setEdited(true);
    e.target.setCustomValidity(getValidityMessage(nextText));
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
        setEdited(false);
        setDraft(formatDecimalValue(value));
      }}
      onInput={handleInput}
      onBlur={handleBlur}
      onKeyDown={handleKeyDown}
    />
  );
}
