import { useCallback, useEffect, useMemo, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { ACCEPTED_IMAGE_TYPES, isGif } from '../../utils/profileImage.js';
import {
  deleteStandbyLogo,
  fetchStandbyLogo,
  imageToLogo,
  logoToDataUrl,
  uploadStandbyLogo,
} from '../../utils/standbyLogo.js';

const SCREEN_SIZE = 480;
// Background and text color of the display themes: dark, light
const THEMES = [
  { background: '#131313', color: [250, 250, 250] },
  { background: '#fafafa', color: [19, 19, 19] },
];

export function StandbyLogoUpload({ themeMode }) {
  const { t } = useLingui();
  const [logo, setLogo] = useState(null);
  const [source, setSource] = useState(null); // the picked file, kept so it can be inverted
  const [inverted, setInverted] = useState(false);
  const [busy, setBusy] = useState(true); // starts by loading the current logo
  const [loadFailed, setLoadFailed] = useState(false);
  const [error, setError] = useState('');
  const inputRef = useRef(null);
  const theme = THEMES[Number(themeMode)] ?? THEMES[0];
  const preview = useMemo(() => logo && logoToDataUrl(logo, theme.color), [logo, theme]);

  // One operation at a time: every control is disabled while busy.
  const run = useCallback(async operation => {
    setBusy(true);
    setError('');
    try {
      await operation();
      setLoadFailed(false);
    } catch (err) {
      setError(err.message);
    } finally {
      setBusy(false);
    }
  }, []);

  const load = useCallback(
    () =>
      run(async () => {
        try {
          setLogo(await fetchStandbyLogo());
        } catch {
          setLoadFailed(true);
          throw new Error(t`Could not load the current logo.`);
        }
      }),
    [run, t],
  );

  useEffect(() => {
    load();
    // Only once: a language change must not reload the logo.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const apply = useCallback(async (file, invert) => {
    const converted = await imageToLogo(file, invert);
    await uploadStandbyLogo(converted);
    setLogo(converted);
    setSource(file);
    setInverted(invert);
  }, []);

  const onFile = useCallback(
    e => {
      const file = e.target.files?.[0];
      e.target.value = '';
      if (!file) return;
      run(async () => {
        if ((await isGif(file, file.name)) || !ACCEPTED_IMAGE_TYPES.includes(file.type)) {
          throw new Error(t`Unsupported file type. Please use PNG, JPEG, WebP or BMP.`);
        }
        await apply(file, false);
      });
    },
    [apply, run, t],
  );

  const onRemove = useCallback(
    () =>
      run(async () => {
        await deleteStandbyLogo();
        setLogo(null);
        setSource(null);
      }),
    [run],
  );

  return (
    <div className='form-control'>
      <label htmlFor='standby-logo' className='mb-2 block text-sm font-medium'>
        <Trans>Standby Logo</Trans>
      </label>
      <div className='flex flex-row items-start gap-4'>
        <div
          className='border-base-content/20 flex h-32 w-32 shrink-0 items-center justify-center overflow-hidden rounded-full border'
          style={{ background: theme.background }}
        >
          {preview ? (
            <img
              src={preview}
              alt={t`Standby logo`}
              style={{ width: `${(logo.width / SCREEN_SIZE) * 100}%` }}
            />
          ) : (
            <span className='text-xs' style={{ color: `rgb(${theme.color.join(' ')})` }}>
              GaggiMate
            </span>
          )}
        </div>
        <div className='flex min-w-0 flex-col gap-2'>
          <div className='flex flex-row flex-wrap gap-2'>
            <input
              ref={inputRef}
              id='standby-logo'
              type='file'
              accept={ACCEPTED_IMAGE_TYPES.join(',')}
              className='hidden'
              disabled={busy}
              onChange={onFile}
            />
            <button
              type='button'
              className='btn btn-sm'
              disabled={busy}
              onClick={() => inputRef.current?.click()}
            >
              {logo ? t`Replace image` : t`Upload image`}
            </button>
            {loadFailed && (
              <button type='button' className='btn btn-sm' disabled={busy} onClick={load}>
                <Trans>Try again</Trans>
              </button>
            )}
            {source && (
              <button
                type='button'
                className='btn btn-sm'
                disabled={busy}
                aria-pressed={inverted}
                onClick={() => run(() => apply(source, !inverted))}
              >
                <Trans>Invert</Trans>
              </button>
            )}
            {logo && (
              <button
                type='button'
                className='btn btn-sm btn-ghost'
                disabled={busy}
                onClick={onRemove}
              >
                <Trans>Restore default</Trans>
              </button>
            )}
          </div>
          <p className='text-xs opacity-70'>
            <Trans>
              PNG, JPEG, WebP or BMP. The logo is shown in one color that follows the display theme.
              Simple shapes on a transparent or plain background work best. Changes apply right
              away.
            </Trans>
          </p>
          {error && (
            <p className='text-error text-xs' role='alert'>
              {error}
            </p>
          )}
        </div>
      </div>
    </div>
  );
}
