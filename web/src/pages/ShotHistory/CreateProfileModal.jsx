import { useContext, useEffect, useId, useMemo, useState } from 'preact/hooks';
import { Plural, Trans, useLingui } from '@lingui/react/macro';
import { ExtendedProfileChart } from '../../components/ExtendedProfileChart.jsx';
import { Spinner } from '../../components/Spinner.jsx';
import { ApiServiceContext } from '../../services/ApiService.js';
import { useProfileList } from '../../services/hooks.js';
import { shotToProfiles } from './shotToProfile.js';

export default function CreateProfileModal({ shot, onLoad, onClose }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const { invalidate: invalidateProfiles } = useProfileList();
  const id = useId();
  const [label, setLabel] = useState(`${shot.profile} #${shot.id}`);
  const [description, setDescription] = useState('');
  const [detail, setDetail] = useState(null); // null = the suggested level
  const [loadDone, setLoadDone] = useState(false);
  const [saving, setSaving] = useState(false);
  const [saveFailed, setSaveFailed] = useState(false);
  const [savedId, setSavedId] = useState(null);

  useEffect(() => {
    if (!shot.loaded) onLoad(shot.id).finally(() => setLoadDone(true));
  }, []);

  useEffect(() => {
    const onKeyDown = event => {
      if (event.key === 'Escape' && !saving) onClose();
    };
    document.addEventListener('keydown', onKeyDown);
    return () => document.removeEventListener('keydown', onKeyDown);
  }, [saving, onClose]);

  const result = useMemo(() => (shot.loaded ? shotToProfiles(shot) : null), [shot]);
  const level = detail ?? result?.suggested;
  const profile = result?.profiles[level];

  const onSave = async event => {
    event.preventDefault();
    setSaving(true);
    setSaveFailed(false);
    try {
      const response = await apiService.request({
        tp: 'req:profiles:save',
        profile: { ...profile, label: label.trim(), description },
      });
      if (response?.error) throw new Error(response.error);
      setSavedId(response.profile.id);
      await invalidateProfiles();
    } catch (error) {
      console.error('Failed to save profile:', error);
      setSaveFailed(true);
    } finally {
      setSaving(false);
    }
  };

  let content;
  if (savedId) {
    content = (
      <>
        <p>
          <Trans>The profile was saved.</Trans>
        </p>
        <div className='flex justify-end gap-2'>
          <button type='button' className='btn btn-outline' onClick={onClose}>
            <Trans>Close</Trans>
          </button>
          <a href={`/profiles/${savedId}`} className='btn btn-primary'>
            <Trans>Open profile</Trans>
          </a>
        </div>
      </>
    );
  } else if (!profile) {
    content =
      shot.loaded || loadDone ? (
        <p>
          <Trans>Could not create a profile from this shot.</Trans>
        </p>
      ) : (
        <div className='flex justify-center py-16'>
          <Spinner size={8} />
        </div>
      );
  } else {
    content = (
      <form onSubmit={onSave} className='space-y-4'>
        <div>
          <label htmlFor={`${id}-label`} className='mb-1 block text-sm font-medium'>
            <Trans>Name</Trans>
          </label>
          <input
            id={`${id}-label`}
            className='input input-bordered w-full'
            value={label}
            onInput={e => setLabel(e.target.value)}
            pattern='.*\S.*'
            required
          />
        </div>
        <div>
          <label htmlFor={`${id}-description`} className='mb-1 block text-sm font-medium'>
            <Trans>Description</Trans>
          </label>
          <textarea
            id={`${id}-description`}
            className='textarea textarea-bordered w-full'
            rows={2}
            value={description}
            onInput={e => setDescription(e.target.value)}
          />
        </div>
        {result.profiles.length > 1 && (
          <div>
            <div className='mb-1 flex justify-between text-sm'>
              <label htmlFor={`${id}-detail`} className='font-medium'>
                <Trans>Detail</Trans>
              </label>
              <span className='text-base-content/70'>
                <Plural value={profile.phases.length} one='# phase' other='# phases' />
              </span>
            </div>
            <input
              id={`${id}-detail`}
              type='range'
              className='range range-primary range-sm w-full'
              min={0}
              max={result.profiles.length - 1}
              value={level}
              onInput={e => setDetail(Number(e.target.value))}
            />
          </div>
        )}
        <div>
          <ExtendedProfileChart
            data={profile}
            recorded={result.recorded}
            className='h-64 max-h-64 w-full'
          />
          <p className='text-base-content/60 text-xs'>
            <Trans>The thin lines show the targets of the manual shot.</Trans>
          </p>
        </div>
        {saveFailed && (
          <p className='text-error text-sm' role='alert'>
            <Trans>Could not save the profile.</Trans>
          </p>
        )}
        <div className='flex justify-end gap-2'>
          <button type='button' className='btn btn-outline' onClick={onClose} disabled={saving}>
            <Trans>Cancel</Trans>
          </button>
          <button type='submit' className='btn btn-primary gap-2' disabled={saving}>
            <Trans>Save</Trans>
            {saving && <Spinner size={4} />}
          </button>
        </div>
      </form>
    );
  }

  return (
    <div className='fixed inset-0 z-50 flex items-center justify-center bg-black/50 p-4'>
      <dialog
        open
        aria-modal='true'
        aria-labelledby={`${id}-title`}
        className='bg-base-100 text-base-content static m-0 max-h-[90vh] w-full max-w-2xl space-y-4 overflow-y-auto rounded-lg border-none p-6 shadow-xl'
      >
        <div className='flex items-center justify-between'>
          <h3 id={`${id}-title`} className='text-lg font-semibold'>
            <Trans>Create profile from this shot</Trans>
          </h3>
          {!saving && (
            <button
              type='button'
              onClick={onClose}
              className='text-base-content/60 hover:text-base-content cursor-pointer'
              aria-label={t`Close`}
            >
              ✕
            </button>
          )}
        </div>
        {content}
      </dialog>
    </div>
  );
}
