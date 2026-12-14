import { archiveMode } from './archiveMode';
import axios from 'axios';
import Dexie from 'dexie';
import store from '@/store';
// import pkg from "../../package.json";

const db = new Dexie('yesplaymusic');

// Keep audio out of size, eviction and download-state queries.
db.version(5)
  .stores({ trackMeta: '&id, createTime' })
  .upgrade(async tx => {
    const rows = [];
    await tx.table('trackSources').each(track => {
      rows.push({
        id: track.id,
        bytes: track.source?.byteLength || track.source?.size || 0,
        requestedLevel: track.requestedLevel,
        createTime: track.createTime || 0,
      });
    });
    await tx.table('trackMeta').bulkPut(rows);
  });

db.version(4).stores({
  trackDetail: '&id, updateTime',
  lyric: '&id, updateTime',
  album: '&id, updateTime',
});

db.version(3)
  .stores({
    trackSources: '&id, createTime',
  })
  .upgrade(tx =>
    tx
      .table('trackSources')
      .toCollection()
      .modify(
        track => !track.createTime && (track.createTime = new Date().getTime())
      )
  );

db.version(1).stores({
  trackSources: '&id',
});

// 等待 settings 可用
async function waitForSettingsReady(timeoutMs = 5000) {
  const interval = 100;
  const maxTries = Math.ceil(timeoutMs / interval);
  let tries = 0;
  while (
    (store.state == null ||
      store.state.settings == null ||
      store.state.settings.cacheLimit === undefined) &&
    tries < maxTries
  ) {
    await new Promise(resolve => setTimeout(resolve, interval));
    tries++;
  }
  return store.state && store.state.settings;
}

// 初始化现有缓存总大小，确保应用启动时能正确判断并清理超限缓存
async function initTracksCacheBytes() {
  if (!process.env.IS_ELECTRON) return;
  try {
    await waitForSettingsReady();
    await deleteExcessCache();
  } catch (err) {
    console.debug('[debug][db.js] initTracksCacheBytes failed', err);
  }
}

// 模块加载时触发初始化
initTracksCacheBytes();

async function deleteExcessCache() {
  const limit = Number(store.state.settings.cacheLimit) * 1024 * 1024;
  if (archiveMode() || !limit) return;
  try {
    await db.transaction('rw', db.trackSources, db.trackMeta, async () => {
      const rows = await db.trackMeta.orderBy('createTime').toArray();
      let used = rows.reduce((sum, row) => sum + row.bytes, 0);
      if (used <= limit) return;
      const pinned = new Set(
        JSON.parse(localStorage.getItem('preserved-audio') || '[]')
      );
      const ids = [];
      for (const row of rows) {
        if (pinned.has(String(row.id))) continue;
        ids.push(row.id);
        used -= row.bytes;
        if (used <= limit) break;
      }
      await db.trackSources.bulkDelete(ids);
      await db.trackMeta.bulkDelete(ids);
    });
  } catch (error) {
    console.debug('[cache] eviction failed', error);
  }
}

export function cacheTrackSource(
  trackInfo,
  url,
  bitRate,
  from = 'netease',
  options = {}
) {
  if (!process.env.IS_ELECTRON) return;
  const name = trackInfo.name;
  const artist =
    (trackInfo.ar && trackInfo.ar[0]?.name) ||
    (trackInfo.artists && trackInfo.artists[0]?.name) ||
    'Unknown';
  return axios
    .get(url, {
      responseType: options.manual ? 'arraybuffer' : 'blob',
      signal: options.signal,
      timeout: 180000,
      onDownloadProgress: options.onDownloadProgress,
    })
    .then(async response => {
      if (options.current && !options.current())
        throw new Error('账号已切换或任务已停止');
      const bytes = response.data?.byteLength || response.data?.size;
      const mime = response.headers?.['content-type'] || '';
      if (
        !bytes ||
        /^(text\/|application\/(json|xml))/i.test(mime) ||
        (options.expectedSize && bytes !== options.expectedSize)
      )
        throw new Error('音乐缓存不完整，保留已有缓存');
      const id = Number(trackInfo.id);
      const createTime = Date.now();
      const requestedLevel = options.requestedLevel;
      await db.transaction('rw', db.trackSources, db.trackMeta, async () => {
        if (options.manual) {
          const previous = await db.trackMeta.get(id);
          const change = bytes - (previous?.bytes || 0);
          const limit = Number(store.state.settings.cacheLimit) * 1024 * 1024;
          if (limit && (await countDBSize()).bytes + change > limit)
            throw new Error('缓存容量不足，请调整容量后继续');
        }
        if (options.current && !options.current())
          throw new Error('账号已切换或任务已停止');
        await db.trackSources.put({
          id,
          source: response.data,
          bitRate,
          requestedLevel,
          from,
          name,
          artist,
          createTime,
        });
        await db.trackMeta.put({ id, bytes, requestedLevel, createTime });
      });
      if (options.manual) {
        const pinned = JSON.parse(
          localStorage.getItem('preserved-audio') || '[]'
        );
        localStorage.setItem(
          'preserved-audio',
          JSON.stringify([...new Set([...pinned, String(trackInfo.id)])])
        );
      } else deleteExcessCache();
      return { trackID: trackInfo.id, source: response.data, bitRate };
    });
}

// Electron writes a source row only after the complete response has arrived.
export async function playableLibraryIds() {
  const native = window.YesPlayMusicAndroid;
  const keys = native?.getPlayableLibraryIds
    ? JSON.parse(native.getPlayableLibraryIds())
    : process.env.IS_ELECTRON
    ? await db.trackSources.toCollection().primaryKeys()
    : [];
  return new Set(keys.map(String));
}

export async function getCachedTrackSourceStates(ids, requestedLevel) {
  const states = {};
  const keys = ids.map(Number);
  if (!keys.length) return states;
  await db.trackMeta
    .where('id')
    .anyOf(keys)
    .each(track => {
      states[String(track.id)] =
        track?.bytes &&
        (!track.requestedLevel || track.requestedLevel === requestedLevel)
          ? 2
          : 0;
    });
  return states;
}

export async function hasTrackSource(id) {
  return (await db.trackSources.where('id').equals(Number(id)).count()) > 0;
}

export function getTrackSource(id) {
  return db.trackSources.get(Number(id)).then(track => {
    if (!track) return null;
    console.debug(
      `[debug][db.js] get track from cache 👉 ${track.name} by ${track.artist}`
    );
    return track;
  });
}

export function cacheTrackDetail(track, privileges) {
  return db.trackDetail
    .put({
      id: track.id,
      detail: track,
      privileges: privileges,
      updateTime: new Date().getTime(),
    })
    .catch(error => console.debug('Unable to save track detail', error));
}

export function getTrackDetailFromCache(ids) {
  return db.trackDetail.bulkGet(ids.map(Number)).then(rows => {
    if (rows.some(row => !row?.detail)) return undefined;
    return {
      songs: rows.map(row => row.detail),
      privileges: rows.map(row => row.privileges),
    };
  });
}

export function cacheLyric(id, lyrics) {
  db.lyric.put({
    id,
    lyrics,
    updateTime: new Date().getTime(),
  });
}

export function getLyricFromCache(id) {
  return db.lyric.get(Number(id)).then(result => {
    if (!result) return undefined;
    return result.lyrics;
  });
}

export function cacheAlbum(id, album) {
  return db.album.put({
    id: Number(id),
    album,
    updateTime: new Date().getTime(),
  });
}

export function getAlbumFromCache(id) {
  return db.album.get(Number(id)).then(result => {
    if (!result) return undefined;
    return result.album;
  });
}

export function countDBSize() {
  let bytes = 0;
  let length = 0;
  return db.trackMeta
    .each(track => {
      const size = track.bytes;
      if (size > 0) {
        bytes += size;
        length++;
      }
    })
    .then(() => {
      return { bytes, length };
    });
}

export async function clearDB() {
  await db.transaction('rw', db.tables, () =>
    Promise.all(db.tables.map(table => table.clear()))
  );
}

// Local-only lookup for library search, including ordinary paginated track reads.
export async function getSavedTrackDetails(ids) {
  return db.trackDetail
    .where('id')
    .anyOf(ids.map(Number).filter(Number.isFinite))
    .toArray()
    .then(rows => rows.map(row => row.detail));
}

export function getSavedAlbums(ids) {
  return db.album
    .where('id')
    .anyOf(ids.map(Number).filter(Number.isFinite))
    .toArray()
    .then(rows => rows.map(row => row.album));
}
