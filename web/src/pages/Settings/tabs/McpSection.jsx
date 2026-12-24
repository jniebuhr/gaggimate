import { useEffect, useRef, useState } from 'preact/hooks';
import clipboardCopy from 'clipboard-copy';
import { useLingui } from '@lingui/react/macro';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faEye } from '@fortawesome/free-solid-svg-icons/faEye';
import { faEyeSlash } from '@fortawesome/free-solid-svg-icons/faEyeSlash';
import { faRotate } from '@fortawesome/free-solid-svg-icons/faRotate';
import { faCopy } from '@fortawesome/free-solid-svg-icons/faCopy';
import { isApp } from '../../../app/platform.js';
import { activeMachine } from '../../../app/machines.js';
import { Tooltip } from '../../../components/Tooltip.jsx';

async function requestConfig(options) {
  const res = await fetch('/api/mcp', { cache: 'no-store', redirect: 'error', ...options });
  if (!res.ok) throw new Error('MCP configuration request failed');
  return res.json();
}

function CopyField({ id, label, value, getToken, onToggle, onRotate }) {
  const { t } = useLingui();
  const field = useRef(null);
  const masked = getToken && !value;
  const [feedback, setFeedback] = useState('');
  useEffect(() => setFeedback(''), [value]);

  async function copy() {
    const text = masked ? await getToken() : value;
    if (!text || !field.current) return;
    try {
      await clipboardCopy(text);
      setFeedback('copied');
    } catch {
      if (!masked && field.current) window.getSelection()?.selectAllChildren(field.current);
      setFeedback('manual');
    }
  }

  return (
    <div className='flex w-full min-w-0 flex-wrap items-center gap-2'>
      <code
        ref={field}
        id={id}
        className='input input-bordered h-auto min-h-10 min-w-0 flex-1 cursor-default py-2 font-mono break-all whitespace-normal'
      >
        {masked ? '••••••••••••••••' : value}
      </code>
      {getToken && (
        <>
          <button
            type='button'
            className='btn btn-sm btn-ghost hover:text-primary'
            aria-label={masked ? t`Show token` : t`Hide token`}
            aria-controls={id}
            onClick={onToggle}
          >
            <FontAwesomeIcon icon={masked ? faEye : faEyeSlash} />
          </button>
          <Tooltip content={t`Rotate token`}>
            <button
              type='button'
              className='btn btn-sm btn-ghost hover:text-primary'
              aria-label={t`Rotate token`}
              onClick={onRotate}
            >
              <FontAwesomeIcon icon={faRotate} />
            </button>
          </Tooltip>
        </>
      )}
      <Tooltip content={label}>
        <button
          type='button'
          className='btn btn-sm btn-ghost text-success'
          aria-label={label}
          onClick={copy}
        >
          <FontAwesomeIcon icon={faCopy} />
        </button>
      </Tooltip>
      <output className='sr-only'>{feedback === 'copied' && t`Copied.`}</output>
      {feedback === 'manual' && (
        <output className='w-full text-sm'>
          {masked ? t`Show the token to copy it manually.` : t`Copy the selected text manually.`}
        </output>
      )}
    </div>
  );
}

export function McpSection({ disabled }) {
  const { t } = useLingui();
  const [state, setState] = useState(null);
  const [busy, setBusy] = useState(false);
  const [token, setToken] = useState('');
  const [error, setError] = useState(false);
  let origin = location.origin;
  if (isApp) {
    const host = activeMachine.value?.host;
    origin = host ? `http://${host}` : null;
  }
  const { enabled, writes } = state ?? {};

  async function configure(action) {
    setBusy(true);
    setError(false);
    try {
      const next = await requestConfig({
        method: 'POST',
        headers: { 'X-MCP-Action': action },
      });
      if (action === 'reveal') {
        if (!next.token) throw new Error('Missing MCP token');
        return next.token;
      }
      setState(next);
      if (action === 'rotate' || !next.enabled) setToken('');
    } catch {
      setError(true);
    } finally {
      setBusy(false);
    }
  }
  useEffect(() => {
    const controller = new AbortController();
    requestConfig({ signal: controller.signal })
      .then(setState)
      .catch(() => {
        if (!controller.signal.aborted) setError(true);
      });
    return () => controller.abort();
  }, []);
  return (
    <fieldset className='bg-base-200 min-w-0 rounded-lg p-4' disabled={disabled || busy || !state}>
      <div className='flex items-center justify-between gap-3'>
        <h3 className='text-xl font-medium'>MCP</h3>
        <button
          type='button'
          role='switch'
          aria-label='MCP'
          aria-checked={!!enabled}
          className='toggle toggle-primary'
          onClick={() => configure(enabled ? 'disable' : 'enable')}
        />
      </div>
      {error && (
        <p
          className='text-error mt-3'
          role='alert'
        >{t`Check the machine state and reload the page.`}</p>
      )}
      {enabled && (
        <div className='border-base-300 mt-3 space-y-4 border-t pt-3'>
          <div>
            <span className='mb-2 block text-sm font-medium'>URL</span>
            {origin && <CopyField id='mcp-url' label={t`Copy URL`} value={`${origin}/mcp`} />}
          </div>
          <div>
            <span className='mb-2 block text-sm font-medium'>Token</span>
            <CopyField
              id='mcp-token'
              label={t`Copy token`}
              value={token}
              getToken={() => configure('reveal')}
              onToggle={async () => {
                setToken(token ? '' : (await configure('reveal')) || '');
              }}
              onRotate={async () => {
                if (
                  window.confirm(
                    t`Rotate token? Existing clients will lose access and write access will be disabled.`,
                  )
                )
                  await configure('rotate');
              }}
            />
          </div>
          <div className='border-base-300 border-t pt-3'>
            <label className='flex items-center justify-between gap-3'>
              <span className='font-medium'>{t`Allow write access`}</span>
              <button
                type='button'
                role='switch'
                aria-label={t`Allow write access`}
                className='toggle toggle-primary shrink-0'
                aria-checked={!!writes}
                onClick={() => configure(writes ? 'lock' : 'unlock')}
              />
            </label>
          </div>
        </div>
      )}
    </fieldset>
  );
}
