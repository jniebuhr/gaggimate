/**
 * LibraryService.js
 *
 * Unified service for loading shots and profiles from multiple sources:
 * - GaggiMate Controller (via API)
 * - Browser Uploads (via IndexedDB)
 */

import { t } from '@lingui/core/macro';
import { parseBinaryIndex, indexToShotList } from '../../ShotHistory/parseBinaryIndex';
import { parseBinaryShot } from '../../ShotHistory/parseBinaryShot';
import { indexedDBService } from './IndexedDBService';
import { notesService } from './NotesService';
import { getProfileDisplayLabel, getShotStorageKey } from '../utils/analyzerUtils';

const HISTORY_NOTES_DEFAULTS = {
  id: '',
  rating: 0,
  beanType: '',
  doseIn: '',
  doseOut: '',
  ratio: '',
  grindSetting: '',
  balanceTaste: 'balanced',
  notes: '',
};

function round2(v) {
  if (v == null || Number.isNaN(v)) return v;
  return Math.round((v + Number.EPSILON) * 100) / 100;
}

function normalizeShotSampleForHistoryExport(sample = {}) {
  return {
    t: sample.t,
    tt: round2(sample.tt),
    ct: round2(sample.ct),
    tp: round2(sample.tp),
    cp: round2(sample.cp),
    fl: round2(sample.fl),
    tf: round2(sample.tf),
    pf: round2(sample.pf),
    vf: round2(sample.vf),
    v: round2(sample.v),
    ev: round2(sample.ev),
    pr: round2(sample.pr),
    wp: round2(sample.wp),
    systemInfo: sample.systemInfo,
    phaseNumber: sample.phaseNumber,
    phaseDisplayNumber: sample.phaseDisplayNumber,
  };
}

function normalizeNotesForHistoryExport(notes, shotId) {
  const merged = {
    ...HISTORY_NOTES_DEFAULTS,
    ...notes,
    id: String(shotId ?? notes?.id ?? ''),
  };

  return {
    id: merged.id,
    rating: merged.rating ?? 0,
    beanType: merged.beanType ?? '',
    doseIn: merged.doseIn ?? '',
    doseOut: merged.doseOut ?? '',
    ratio: merged.ratio ?? '',
    grindSetting: merged.grindSetting ?? '',
    balanceTaste: merged.balanceTaste ?? 'balanced',
    notes: merged.notes ?? '',
  };
}

function buildHistoryLikeShotExport(rawShot, listItem, notes) {
  const shotId = rawShot?.id ?? listItem?.id ?? listItem?.name ?? '';

  const base = {
    id: String(shotId),
    profile: rawShot?.profile || listItem?.profile || '',
    profileId: rawShot?.profileId || listItem?.profileId || '',
    timestamp: rawShot?.timestamp,
    duration: rawShot?.duration,
    samples: Array.isArray(rawShot?.samples)
      ? rawShot.samples.map(normalizeShotSampleForHistoryExport)
      : [],
    volume: listItem?.volume ?? rawShot?.volume ?? null,
    rating: listItem?.rating ?? null,
    incomplete: listItem?.incomplete ?? rawShot?.incomplete ?? false,
    notes: normalizeNotesForHistoryExport(notes, shotId),
    loaded: true,
    data: null,
  };

  return {
    ...base,
    ...rawShot,
    samples: base.samples,
    volume: round2(base.volume),
    rating: base.rating,
    incomplete: base.incomplete,
    notes: base.notes,
    loaded: true,
    data: null,
  };
}

const PROFILE_EXPORT_METADATA_FIELDS = [
  'id',
  'selected',
  'favorite',
  'name',
  'source',
  'uploadedAt',
  'exportName',
  'fileName',
  'profileId',
  'storageKey',
  'data',
];

function ensureJsonFilename(filename) {
  const resolvedFilename = String(filename || 'export.json');
  if (
    resolvedFilename.toLowerCase().endsWith('.json') ||
    resolvedFilename.toLowerCase().endsWith('.slog')
  ) {
    return resolvedFilename;
  }
  return `${resolvedFilename}.json`;
}

function getProfileExportFilename(profile, fallback = 'profile') {
  const label = getProfileDisplayLabel(profile, fallback);
  return ensureJsonFilename(label || fallback || 'profile');
}

function getShotExportFilename(item) {
  if (item?.exportName) return ensureJsonFilename(item.exportName);
  if (item?.id) return ensureJsonFilename(`shot-${item.id}`);
  return ensureJsonFilename(item?.storageKey || item?.fileName || item?.name || 'shot');
}

function cleanProfileForExport(profile, fallbackProfile = null) {
  const clean = { ...profile };
  if (!clean.label && fallbackProfile) {
    clean.label = getProfileDisplayLabel(fallbackProfile, '');
  }

  PROFILE_EXPORT_METADATA_FIELDS.forEach(field => {
    delete clean[field];
  });

  return clean;
}

class LibraryService {
  apiService = null;

  /**
   * Set API service reference
   * @param {ApiService} apiService
   */
  setApiService(apiService) {
    this.apiService = apiService;
  }

  /**
   * Get shots from GaggiMate controller
   * @returns {Promise<Object[]>} List of GaggiMate shots with source tag
   */
  async getGaggiMateShots() {
    try {
      const response = await fetch('/api/history/index.bin');

      if (!response.ok) {
        if (response.status === 404) {
          return [];
        }
        throw new Error(`HTTP ${response.status}`);
      }

      const arrayBuffer = await response.arrayBuffer();
      const indexData = parseBinaryIndex(arrayBuffer);
      const shotList = indexToShotList(indexData);

      // Add source tag and ensure name property exists
      return shotList.map(shot => ({
        ...shot,
        name: shot.profile || shot.id || 'Unknown', // Display Name for UI (e.g. "Turbo Bloom")
        exportName: `shot-${shot.id}.json`, // Real Filename for Export (e.g. "shot-1701234.json")
        source: 'gaggimate',
      }));
    } catch (error) {
      console.error('Failed to load GaggiMate shots:', error);
      return [];
    }
  }

  /**
   * Get shots from browser uploads
   * @returns {Promise<Object[]>} List of browser shots with source tag
   */
  async getBrowserShots() {
    try {
      const shots = await Promise.resolve(indexedDBService.getAllShots());
      return shots.map(shot => ({
        ...shot,
        storageKey: shot.storageKey || shot.name || String(shot.id || ''),
      }));
    } catch (error) {
      console.error('Failed to load browser shots:', error);
      return [];
    }
  }

  /**
   * Get merged shot list from all sources
   * @param {string} sourceFilter - 'both', 'gaggimate', or 'browser'
   * @returns {Promise<Object[]>} Filtered and merged shot list
   */
  async getAllShots(sourceFilter = 'both') {
    const promises = [];

    // Load from selected sources
    if (sourceFilter === 'both' || sourceFilter === 'gaggimate') {
      promises.push(this.getGaggiMateShots());
    }
    if (sourceFilter === 'both' || sourceFilter === 'browser') {
      promises.push(this.getBrowserShots());
    }

    const results = await Promise.all(promises);
    const merged = results.flat();

    // Sort by timestamp (newest first)
    return merged.sort((a, b) => b.timestamp - a.timestamp);
  }

  /**
   * Get profiles from GaggiMate controller
   * @returns {Promise<Object[]>} List of GaggiMate profiles with source tag
   */
  async getGaggiMateProfiles() {
    if (this.apiService?.socket?.readyState !== WebSocket.OPEN) {
      return [];
    }

    try {
      const response = await this.apiService.request({
        tp: 'req:profiles:list',
      });

      if (!response.profiles) {
        return [];
      }

      // Add source tag and preserve the API id for req:profiles:load.
      return response.profiles.map(profile => ({
        ...profile,
        exportName: getProfileExportFilename(profile),
        profileId: profile.id, // Keep real API id for req:profiles:load
        label: profile.label,
        source: 'gaggimate',
      }));
    } catch (error) {
      console.error('Failed to load GaggiMate profiles:', error);
      return [];
    }
  }

  /**
   * Get profiles from browser uploads
   * @returns {Promise<Object[]>} List of browser profiles with source tag
   */
  async getBrowserProfiles() {
    try {
      return await Promise.resolve(indexedDBService.getAllProfiles());
    } catch (error) {
      console.error('Failed to load browser profiles:', error);
      return [];
    }
  }

  /**
   * Get merged profile list from all sources
   * @param {string} sourceFilter - 'both', 'gaggimate', or 'browser'
   * @returns {Promise<Object[]>} Filtered and merged profile list
   */
  async getAllProfiles(sourceFilter = 'both') {
    const promises = [];

    if (sourceFilter === 'both' || sourceFilter === 'gaggimate') {
      promises.push(this.getGaggiMateProfiles());
    }
    if (sourceFilter === 'both' || sourceFilter === 'browser') {
      promises.push(this.getBrowserProfiles());
    }

    const results = await Promise.all(promises);
    const merged = results.flat();

    return merged.sort((a, b) =>
      getProfileDisplayLabel(a, '').localeCompare(getProfileDisplayLabel(b, '')),
    );
  }

  /**
   * Load full shot data
   * @param {string} id - Shot ID
   * @param {string} source - 'gaggimate' or 'browser'
   * @param {{ signal?: AbortSignal }} options - Optional request controls for GaggiMate fetches
   * @returns {Promise<Object>} Full shot data with samples
   */
  async loadShot(id, source, { signal } = {}) {
    const idStr = String(id);

    if (source === 'gaggimate') {
      const paddedId = idStr.padStart(6, '0');
      const response = await fetch(`/api/history/${paddedId}.slog`, { signal });

      if (!response.ok) {
        const status = response.status;
        throw new Error(t`Failed to load shot ${idStr}: HTTP ${status}`);
      }

      const arrayBuffer = await response.arrayBuffer();
      const shot = parseBinaryShot(arrayBuffer, idStr);
      shot.source = 'gaggimate';
      return shot;
    }
    const shot = await indexedDBService.getShot(idStr);
    if (!shot) {
      throw new Error(t`Shot ${idStr} not found in browser storage`);
    }
    shot.storageKey = shot.storageKey || shot.name || idStr;
    shot.source = shot.source || 'browser';
    return shot;
  }

  /**
   * Load full profile data
   * @param {string} nameOrId - Profile name/ID (for GM: use label)
   * @param {string} source - 'gaggimate' or 'browser'
   * @returns {Promise<Object>} Full profile data
   */
  async loadProfile(nameOrId, source) {
    if (source === 'gaggimate') {
      if (this.apiService?.socket?.readyState !== WebSocket.OPEN) {
        throw new Error(t`WebSocket not connected`);
      }

      const response = await this.apiService.request({
        tp: 'req:profiles:load',
        id: nameOrId,
      });

      if (!response.profile) {
        throw new Error(t`Profile ${nameOrId} not found`);
      }

      return {
        ...response.profile,
        source: 'gaggimate',
      };
    }
    const profile = await indexedDBService.getProfile(nameOrId);
    if (!profile) {
      throw new Error(t`Profile ${nameOrId} not found in browser storage`);
    }
    return profile;
  }

  /**
   * PREPARE EXPORT DATA
   * Fetches the original data and cleans it for export.
   * @param {Object} item - The library item (shot or profile)
   * @param {boolean} isShot - True if item is a shot
   * @returns {Promise<{ exportData: Object, filename: string }>} Export payload and filename
   */
  async exportItem(item, isShot) {
    let exportData = null;
    let filename = isShot
      ? getShotExportFilename(item)
      : ensureJsonFilename(item.exportName || item.name || item.id || 'export.json');

    if (item.source === 'gaggimate') {
      if (isShot) {
        // SHOT EXPORT (GM):
        // We MUST load the full shot because the list item only has summary data.
        // Use the 'id' (timestamp) to load, ignoring the 'name' (profile name).
        const loadId = item.id;
        if (!loadId) throw new Error(t`Shot ID missing for export`);

        const fullShot = await this.loadShot(loadId, 'gaggimate');
        delete fullShot.source;

        const notes = await notesService.loadNotes(loadId, 'gaggimate');
        exportData = buildHistoryLikeShotExport(fullShot, item, notes);
      } else {
        // PROFILE EXPORT (GM):
        // Load fresh from controller using the hidden profileId
        const loadId = item.profileId || item.id;
        if (!loadId) throw new Error(t`Profile ID missing for export`);

        const raw = await this.loadProfile(loadId, 'gaggimate');
        filename = getProfileExportFilename(
          raw,
          item.label || item.name || item.fileName || item.exportName || item.id || 'profile',
        );
        exportData = cleanProfileForExport(raw, item);
      }
    } else if (isShot) {
      // BROWSER EXPORT:
      // Just clean up our internal tags
      const exportShot = { ...(item.data || item) };
      delete exportShot.source;
      delete exportShot.uploadedAt;

      const shotNotesKey = getShotStorageKey(item);
      const notes = await notesService.loadNotes(shotNotesKey, 'browser');
      exportData = buildHistoryLikeShotExport(exportShot, item, notes);
    } else {
      const rawProfile = item.data || item;
      filename = getProfileExportFilename(
        rawProfile,
        item.label || item.name || item.fileName || item.exportName || item.id || 'profile',
      );
      exportData = cleanProfileForExport(rawProfile, item);
    }

    // Return raw object
    // The UI helper 'downloadJson' will handle stringify and blob creation.
    return { exportData, filename };
  }

  /**
   * Delete a shot
   * @param {string} id - Shot ID
   * @param {string} source - 'gaggimate' or 'browser'
   */
  async deleteShot(id, source) {
    if (source === 'gaggimate') {
      if (!this.apiService) throw new Error('ApiService not set');
      const response = await this.apiService.request({ tp: 'req:history:delete', id });
      if (response?.error) throw new Error(response.error);
    } else {
      await indexedDBService.deleteShot(id);
      await indexedDBService.deleteNotes(String(id));
    }
  }

  /**
   * Delete a profile
   * @param {string} id - Profile ID (gaggimate: internal API id, browser: name)
   * @param {string} source - 'gaggimate' or 'browser'
   */
  async deleteProfile(id, source) {
    if (source === 'gaggimate') {
      if (!this.apiService) throw new Error('ApiService not set');
      await this.apiService.request({ tp: 'req:profiles:delete', id });
    } else {
      await indexedDBService.deleteProfile(id);
    }
  }

  /**
   * Get storage statistics
   * @returns {Promise<Object>} Stats from all sources
   */
  async getStats() {
    const [gmShots, browserShots, gmProfiles, browserProfiles] = await Promise.all([
      this.getGaggiMateShots(),
      this.getBrowserShots(),
      this.getGaggiMateProfiles(),
      this.getBrowserProfiles(),
    ]);

    return {
      gaggimate: {
        shots: gmShots.length,
        profiles: gmProfiles.length,
      },
      browser: {
        shots: browserShots.length,
        profiles: browserProfiles.length,
      },
      total: {
        shots: gmShots.length + browserShots.length,
        profiles: gmProfiles.length + browserProfiles.length,
      },
    };
  }
}

export const libraryService = new LibraryService();
