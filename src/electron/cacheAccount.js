import { ipcMain, session } from 'electron';
import http from 'http';

const origin = 'https://music.163.com';
const jar = () => session.fromPartition('persist:ypm-cache-account').cookies;
const cookieNames = [
  'MUSIC_U',
  '__csrf',
  'MUSIC_A',
  'MUSIC_R_T',
  'NMTID',
  '_ntes_nuid',
  'deviceId',
];
function parseSession(raw) {
  const values = new Map();
  for (const part of String(raw || '').split(/[;,]\s*/)) {
    const pos = part.indexOf('=');
    const name = part.slice(0, pos);
    const value = part.slice(pos + 1);
    if (cookieNames.includes(name) && value && !/\s/.test(value))
      values.set(name, value);
  }
  return values;
}
function header(values) {
  if (!values.has('MUSIC_U')) throw new Error('请先登录下载账号');
  return Array.from(values, ([name, value]) => name + '=' + value).join('; ');
}
async function clearSession(cookies) {
  for (const name of cookieNames) await cookies.remove(origin, name);
}
const routes = [
  '/album',
  '/playlist/detail',
  '/song/detail',
  '/song/url/v1',
  '/song/url',
];
async function call(route, params, token) {
  const query = new URLSearchParams();
  for (const key of Object.keys(params))
    if (params[key] != null) query.set(key, String(params[key]));
  query.set('timestamp', String(Date.now()));
  return new Promise((resolve, reject) => {
    const req = http.request(
      {
        host: '127.0.0.1',
        port: 10754,
        method: 'GET',
        path: route + '?' + query.toString(),
        headers: {
          Cookie: token || '',
        },
      },
      res => {
        let raw = '';
        res.setEncoding('utf8');
        res.on('data', s => {
          raw += s;
        });
        res.on('error', reject);
        res.on('end', () => {
          try {
            resolve(JSON.parse(raw));
          } catch {
            reject(new Error('下载接口返回异常'));
          }
        });
      }
    );
    req.on('error', reject);
    req.setTimeout(15000, () => req.destroy(new Error('下载接口超时')));
    req.end();
  });
}
async function profile(token, primary) {
  if (!token) throw new Error('请先登录下载账号');
  const user = await call('/user/account', {}, token);
  const id = String(
    (user.account || {}).id || (user.profile || {}).userId || ''
  );
  if (!id) throw new Error('下载账号已失效，请重新扫码');
  if (id === String(primary)) throw new Error('请使用与播放账号不同的下载账号');
  return { id, name: (user.profile || {}).nickname || id };
}
export default function register(win) {
  let activeKey = '',
    verified = '';
  ipcMain.removeHandler('cache-account');
  ipcMain.handle(
    'cache-account',
    async (event, action, primary, params = {}) => {
      if (event.sender !== win.webContents) throw new Error('无效窗口');
      const cookies = jar();
      if (action === 'cancel') {
        activeKey = '';
        return;
      }
      if (action === 'logout') {
        activeKey = verified = '';
        await clearSession(cookies);
        return;
      }
      if (action === 'key') {
        activeKey = ((await call('/login/qr/key', {}, '')).data || {}).unikey;
        if (!activeKey) throw new Error('无法生成二维码');
        return activeKey;
      }
      if (action === 'poll') {
        if (!activeKey || params.key !== activeKey)
          throw new Error('二维码已失效');
        const result = await call('/login/qr/check', { key: activeKey }, '');
        if (result.code !== 803) return { code: result.code };
        const values = parseSession(result.cookie);
        const account = await profile(header(values), primary);
        if (params.key !== activeKey) throw new Error('扫码已取消');
        activeKey = verified = '';
        await clearSession(cookies);
        for (const [name, value] of values)
          await cookies.set({
            url: origin,
            name,
            value,
            secure: true,
            httpOnly: true,
            expirationDate: Date.now() / 1000 + 2592000,
          });
        await cookies.flushStore();
        return { code: 803, account };
      }
      const stored = await cookies.get({ url: origin });
      const token = header(
        new Map(
          stored
            .filter(item => cookieNames.includes(item.name))
            .map(item => [item.name, item.value])
        )
      );
      if (action === 'profile') {
        const user = await profile(token, primary);
        verified = user.id;
        return user;
      }
      if (
        !routes.includes(action) ||
        !token ||
        !verified ||
        verified === String(primary)
      )
        throw new Error('下载账号需要重新验证');
      const { id, ids, n, s, level, br, realIP } = params;
      return call(action, { id, ids, n, s, level, br, realIP }, token);
    }
  );
}
