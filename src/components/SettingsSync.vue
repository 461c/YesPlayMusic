<template>
  <section class="settings-card settings-sync">
    <h4 class="card-heading">{{ $t('settings.sync.title') }}</h4>
    <div class="item">
      <div class="left">
        <div class="title">{{ $t('settings.sync.cloudBackup') }}</div>
      </div>
      <div class="right sync-actions">
        <button :disabled="busy !== ''" @click="sync('export')">{{
          busy === 'export'
            ? $t('settings.sync.exporting')
            : $t('settings.sync.export')
        }}</button>
        <button :disabled="busy !== ''" @click="sync('import')">{{
          busy === 'import'
            ? $t('settings.sync.importing')
            : $t('settings.sync.import')
        }}</button>
      </div>
    </div>
    <p v-if="message" role="status">{{ message }}</p>
  </section>
</template>
<script>
import request from '@/utils/request';
import {
  trackingScope,
  readTrackingList,
  saveTrackingList,
  normalizeTrackingId,
} from '@/utils/trackingStore';
import { isAccountLoggedIn } from '@/utils/auth';
import { archiveMode } from '@/utils/archiveMode';
export default {
  name: 'SettingsSync',
  data() {
    return { busy: '', message: '' };
  },
  methods: {
    async sync(operation) {
      if (this.busy) return;
      if (!isAccountLoggedIn()) {
        this.message = this.$t('settings.sync.loginRequired');
        return;
      }
      if (archiveMode()) {
        this.message = this.$t('settings.sync.archiveMode');
        return;
      }
      if (window.YesPlayMusicAndroid?.getApiUrl?.()) {
        this.message = this.$t('settings.sync.builtInApiRequired');
        return;
      }
      const account = String(this.$store.state.data.user?.userId || '');
      this.busy = operation;
      this.message = '';
      try {
        const scope = trackingScope(account);
        const people = await readTrackingList(scope);
        const settings = JSON.parse(JSON.stringify(this.$store.state.settings));
        const result = await request({
          url: '/ypm/settings/sync',
          method: 'post',
          data: {
            operation,
            ...(operation === 'export' ? { settings, people } : {}),
          },
          params: { timestamp: Date.now() },
          timeout: 240000,
          skipAuthRedirect: true,
        });
        if (account !== String(this.$store.state.data.user?.userId || ''))
          throw new Error(this.$t('settings.sync.accountChanged'));
        if (result.code !== 200)
          throw new Error(result.message || this.$t('settings.sync.failed'));
        if (operation === 'import') {
          const imported = result.snapshot?.settings;
          if (
            !imported ||
            typeof imported !== 'object' ||
            Array.isArray(imported)
          )
            throw new Error(this.$t('settings.sync.invalidBackup'));
          // Only existing setting names may be applied. Account/player/library data is never imported.
          for (const key of Object.keys(settings)) {
            if (
              /cookie|token|password|secret|^(__proto__|constructor|prototype)$/i.test(
                key
              )
            )
              continue;
            if (Object.prototype.hasOwnProperty.call(imported, key))
              this.$store.commit('updateSettings', {
                key,
                value: imported[key],
              });
          }
          if (Array.isArray(result.snapshot.people)) {
            const seen = new Set();
            const users = result.snapshot.people.filter(person => {
              const id = normalizeTrackingId(person.id);
              if (!id || seen.has(id)) return false;
              seen.add(id);
              return true;
            });
            await saveTrackingList(scope, users);
          }
          this.message = this.$t('settings.sync.imported');
          window.location.reload();
        } else
          this.message = result.warning || this.$t('settings.sync.exported');
      } catch (error) {
        this.message = error.message || this.$t('settings.sync.failedRetry');
      } finally {
        this.busy = '';
      }
    },
  },
};
</script>
<style lang="scss" scoped>
.settings-sync {
  color: var(--color-text);
  p[role='status'] {
    margin: 0 0 12px;
    font-size: 12px;
    line-height: 1.5;
    opacity: 0.7;
  }
}
.sync-actions {
  flex-wrap: wrap;
}
</style>
