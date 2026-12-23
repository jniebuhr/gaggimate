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
  const [saving, setSaving] = useState(false);
  const { params } = useRoute();
  const [data, setData] = useState(null);
  // Unsaved edits. A reconnect must not load the profile again over them.
  const edited = useRef(false);
  const edit = data => {
    edited.current = true;
    setData(data);
  };
  // The last try to save a new profile: its label, and the ids the machine had before it.
  const creation = useRef(null);
  useEffect(() => {
    edited.current = false;
    creation.current = null;
  }, [params.id]);
  useEffect(() => {
    async function fetchData() {
      if (edited.current) return;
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
        if (edited.current) return;
        setData({
          ...response.profile,
          phases: Array.isArray(response.profile?.phases) ? response.profile.phases : [],
        });
        setLoading(false);
      }
    }
    fetchData();
  }, [params.id, setData, connected.value, apiService]);
  const onSave = useCallback(
    async data => {
      setSaving(true);
      console.log(data);
      let response;
      try {
        if (!data.id) {
          // The machine assigns the id. If its reply to an earlier try was lost, the profile may exist already: save over
          // it instead of creating a second one.
          const { profiles } = await apiService.request({ tp: 'req:profiles:list', minimal: true });
          const last = creation.current;
          const created =
            last && profiles.find(p => p.label === last.label && !last.ids.includes(p.id));
          if (created) {
            data = { ...data, id: created.id };
            setData(current => ({ ...current, id: created.id }));
          } else {
            creation.current = { label: data.label, ids: profiles.map(p => p.id) };
          }
        }
        response = await apiService.request({ tp: 'req:profiles:save', profile: data });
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
