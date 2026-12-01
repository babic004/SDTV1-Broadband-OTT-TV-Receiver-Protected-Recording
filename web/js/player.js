// Omotač oko Shaka Player-a (Media Player sloj): Live TV i reprodukcija snimka.
// Shaka dobija samo LOKALNE manifeste sa 127.0.0.1:8091 — ključeve nikad ne vidi (AD-02).

export class Player {
  constructor(videoElement) {
    this.video = videoElement;
    shaka.polyfill.installAll();
    this.shaka = new shaka.Player();
    this.shaka.attach(this.video);
    this.shaka.configure({
      streaming: {
        // Naš head-end generiše tačan MPD (vremena u manifestu = vremena u segmentima), pa nije potrebna
        // Shaka tolerancija od 2 s — sa njom bi posle zapa prvo tražio segment PRE onog koji MW priprema.
        inaccurateManifestTolerance: 0,
        bufferingGoal: 10,
        rebufferingGoal: 2,
        retryParameters: { maxAttempts: 3, baseDelay: 500, backoffFactor: 1.5, timeout: 8000 },
      },
      manifest: { retryParameters: { maxAttempts: 3, baseDelay: 500 } },
    });
    this.shaka.addEventListener('error', (e) => console.warn('Shaka greška', e.detail && e.detail.code));
    this.loadToken = 0;
  }

  // Učitava manifest; noviji poziv poništava stariji (brz zapping).
  async load(url, startTime) {
    const token = ++this.loadToken;
    try {
      await this.shaka.load(url, startTime);
      if (token !== this.loadToken) return false;
      await this.video.play().catch(() => {});
      return true;
    } catch (e) {
      if (token === this.loadToken) console.warn('Učitavanje nije uspelo', url, e.code);
      return false;
    }
  }

  async unload() {
    this.loadToken++;
    try { await this.shaka.unload(); } catch (e) { /* već prazno */ }
  }

  setVolume(percent, muted) {
    this.video.volume = Math.max(0, Math.min(1, percent / 100));
    this.video.muted = muted;
  }

  // ---- Audio profil Mono/Stereo (Settings → Audio): downmix preko Web Audio API-ja (Q-86)
  setMono(mono) {
    if (!this.audioCtx) {
      if (!mono) return;
      this.audioCtx = new AudioContext();
      this.source = this.audioCtx.createMediaElementSource(this.video);
      this.splitter = this.audioCtx.createChannelSplitter(2);
      this.merger = this.audioCtx.createChannelMerger(2);
      this.half = [this.audioCtx.createGain(), this.audioCtx.createGain()];
      this.half.forEach((g) => { g.gain.value = 0.5; });
    }
    this.source.disconnect();
    this.splitter.disconnect();
    this.half.forEach((g) => g.disconnect());
    if (mono) {
      this.source.connect(this.splitter);
      for (let ch = 0; ch < 2; ch++) {
        this.splitter.connect(this.half[ch], ch);
        this.half[ch].connect(this.merger, 0, 0);
        this.half[ch].connect(this.merger, 0, 1);
      }
      this.merger.connect(this.audioCtx.destination);
    } else {
      this.source.connect(this.audioCtx.destination);
    }
  }
}
