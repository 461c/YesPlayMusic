import { archiveMode } from './archiveMode';
import axios from 'axios';
import Dexie from 'dexie';
import store from '@/store';
// import pkg from "../../package.json";

const db = new Dexie('yesplaymusic');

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

db.version(5).stores({ audioFiles: '&id, createTime' });
let tracksCacheBytes = 0;
let initialized;
let queue = Promise.resolve();
function serial(work) {
  const result = queue.then(work);
  queue = result.catch(() => {});
  return result;
}
function disk() {
  const ipc = window.require('electron').ipcRenderer;
  return {
    fs: window.require('fs').promises,
    path: window.require('path'),
    ipc,
  };
}
let folder;
function filePath(row) {
  if (
    !/^\d+-[a-f0-9]{24}\.(mp3|flac|ogg|wav|m4a|aac|ape|wma|bin)$/.test(row.file)
  )
    throw new Error('无效缓存路径');
  return disk().path.join(folder, row.file);
}
function extension(buf) {
  const head = buf.toString('latin1', 0, 4);
  if (head === 'fLaC') return 'flac';
  if (head === 'OggS') return 'ogg';
  if (head === 'RIFF') return 'wav';
  if (head === 'MAC ') return 'ape';
  if (buf.toString('ascii', 4, 8) === 'ftyp') return 'm4a';
  if (head.startsWith('ID3')) return 'mp3';
  if (buf[0] === 255 && (buf[1] & 224) === 224)
    return buf[1] & 6 ? 'mp3' : 'aac';
  if (buf.readUInt32BE(0) === 0x3026b275) return 'wma';
  return 'bin';
}
async function unlink(row) {
  try {
    await disk().fs.unlink(filePath(row));
  } catch (e) {
    if (e.code !== 'ENOENT') throw e;
  }
}
async function storeFile(record, options = {}) {
  const { source, ...meta } = record;
  const bytes = window
    .require('buffer')
    .Buffer.from(source instanceof Blob ? await source.arrayBuffer() : source);
  if (bytes.length < 4 || !/^\d+$/.test(String(meta.id)))
    throw new Error('音频数据无效');
  const old = await db.audioFiles.get(meta.id);
  const delta = bytes.length - (old?.size || 0);
  const limit =
    Number(options.manual && store.state.settings.cacheLimit) * 1048576;
  if (options.manual && limit && tracksCacheBytes + delta > limit)
    throw new Error('缓存容量不足，请调整容量后继续');
  const suffix = window.require('crypto').randomBytes(12).toString('hex');
  const row = {
    ...meta,
    size: bytes.length,
    file: meta.id + '-' + suffix + '.' + extension(bytes),
  };
  const { fs } = disk();
  const file = filePath(row);
  const handle = await fs.open(file, 'wx');
  try {
    try {
      await handle.writeFile(bytes);
      await handle.sync();
      if ((await handle.stat()).size !== row.size)
        throw new Error('文件写入不完整');
    } finally {
      await handle.close();
    }
    if (options.current && !options.current()) throw new Error('任务已停止');
    await db.transaction('rw', db.audioFiles, db.trackSources, async () => {
      await db.audioFiles.put(row);
      await db.trackSources.delete(row.id);
    });
  } catch (e) {
    await unlink(row).catch(() => {});
    throw e;
  }
  tracksCacheBytes += delta;
  if (old) await unlink(old).catch(console.warn);
}
async function init() {
  const { fs, ipc } = disk();
  folder = await ipc.invoke('ypm-audio-folder');
  await fs.mkdir(folder, { recursive: true });
  tracksCacheBytes = 0;
  const files = new Set(await fs.readdir(folder));
  for (const row of await db.audioFiles.toArray()) {
    if (files.has(row.file)) {
      tracksCacheBytes += row.size;
    } else await db.audioFiles.delete(row.id);
  }

  for (const id of await db.trackSources.toCollection().primaryKeys()) {
    try {
      const row = await db.trackSources.get(id);
      if (row) await storeFile(row);
    } catch (e) {
      console.warn('保留旧音频缓存', id, e);
      if (e.code === 'ENOSPC') break;
    }
  }
}
function ready() {
  if (!initialized)
    initialized = init().catch(e => {
      initialized = null;
      throw e;
    });
  return initialized;
}
async function trim() {
  const limit = Number(store.state.settings.cacheLimit) * 1048576;
  if (!limit || archiveMode() || tracksCacheBytes <= limit) return;
  const pinned = new Set(
    JSON.parse(localStorage.getItem('preserved-audio') || '[]')
  );
  for (const row of await db.audioFiles.orderBy('createTime').toArray()) {
    if (tracksCacheBytes <= limit) break;
    if (pinned.has(String(row.id))) continue;
    await unlink(row);
    await db.audioFiles.delete(row.id);
    tracksCacheBytes -= row.size;
  }
}
if (process.env.IS_ELECTRON)
  setTimeout(
    () =>
      ready()
        .then(() => serial(trim))
        .catch(console.warn),
    500
  );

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
      responseType: 'arraybuffer',
      signal: options.signal,
      timeout: options.manual ? 180000 : 0,
      onDownloadProgress: options.onDownloadProgress,
    })
    .then(async response => {
      if (options.current && !options.current())
        throw new Error('账号已切换或任务已停止');
      if (
        !response.data?.byteLength ||
        (options.expectedSize &&
          response.data.byteLength !== options.expectedSize)
      )
        throw new Error('音乐缓存不完整，保留已有缓存');
      await ready();
      await serial(async () => {
        await storeFile(
          {
            id: trackInfo.id,
            source: response.data,
            bitRate,
            requestedLevel: options.requestedLevel,
            from,
            name,
            artist,
            createTime: new Date().getTime(),
          },
          options
        );
        if (options.manual) {
          const pinned = JSON.parse(
            localStorage.getItem('preserved-audio') || '[]'
          );
          localStorage.setItem(
            'preserved-audio',
            JSON.stringify([...new Set([...pinned, String(trackInfo.id)])])
          );
        } else await trim();
      });
      return { trackID: trackInfo.id, source: response.data, bitRate };
    })
    .catch(e => {
      if (options.manual) throw e;
      console.warn('自动缓存失败', e);
    });
}

// Electron writes a source row only after the complete response has arrived.
export async function playableLibraryIds() {
  const native = window.YesPlayMusicAndroid;
  const keys = native?.getPlayableLibraryIds
    ? JSON.parse(native.getPlayableLibraryIds())
    : process.env.IS_ELECTRON
    ? (
        await Promise.all([
          db.audioFiles.toCollection().primaryKeys(),
          db.trackSources.toCollection().primaryKeys(),
        ])
      ).flat()
    : [];
  return new Set(keys.map(String));
}

export async function getCachedTrackSourceStates(ids, requestedLevel) {
  const states = {};
  if (!process.env.IS_ELECTRON) return states;
  await ready();
  const keys = ids.map(Number);
  if (!keys.length) return states;
  await db.audioFiles
    .where('id')
    .anyOf(keys)
    .each(track => {
      states[String(track.id)] =
        track.size &&
        (track.requestedLevel ||
          (track.bitRate >= 999000
            ? 'hires'
            : track.bitRate > 320000
            ? 'lossless'
            : track.bitRate >= 320000
            ? 'exhigh'
            : track.bitRate >= 192000
            ? 'higher'
            : 'standard')) === requestedLevel
          ? 2
          : 0;
    });
  return states;
}

export async function hasTrackSource(id) {
  return (
    (await db.audioFiles.get(Number(id))) != null ||
    (await db.trackSources.where('id').equals(Number(id)).count()) > 0
  );
}

export async function getTrackSource(id) {
  const key = Number(id);
  const legacy = await db.trackSources.get(key);
  if (legacy) return legacy;
  if (!process.env.IS_ELECTRON) return null;
  try {
    if (!folder) await ready();
    const row = await db.audioFiles.get(key);
    if (!row) return null;
    const bytes = await disk().fs.readFile(filePath(row));
    if (bytes.length !== row.size) return null;
    return {
      ...row,
      source: bytes.buffer.slice(
        bytes.byteOffset,
        bytes.byteOffset + bytes.length
      ),
    };
  } catch (e) {
    console.warn(e);
    return null;
  }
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
  return db.trackDetail
    .filter(track => {
      return ids.includes(String(track.id));
    })
    .toArray()
    .then(tracks => {
      const result = { songs: [], privileges: [] };
      ids.map(id => {
        const one = tracks.find(t => String(t.id) === id);
        result.songs.push(one?.detail);
        result.privileges.push(one?.privileges);
      });
      if (result.songs.includes(undefined)) {
        return undefined;
      }
      return result;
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

export async function countDBSize() {
  if (!process.env.IS_ELECTRON) return { bytes: 0, length: 0 };
  await ready();
  return {
    bytes: tracksCacheBytes,
    length: await db.audioFiles.count(),
    legacy: await db.trackSources.count(),
  };
}
export async function clearDB() {
  if (process.env.IS_ELECTRON) await ready();
  return serial(async () => {
    for (const row of await db.audioFiles.toArray()) {
      await unlink(row);
      await db.audioFiles.delete(row.id);
      tracksCacheBytes -= row.size;
    }
    await Promise.all(
      db.tables.filter(t => t.name !== 'audioFiles').map(t => t.clear())
    );
    localStorage.removeItem('preserved-audio');
  });
}
export async function exportAudio(progress) {
  const { ipc, fs, path } = disk();
  const destination = await ipc.invoke('ypm-export-folder');
  if (!destination) return '';
  await ready();
  if (
    path.resolve(destination).toLowerCase() ===
    path.resolve(folder).toLowerCase()
  )
    throw new Error('请选择缓存目录以外的位置');
  return serial(async () => {
    const rows = await db.audioFiles.toArray();
    let copied = 0,
      skipped = 0,
      failed = 0;
    for (const row of rows) {
      const title = Array.from(
        [row.artist, row.name]
          .filter(Boolean)
          .join(' - ')
          .replace(/[<>:"/\\|?*]/g, '_')
      )
        .filter(c => c.charCodeAt(0) >= 32)
        .slice(0, 75)
        .join('');
      const name = '[' + row.id + '] ' + title + path.extname(row.file);
      try {
        await fs.copyFile(
          filePath(row),
          path.join(destination, name),
          window.require('fs').constants.COPYFILE_EXCL
        );
        copied++;
      } catch (e) {
        if (e.code === 'EEXIST') skipped++;
        else failed++;
      }
      progress(copied + skipped + failed, rows.length);
    }
    failed += await db.trackSources.count();
    return (
      '已导出 ' +
      copied +
      ' 首，跳过同名 ' +
      skipped +
      ' 首，未导出 ' +
      failed +
      ' 首'
    );
  });
}

// Local-only lookup for library search, including ordinary paginated track reads.
export async function getSavedTrackDetails(ids) {
  const known = new Set(ids.map(String));
  return db.trackDetail
    .filter(row => known.has(String(row.id)))
    .toArray()
    .then(rows => rows.map(row => row.detail));
}

export function getSavedAlbums(ids) {
  const known = new Set(ids.map(String));
  return db.album
    .filter(row => known.has(String(row.id)))
    .toArray()
    .then(rows => rows.map(row => row.album));
}
