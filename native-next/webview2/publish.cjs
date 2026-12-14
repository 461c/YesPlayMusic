'use strict';
const crypto = require('crypto');
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const artifactDir = path.resolve(process.env.WEBVIEW2_ARTIFACT_DIR || '');
const sourceSha = process.env.WEBVIEW2_SOURCE_SHA || '';
const sourceBranch = process.env.WEBVIEW2_SOURCE_BRANCH || 'next';
const repo = process.env.GITHUB_REPOSITORY || '461c/YesPlayMusic';
const sourceExe = path.resolve('YesPlayMusic-Setup-x64.exe');

if (!/^[a-f0-9]{40}$/.test(sourceSha) || !fs.existsSync(sourceExe))
  throw new Error('Missing source SHA or completed installer.');

function git(args) {
  return execFileSync('git', args, {
    cwd: artifactDir,
    encoding: 'utf8',
    stdio: ['ignore', 'pipe', 'inherit'],
  }).trim();
}

if (git(['branch', '--show-current']) !== 'Win64-Next')
  throw new Error('Artifact checkout must target Win64-Next.');

const latest = git(['ls-remote', 'origin', 'refs/heads/' + sourceBranch]).split(/\s/)[0];
if (latest !== sourceSha) {
  console.log('Skipping stale WebView2 build.');
  process.exit(0);
}

const data = fs.readFileSync(sourceExe);
if (data.length < 2 || data.toString('ascii', 0, 2) !== 'MZ')
  throw new Error('Installer is not a Windows executable.');

for (const stale of [
  'parts',
  'Assemble.cmd',
  'SHA256SUMS.txt',
  'YesPlayMusic-Next-x64.exe',
  'YesPlayMusic-Next-Win64.zip',
  'YesPlayMusic-Setup-x64.exe',
  'YesPlayMusic-Setup-x64.exe.sha256',
  'build-info.json',
]) {
  const target = path.join(artifactDir, stale);
  if (fs.existsSync(target)) fs.rmSync(target, { recursive: true, force: true });
}

const name = 'YesPlayMusic-Setup-x64.exe';
const digest = crypto.createHash('sha256').update(data).digest('hex');
fs.copyFileSync(sourceExe, path.join(artifactDir, name));
fs.writeFileSync(path.join(artifactDir, name + '.sha256'), digest + '  ' + name + '\n');
fs.writeFileSync(
  path.join(artifactDir, 'README.md'),
  '# YesPlayMusic WebView2 · Windows x64\n\n' +
    '[下载原版界面轻量安装包](https://github.com/' + repo + '/raw/refs/heads/Win64-Next/' + name + ')\n\n' +
    'Win32 桌面壳承载原版 Vue 界面，使用系统 WebView2 Runtime。网易云 API 与 Node.js 随安装包提供，启动播放器时自动运行，退出时关闭。无需 Electron 或单独启动 API。\n\n' +
    '安装包包含 WebView2 Runtime 引导程序。首次安装需要网络。内存占用取决于曲目、界面和 WebView2 Runtime 版本。\n\n' +
    'SHA-256\n\n' + digest + '\n'
);
fs.writeFileSync(
  path.join(artifactDir, 'build-info.json'),
  JSON.stringify({
    platform: 'win32',
    arch: 'x64',
    sourceSha,
    builtAt: new Date().toISOString(),
    installer: name,
    size: data.length,
    sha256: digest,
  }, null, 2) + '\n'
);

git(['add', '-A']);
git(['config', 'user.name', 'github-actions[bot]']);
git(['config', 'user.email', '41898282+github-actions[bot]@users.noreply.github.com']);
git(['commit', '-m', 'build(webview2): publish the low-memory Vue player']);
git(['push', 'origin', 'HEAD:Win64-Next']);
console.log('Published WebView2 installer, SHA-256 ' + digest);
