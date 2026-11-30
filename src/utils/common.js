import { isAccountLoggedIn } from './auth';
import { refreshCookie } from '@/api/auth';
import dayjs from 'dayjs';
import store from '@/store';
import {
  systemAppearance,
  updateAndroidAppearance,
} from './androidEnvironment';

const themeColorPresets = {
  default: {
    light: {
      primary: '#335eea',
      primaryBg: '#eaeffd',
      primaryBgForTransparent: 'rgba(189, 207, 255, 0.28)',
      primaryGradient: '#335eea',
    },
    dark: {
      primary: '#335eea',
      primaryBg: '#bbcdff',
      primaryBgForTransparent: 'rgba(255, 255, 255, 0.12)',
      primaryGradient: '#335eea',
    },
  },
  sunset: {
    light: {
      primary: '#dd2476',
      primaryBg: '#ffe1ed',
      primaryBgForTransparent: 'rgba(221, 36, 118, 0.2)',
      primaryGradient: 'linear-gradient(135deg, #ff512f 0%, #dd2476 100%)',
    },
    dark: {
      primary: '#ff6fa5',
      primaryBg: '#3d182b',
      primaryBgForTransparent: 'rgba(255, 111, 165, 0.24)',
      primaryGradient: 'linear-gradient(135deg, #ff512f 0%, #dd2476 100%)',
    },
  },
  ocean: {
    light: {
      primary: '#0072ff',
      primaryBg: '#e0f2ff',
      primaryBgForTransparent: 'rgba(0, 114, 255, 0.18)',
      primaryGradient: 'linear-gradient(135deg, #00c6ff 0%, #0072ff 100%)',
    },
    dark: {
      primary: '#5aa2ff',
      primaryBg: '#15233a',
      primaryBgForTransparent: 'rgba(90, 162, 255, 0.24)',
      primaryGradient: 'linear-gradient(135deg, #00c6ff 0%, #0072ff 100%)',
    },
  },
  forest: {
    light: {
      primary: '#56ab2f',
      primaryBg: '#e6f7da',
      primaryBgForTransparent: 'rgba(86, 171, 47, 0.18)',
      primaryGradient: 'linear-gradient(135deg, #56ab2f 0%, #a8e063 100%)',
    },
    dark: {
      primary: '#7cd957',
      primaryBg: '#1b3020',
      primaryBgForTransparent: 'rgba(124, 217, 87, 0.24)',
      primaryGradient: 'linear-gradient(135deg, #56ab2f 0%, #a8e063 100%)',
    },
  },
  yellow: {
    light: {
      primary: '#a66a00',
      primaryBg: '#fff4cb',
      primaryBgForTransparent: 'rgba(166, 106, 0, 0.18)',
      primaryGradient: '#b87900',
    },
    dark: {
      primary: '#ffd75e',
      primaryBg: '#332b12',
      primaryBgForTransparent: 'rgba(255, 215, 94, 0.22)',
      primaryGradient: '#a66a00',
    },
  },
  red: {
    light: {
      primary: '#d72d3e',
      primaryBg: '#ffe6e9',
      primaryBgForTransparent: 'rgba(215, 45, 62, 0.18)',
      primaryGradient: '#cf2438',
    },
    dark: {
      primary: '#ff7381',
      primaryBg: '#381b22',
      primaryBgForTransparent: 'rgba(255, 115, 129, 0.22)',
      primaryGradient: '#cf2438',
    },
  },
  purple: {
    light: {
      primary: '#8150cf',
      primaryBg: '#f0e7ff',
      primaryBgForTransparent: 'rgba(129, 80, 207, 0.18)',
      primaryGradient: '#8150cf',
    },
    dark: {
      primary: '#c09aff',
      primaryBg: '#2c203e',
      primaryBgForTransparent: 'rgba(192, 154, 255, 0.22)',
      primaryGradient: '#8150cf',
    },
  },
  navy: {
    light: {
      primary: '#183a83',
      primaryBg: '#e7edfa',
      primaryBgForTransparent: 'rgba(24, 58, 131, 0.18)',
      primaryGradient: '#183a83',
    },
    dark: {
      primary: '#91aff4',
      primaryBg: '#19243b',
      primaryBgForTransparent: 'rgba(145, 175, 244, 0.22)',
      primaryGradient: '#244b9c',
    },
  },
  sky: {
    light: {
      primary: '#007fa8',
      primaryBg: '#def6ff',
      primaryBgForTransparent: 'rgba(0, 127, 168, 0.18)',
      primaryGradient: '#007fa8',
    },
    dark: {
      primary: '#6cdbff',
      primaryBg: '#132d38',
      primaryBgForTransparent: 'rgba(108, 219, 255, 0.22)',
      primaryGradient: '#007fa8',
    },
  },
  monochrome: {
    light: {
      primary: '#252525',
      primaryBg: '#ededed',
      primaryBgForTransparent: 'rgba(37, 37, 37, 0.12)',
      primaryGradient: '#252525',
    },
    dark: {
      primary: '#ededed',
      primaryBg: '#292929',
      primaryBgForTransparent: 'rgba(237, 237, 237, 0.18)',
      primaryGradient: '#595959',
    },
  },
  orange: {
    light: {
      primary: '#c4510b',
      primaryBg: '#ffeddf',
      primaryBgForTransparent: 'rgba(196, 81, 11, 0.18)',
      primaryGradient: '#c4510b',
    },
    dark: {
      primary: '#ffae70',
      primaryBg: '#352519',
      primaryBgForTransparent: 'rgba(255, 174, 112, 0.22)',
      primaryGradient: '#c4510b',
    },
  },
};

let windowsAccent = '';
let accentRequest = null;
export function changeThemeColor(themeColor, appearance) {
  if (
    themeColor === 'system' &&
    process.env.IS_ELECTRON === true &&
    !accentRequest
  ) {
    accentRequest = window
      .require('electron')
      .ipcRenderer.invoke('windows-accent-color')
      .then(color => {
        if (!/^[0-9a-f]{8}$/i.test(color || '')) return;
        const next = '#' + color.slice(0, 6);
        if (next === windowsAccent) return;
        windowsAccent = next;
        if (store.state.settings.themeColor === 'system')
          changeThemeColor('system', appearance);
      })
      .catch(() => {})
      .finally(() => {
        accentRequest = null;
      });
  }
  if (typeof document === 'undefined') return;
  const resolvedAppearance =
    appearance || document.body?.getAttribute('data-theme') || 'light';
  const resolvedTheme = themeColorPresets[themeColor] ? themeColor : 'default';
  const preset = themeColorPresets[resolvedTheme] || themeColorPresets.default;
  const base = preset[resolvedAppearance] || preset.light || preset;
  const theme =
    themeColor === 'system' && windowsAccent
      ? {
          ...base,
          primary: windowsAccent,
          primaryGradient: windowsAccent,
          primaryBg: resolvedAppearance === 'dark' ? '#242424' : '#f5f5f5',
          primaryBgForTransparent: windowsAccent + '33',
        }
      : base;
  if (!theme) return;
  const dark = resolvedAppearance === 'dark';
  const rgb = theme.primary
    .match(/[0-9a-f]{2}/gi)
    .map(value => parseInt(value, 16));
  const luminanceOf = channels => {
    const linear = channels.map(value => {
      const channel = value / 255;
      return channel <= 0.04045
        ? channel / 12.92
        : Math.pow((channel + 0.055) / 1.055, 2.4);
    });
    return linear[0] * 0.2126 + linear[1] * 0.7152 + linear[2] * 0.0722;
  };
  const bgLuminance = luminanceOf(
    theme.primaryBg.match(/[0-9a-f]{2}/gi).map(value => parseInt(value, 16))
  );
  let readable = rgb.slice();
  for (let step = 0; step < 24; step++) {
    const light = luminanceOf(readable);
    if (
      (Math.max(light, bgLuminance) + 0.05) /
        (Math.min(light, bgLuminance) + 0.05) >=
      4.5
    )
      break;
    readable = readable.map(value =>
      Math.round(value * 0.85 + (bgLuminance > 0.179 ? 0 : 255) * 0.15)
    );
  }
  const readableAccent =
    '#' + readable.map(value => value.toString(16).padStart(2, '0')).join('');
  const effectivePrimary =
    themeColor === 'system' && windowsAccent ? readableAccent : theme.primary;
  const tokens = {
    '--color-primary': effectivePrimary,
    '--color-primary-readable': readableAccent,
    '--color-primary-bg': theme.primaryBg,
    '--color-primary-bg-for-transparent': theme.primaryBgForTransparent,
    '--color-primary-gradient':
      themeColor === 'system' && windowsAccent
        ? effectivePrimary
        : theme.primaryGradient || theme.primary,
    '--color-on-primary': '#ffffff',
    '--color-secondary-bg': dark ? '#242424' : '#f5f5f5',
    '--color-secondary-bg-for-transparent': dark
      ? 'rgba(255, 255, 255, 0.08)'
      : 'rgba(209, 209, 209, 0.28)',
    '--color-navbar-bg': dark
      ? 'rgba(30, 30, 30, 0.8)'
      : 'rgba(255, 255, 255, 0.86)',
    '--color-player-bg': dark
      ? 'rgba(30, 30, 30, 0.8)'
      : 'rgba(245, 245, 245, 0.76)',
    '--color-scrollbar-thumb': dark ? '#323232' : 'rgba(128, 128, 128, 0.38)',
  };
  for (const target of [document.documentElement, document.body].filter(
    Boolean
  )) {
    for (const [key, value] of Object.entries(tokens))
      target.style.setProperty(key, value);
  }
}

export function isTrackPlayable(track) {
  let result = {
    playable: true,
    reason: '',
  };
  if (track?.localOnly)
    return {
      playable: track.localPlayable === true,
      reason: track.reason || '仅本地',
    };
  if (track?.archiveStatus === 'removed')
    return { playable: false, reason: '已移除或不可见' };
  if (track?.privilege?.pl > 0) {
    return result;
  }
  // cloud storage judgement logic
  if (isAccountLoggedIn() && track?.privilege?.cs) {
    return result;
  }
  if (track.fee === 1 || track.privilege?.fee === 1) {
    if (isAccountLoggedIn() && store.state.data.user.vipType === 11) {
      result.playable = true;
    } else {
      result.playable = false;
      result.reason = 'VIP Only';
    }
  } else if (track.fee === 4 || track.privilege?.fee === 4) {
    result.playable = false;
    result.reason = '付费专辑';
  } else if (
    track.noCopyrightRcmd !== null &&
    track.noCopyrightRcmd !== undefined
  ) {
    result.playable = false;
    result.reason = '无版权';
  } else if (track.privilege?.st < 0 && isAccountLoggedIn()) {
    result.playable = false;
    result.reason = '已下架';
  }
  return result;
}

export function mapTrackPlayableStatus(tracks, privileges = []) {
  if (tracks?.length === undefined) return tracks;
  return tracks.map(t => {
    const privilege = privileges.find(item => item?.id === t.id) || {};
    if (t.privilege) {
      Object.assign(t.privilege, privilege);
    } else {
      t.privilege = privilege;
    }
    let result = isTrackPlayable(t);
    t.playable = result.playable;
    t.reason = result.reason;
    return t;
  });
}

export function randomNum(minNum, maxNum) {
  switch (arguments.length) {
    case 1:
      return parseInt(Math.random() * minNum + 1, 10);
    case 2:
      return parseInt(Math.random() * (maxNum - minNum + 1) + minNum, 10);
    default:
      return 0;
  }
}

export function shuffleAList(list) {
  let sortsList = list.map(t => t.sort);
  for (let i = 1; i < sortsList.length; i++) {
    const random = Math.floor(Math.random() * (i + 1));
    [sortsList[i], sortsList[random]] = [sortsList[random], sortsList[i]];
  }
  let newSorts = {};
  list.map(track => {
    newSorts[track.id] = sortsList.pop();
  });
  return newSorts;
}

export function throttle(fn, time) {
  let isRun = false;
  return function () {
    if (isRun) return;
    isRun = true;
    fn.apply(this, arguments);
    setTimeout(() => {
      isRun = false;
    }, time);
  };
}

export function updateHttps(url) {
  if (!url) return '';
  return url.replace(/^http:/, 'https:');
}

export function dailyTask() {
  if (navigator.onLine === false) return;
  let lastDate = store.state.data.lastRefreshCookieDate;
  if (
    isAccountLoggedIn() &&
    (lastDate === undefined || lastDate !== dayjs().date())
  ) {
    console.debug('[debug][common.js] execute dailyTask');
    refreshCookie()
      .then(() => {
        console.debug('[debug][common.js] 刷新cookie');
        store.commit('updateData', {
          key: 'lastRefreshCookieDate',
          value: dayjs().date(),
        });
      })
      .catch(() => {});
  }
}

export function changeAppearance(appearance) {
  const preference = appearance || 'auto';
  if (appearance === 'auto' || appearance === undefined) {
    appearance = systemAppearance();
  }
  document.body.setAttribute('data-theme', appearance);
  document.documentElement.style.backgroundColor =
    appearance === 'dark' ? '#000' : '#fff';
  document.documentElement.style.colorScheme = appearance;
  updateAndroidAppearance(appearance, preference);
  document
    .querySelector('meta[name="theme-color"]')
    .setAttribute('content', appearance === 'dark' ? '#222' : '#fff');
}

export function splitSoundtrackAlbumTitle(title) {
  let keywords = [
    'Music from the Original Motion Picture Score',
    'The Original Motion Picture Soundtrack',
    'Original MGM Motion Picture Soundtrack',
    'Complete Original Motion Picture Score',
    'Original Music From The Motion Picture',
    'Music From The Disney+ Original Movie',
    'Original Music From The Netflix Film',
    'Original Score to the Motion Picture',
    'Original Motion Picture Soundtrack',
    'Soundtrack from the Motion Picture',
    'Original Television Soundtrack',
    'Original Motion Picture Score',
    'Music From the Motion Picture',
    'Music From The Motion Picture',
    'Complete Motion Picture Score',
    'Music from the Motion Picture',
    'Original Videogame Soundtrack',
    'La Bande Originale du Film',
    'Music from the Miniseries',
    'Bande Originale du Film',
    'Die Original Filmmusik',
    'Original Soundtrack',
    'Complete Score',
    'Original Score',
  ];
  for (let keyword of keywords) {
    if (title.includes(keyword) === false) continue;
    return {
      title: title
        .replace(`(${keyword})`, '')
        .replace(`: ${keyword}`, '')
        .replace(`[${keyword}]`, '')
        .replace(`- ${keyword}`, '')
        .replace(`${keyword}`, ''),
      subtitle: keyword,
    };
  }
  return {
    title: title,
    subtitle: '',
  };
}

export function splitAlbumTitle(title) {
  let keywords = [
    'Bonus Tracks Edition',
    'Complete Edition',
    'Deluxe Edition',
    'Deluxe Version',
    'Tour Edition',
  ];
  for (let keyword of keywords) {
    if (title.includes(keyword) === false) continue;
    return {
      title: title
        .replace(`(${keyword})`, '')
        .replace(`: ${keyword}`, '')
        .replace(`[${keyword}]`, '')
        .replace(`- ${keyword}`, '')
        .replace(`${keyword}`, ''),
      subtitle: keyword,
    };
  }
  return {
    title: title,
    subtitle: '',
  };
}

export function bytesToSize(bytes) {
  let marker = 1024; // Change to 1000 if required
  let decimal = 2; // Change as required
  let kiloBytes = marker;
  let megaBytes = marker * marker;
  let gigaBytes = marker * marker * marker;

  if (bytes < kiloBytes) return bytes + ' B';
  else if (bytes < megaBytes)
    return (bytes / kiloBytes).toFixed(decimal) + ' KB';
  else if (bytes < gigaBytes)
    return (bytes / megaBytes).toFixed(decimal) + ' MB';
  else return (bytes / gigaBytes).toFixed(decimal) + ' GB';
}

export function formatTrackTime(value) {
  if (!value) return '';
  let min = ~~(value / 60);
  let sec = (~~(value % 60)).toString().padStart(2, '0');
  return `${min}:${sec}`;
}
