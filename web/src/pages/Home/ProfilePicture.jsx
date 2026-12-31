import { useEffect, useState } from 'preact/hooks';
import { effect } from '@preact/signals';
import PropTypes from 'prop-types';
import { machine } from '../../services/ApiService.js';
import { clearProfilePictures, loadProfilePicture } from '../../utils/profileImage.js';

// Another machine may answer after a reconnect
effect(() => {
  if (!machine.value.connected) clearProfilePictures();
});

// Data URL of a profile's picture; pictures only exist on machines with an SD card.
export function useProfilePicture(id) {
  const [picture, setPicture] = useState(null);
  const available = machine.value.connected && !!machine.value.capabilities.sdCard;

  useEffect(() => {
    if (!available || !id) return;
    let cancelled = false;
    loadProfilePicture(id)
      .then(src => !cancelled && setPicture({ id, src }))
      .catch(() => {});
    return () => {
      cancelled = true;
    };
  }, [id, available]);

  return picture?.id === id ? picture?.src : null;
}

export function ProfilePicture({ src, className }) {
  if (!src) return null;
  return <img src={src} alt='' className={`shrink-0 object-cover ${className}`} />;
}

ProfilePicture.propTypes = {
  src: PropTypes.string,
  className: PropTypes.string,
};
