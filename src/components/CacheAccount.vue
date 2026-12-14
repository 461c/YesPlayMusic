<template>
  <section class="settings-card">
    <h4 class="card-heading">批量缓存</h4>
    <div class="item"
      ><div class="left"
        ><div class="title">手动缓存音质</div
        ><div class="description"
          >仅影响手动缓存。更改后可在歌单中重新缓存，实际音质取决于音源和下载账号权限。</div
        ></div
      >
      <div class="right"
        ><select
          aria-label="手动缓存音质"
          v-model="manualQuality"
          :disabled="busy"
        >
          <option value="follow">跟随播放音质</option
          ><option value="128000">标准 · 128 kbps</option
          ><option value="192000">较高 · 192 kbps</option
          ><option value="320000">极高 · 320 kbps</option
          ><option value="flac">无损 · FLAC</option
          ><option value="999000">Hi-Res</option></select
        ></div
      ></div
    >
    <div class="item"
      ><div class="left"
        ><div class="title">下载账号</div
        ><div class="description"
          >仅用于音乐库批量缓存。日常播放和随听缓存仍使用主账号。</div
        ></div
      >
      <div class="right"
        ><select v-model="mode" :disabled="busy" @change="change"
          ><option value="main">播放账号</option
          ><option value="separate">独立账号</option></select
        ></div
      ></div
    >
    <div v-if="mode === 'separate'" class="item"
      ><div class="left"
        ><div class="title">{{
          account ? account.name + ' · ' + account.id : '未登录下载账号'
        }}</div>
        <div class="description">{{
          status || '登录失效时停止任务，不会切换到主账号。'
        }}</div>
        <img
          v-if="qr"
          :src="qr"
          width="156"
          height="156"
          alt="下载账号登录二维码"
      /></div>
      <div class="cache-actions"
        ><button :disabled="busy" @click="scanning ? cancel() : login()">{{
          scanning ? '取消扫码' : account ? '切换账号' : '扫码登录'
        }}</button
        ><button v-if="account" :disabled="busy || scanning" @click="logout"
          >退出</button
        ></div
      ></div
    >
    <div class="item"
      ><div class="left"
        ><div class="title">连续缓存</div
        ><div class="description"
          >上一首完成后立即继续，仍遵守请求上限和冷却时间。</div
        ></div
      >
      <div class="right"
        ><div class="toggle"
          ><input
            id="continuous-cache"
            v-model="continuous"
            type="checkbox"
            @change="save" /><label for="continuous-cache"></label></div></div
    ></div>
  </section>
</template>
<script>
import QRCode from 'qrcode';
import { archiveMode } from '@/utils/archiveMode';
export default {
  props: { busy: Boolean, active: Boolean },
  data() {
    return {
      mode: localStorage.getItem('cache-mode') || 'main',
      continuous: localStorage.getItem('cache-continuous') === '1',
      qr: '',
      status: '',
      account: null,
      scanning: false,
      seq: 0,
      timer: null,
    };
  },
  computed: {
    manualQuality: {
      get() {
        return this.$store.state.settings.manualCacheQuality || 'follow';
      },
      set(value) {
        this.$store.commit('updateSettings', {
          key: 'manualCacheQuality',
          value,
        });
      },
    },
  },
  watch: {
    active(value) {
      if (value) this.change();
      else this.cancel();
    },
    busy(v) {
      if (v) this.cancel();
    },
  },
  beforeDestroy() {
    this.cancel();
  },
  methods: {
    invoke(action, params) {
      if (archiveMode()) throw new Error('纪念模式下无法登录');
      return window
        .require('electron')
        .ipcRenderer.invoke(
          'cache-account',
          action,
          this.$store.state.data.user?.userId,
          params
        );
    },
    save() {
      localStorage.setItem('cache-continuous', this.continuous ? '1' : '0');
    },
    cancel() {
      if (this.scanning && !archiveMode())
        this.invoke('cancel').catch(() => {});
      this.seq++;
      clearTimeout(this.timer);
      this.scanning = false;
      this.qr = this.status = '';
    },
    async change() {
      this.cancel();
      localStorage.setItem('cache-mode', this.mode);
      const seq = this.seq;
      if (this.mode === 'separate') {
        try {
          const a = await this.invoke('profile');
          if (seq === this.seq) this.account = a;
        } catch (e) {
          if (seq === this.seq) {
            this.account = null;
            this.status = e.message;
          }
        }
      }
    },
    async logout() {
      this.cancel();
      try {
        await this.invoke('logout');
        this.account = null;
      } catch (e) {
        this.status = e.message;
      }
    },
    async login() {
      this.cancel();
      this.scanning = true;
      const seq = this.seq;
      const fail = e => {
        if (seq === this.seq) {
          this.cancel();
          this.status = e.message;
        }
      };
      try {
        const key = await this.invoke('key');
        const qr = await QRCode.toDataURL(
          'https://music.163.com/login?codekey=' + encodeURIComponent(key)
        );
        if (seq !== this.seq) return;
        this.qr = qr;
        this.status = '用网易云音乐小号扫码';
        const poll = async () => {
          try {
            if (seq !== this.seq) return;
            const r = await this.invoke('poll', { key });
            if (seq !== this.seq) return;
            if (r.code === 803) {
              this.cancel();
              this.account = r.account;
              return;
            }
            if (r.code === 802) this.status = '请在手机上确认';
            else if (r.code !== 801)
              throw new Error('二维码已失效，请重新扫码');
            this.timer = setTimeout(poll, 2500);
          } catch (e) {
            fail(e);
          }
        };
        this.timer = setTimeout(poll, 2000);
      } catch (e) {
        fail(e);
      }
    },
  },
};
</script>
<style scoped lang="scss">
.toggle {
  margin: auto;
}
.toggle input {
  opacity: 0;
  position: absolute;
}
.toggle input + label {
  position: relative;
  display: inline-block;
  -webkit-user-select: none;
  -moz-user-select: none;
  -ms-user-select: none;
  user-select: none;
  -webkit-transition: 0.4s ease;
  transition: 0.4s ease;
  height: 32px;
  width: 52px;
  background: var(--color-secondary-bg);
  border-radius: 8px;
}
.toggle input + label:before {
  content: '';
  position: absolute;
  display: block;
  -webkit-transition: 0.2s cubic-bezier(0.24, 0, 0.5, 1);
  transition: 0.2s cubic-bezier(0.24, 0, 0.5, 1);
  height: 32px;
  width: 52px;
  top: 0;
  left: 0;
  border-radius: 8px;
}
.toggle input + label:after {
  content: '';
  position: absolute;
  display: block;
  box-shadow: 0 0 0 1px hsla(0, 0%, 0%, 0.02), 0 4px 0px 0 hsla(0, 0%, 0%, 0.01),
    0 4px 9px hsla(0, 0%, 0%, 0.08), 0 3px 3px hsla(0, 0%, 0%, 0.03);
  -webkit-transition: 0.35s cubic-bezier(0.54, 1.6, 0.5, 1);
  transition: 0.35s cubic-bezier(0.54, 1.6, 0.5, 1);
  background: #fff;
  height: 20px;
  width: 20px;
  top: 6px;
  left: 6px;
  border-radius: 6px;
}
.toggle input:checked + label:before {
  background: var(--color-primary-gradient);
  -webkit-transition: width 0.2s cubic-bezier(0, 0, 0, 0.1);
  transition: width 0.2s cubic-bezier(0, 0, 0, 0.1);
}
.toggle input:checked + label:after {
  left: 26px;
}
.cache-actions {
  display: flex;
  gap: 10px;
  flex-wrap: wrap;
}
.settings-card select {
  width: 180px;
  min-width: 140px;
  max-width: 100%;
  padding: 11px 34px 11px 13px;
  font-size: 14px;
  font-weight: 500;
  border: 1px solid rgba(128, 128, 128, 0.1);
  border-radius: 10px;
  background-color: var(--color-secondary-bg);
  background-image: url("data:image/svg+xml,%3Csvg width='10' height='6' xmlns='http://www.w3.org/2000/svg'%3E%3Cpath d='m1 1 4 4 4-4' fill='none' stroke='%23888' stroke-width='1.5'/%3E%3C/svg%3E");
  background-repeat: no-repeat;
  background-position: right 13px center;
}
.settings-card .toggle {
  margin: 0;
  height: 28px;
}
.settings-card .toggle input + label,
.settings-card .toggle input + label:before {
  width: 46px;
  height: 28px;
  border-radius: 18px;
}
.settings-card .toggle input + label {
  background: rgba(128, 128, 128, 0.2);
}
.settings-card .toggle input + label:after {
  width: 20px;
  height: 20px;
  top: 4px;
  left: 4px;
  border-radius: 50%;
}
.settings-card .toggle input:checked + label:after {
  left: 22px;
}
.settings-card .toggle input:focus-visible + label {
  outline: 2px solid var(--color-primary);
  outline-offset: 3px;
}
</style>
