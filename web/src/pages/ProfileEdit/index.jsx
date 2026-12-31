import { useLocation, useRoute } from 'preact-iso';
import { useCallback, useEffect, useRef, useState, useContext } from 'preact/hooks';
import {
  CategoryScale,
  Chart,
  Filler,
  Legend,
  LinearScale,
  LineController,
  LineElement,
  PointElement,
  TimeScale,
} from 'chart.js';
import { ProfileTypeSelection } from './ProfileTypeSelection.jsx';
import { StandardProfileForm } from './StandardProfileForm.jsx';
import { ApiServiceContext, machine } from '../../services/ApiService.js';
import { useProfileList } from '../../services/hooks.js';
import uuidv4 from '../../utils/uuid.js';
import { computed } from '@preact/signals';
import { Spinner } from '../../components/Spinner.jsx';
import { ExtendedProfileForm } from './ExtendedProfileForm.jsx';
import { Trans, useLingui } from '@lingui/react/macro';

Chart.register(
  LineController,
  TimeScale,
  LinearScale,
  CategoryScale,
  PointElement,
  LineElement,
  Filler,
  Legend,
);

const connected = computed(() => machine.value.connected);
const pressureAvailable = computed(() => machine.value.capabilities.pressure);

export function ProfileEdit() {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const { invalidate: invalidateProfiles } = useProfileList();
  const location = useLocation();
  const [loading, setLoading] = useState(true);
  const [loadFailed, setLoadFailed] = useState(false);
  const [loadAttempt, setLoadAttempt] = useState(0); // Retry loads again
  const [saving, setSaving] = useState(false);
  const { params } = useRoute();
  const [data, setData] = useState(null);
  // Unsaved edits. A reconnect must not load the profile again over them.
  const edited = useRef(false);
  const edit = data => {
    edited.current = true;
    setData(data);
  };
  // The id a new profile is saved under. It stays the same until the save succeeds, so that saving again after a lost
  // reply replaces the profile instead of creating a second one. The shot log cuts ids off after 31 characters.
  const newId = useRef(null);
  useEffect(() => {
    edited.current = false;
    newId.current = uuidv4().replaceAll('-', '').slice(0, 10);
  }, [params.id]);
  useEffect(() => {
    let cancelled = false; // a late reply must not replace what a newer load shows
    async function fetchData() {
      if (edited.current) return;
      setLoadFailed(false);
      if (params.id === 'new') {
        setData({
          label: 'New Profile',
          description: '',
          temperature: 93,
          phases: [
            {
              name: 'Pump',
              phase: 'preinfusion',
              valve: 1,
              pump: 100,
              duration: 3,
              transition: {
                type: 'instant',
                duration: 0,
                adaptive: true,
              },
              targets: [],
            },
            {
              name: 'Bloom',
              phase: 'preinfusion',
              valve: 1,
              pump: 0,
              duration: 5,
              transition: {
                type: 'instant',
                duration: 0,
                adaptive: true,
              },
              targets: [],
            },
            {
              name: 'Pump',
              phase: 'brew',
              valve: 1,
              pump: 100,
              duration: 20,
              targets: [
                {
                  type: 'volumetric',
                  value: 36,
                },
              ],
              transition: {
                type: 'instant',
                duration: 0,
                adaptive: true,
              },
            },
          ],
        });
        setLoading(false);
      } else if (connected.value) {
        const response = await apiService.request({ tp: 'req:profiles:load', id: params.id });
        if (cancelled || edited.current) return;
        if (response.error) throw new Error(response.error);
        setData({
          ...response.profile,
          phases: Array.isArray(response.profile?.phases) ? response.profile.phases : [],
        });
        setLoading(false);
      }
    }
    fetchData().catch(error => {
      if (cancelled) return;
      console.error('Failed to load profile:', error);
      setLoadFailed(true);
    });
    return () => {
      cancelled = true;
    };
  }, [params.id, setData, connected.value, apiService, loadAttempt]);
  const onSave = useCallback(
    async data => {
      setSaving(true);
      console.log(data);
      const id = data.id || newId.current; // Another profile may be opened before the reply arrives.
      let response;
      try {
        response = await apiService.request({
          tp: 'req:profiles:save',
          profile: { ...data, id },
        });
        if (!data.id && !response?.error) {
          // The machine only favorites a new profile by itself when it picks the id
          await apiService.request({ tp: 'req:profiles:favorite', id });
        }
      } catch (error) {
        // No connection: let the user save again once it is back
        console.error('Failed to save profile:', error);
        setSaving(false);
        return;
      }
      if (response?.error) {
        // Rejected by the machine: keep the form as the user left it and stay on the page
        setSaving(false);
        return;
      }
      setData(response.profile);
      await invalidateProfiles();
      setSaving(false);
      location.route('/profiles');
    },
    [apiService, params.id, location, invalidateProfiles],
  );
  const onConvert = () => edit({ ...data, type: 'pro' });

  const label = data?.label;

  // A failed reload keeps an already loaded profile on screen.
  if (loadFailed && loading) {
    return (
      <div className='alert alert-error flex justify-between'>
        <Trans>Could not load the saved profile.</Trans>
        <button type='button' className='btn btn-sm' onClick={() => setLoadAttempt(n => n + 1)}>
          <Trans>Retry</Trans>
        </button>
      </div>
    );
  }

  if (loading) {
    return (
      <div className='flex w-full flex-row items-center justify-center py-16'>
        <Spinner size={8} />
      </div>
    );
  }

  return (
    <>
      <div className='mb-4 flex flex-row items-center gap-2'>
        <h2 className='flex-grow text-2xl font-bold sm:text-3xl'>
          {params.id === 'new' ? t`Create Profile` : t`Edit ${label}`}
        </h2>
        {data?.type === 'standard' && pressureAvailable.value && (
          <button
            onClick={() => onConvert()}
            className='btn'
            title={t`Convert to Pro`}
            aria-label={t`Convert to Pro`}
          >
            <Trans>Convert to Pro</Trans>
          </button>
        )}
      </div>

      {!data?.type && <ProfileTypeSelection onSelect={type => edit({ ...data, type })} />}
      {data?.type === 'standard' && (
        <StandardProfileForm
          data={data}
          onChange={edit}
          onSave={onSave}
          saving={saving}
          pressureAvailable={pressureAvailable.value}
        />
      )}
      {data?.type === 'pro' && (
        <ExtendedProfileForm
          key={data.id ?? params.id}
          data={data}
          onChange={edit}
          onSave={onSave}
          saving={saving}
          pressureAvailable={pressureAvailable.value}
        />
      )}
    </>
  );
}
