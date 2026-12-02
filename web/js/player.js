// Omotač oko Shaka Player-a (Media Player sloj): Live TV i reprodukcija snimka.
// Shaka dobija samo LOKALNE manifeste sa 127.0.0.1:8091 — ključeve nikad ne vidi (AD-02).

export class Player {
  constructor(videoElement) {
    this.video = videoElement;
    shaka.polyfill.installAll();
    this.shaka = new shaka.Player();
    this.shaka.attach(this.video);
    this.shaka.configure({
      // Adaptive streaming: kvalitet bira middleware (meri stvarnu mrežu ka head-end-u), a ne Shaka — ona čita
      // segmente sa 127.0.0.1 i merila bi samo brzinu localhost-a (Q-132, TR-SW-30).
      abr: { enabled: false },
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
  // height: kvalitet koji je middleware izabrao (Live) — Shaka od starta traži baš njega. Koristi se
  // abr.restrictions (utiče samo na početni izbor); globalni `restrictions` bi u Shaka 5 trajno izbacio
  // ostale kvalitete iz manifesta, pa kasniji prelazak (setVideoHeight) ne bi bio moguć.
  async load(url, startTime, height) {
    const token = ++this.loadToken;
    this.wantHeight = height || null;
    const any = { minHeight: 0, maxHeight: Infinity };
    this.shaka.configure({ abr: { restrictions: height ? { minHeight: height, maxHeight: height } : any } });
    try {
      await this.shaka.load(url, startTime);
      this.shaka.configure({ abr: { restrictions: any } });
      if (token !== this.loadToken) return false;
      if (this.wantHeight) this.setVideoHeight(this.wantHeight);   // kvalitet promenjen dok je trajalo učitavanje
      await this.video.play().catch(() => {});
      return true;
    } catch (e) {
      if (token === this.loadToken) console.warn('Učitavanje nije uspelo', url, e.code);
      return false;
    }
  }

  // Prelazak na kvalitet koji je javio middleware (SSE QUALITY_CHANGED). Bafer se ne briše: već preuzeti
  // segmenti se odgledaju, a sledeći stižu u novom kvalitetu (promena na granici segmenta).
  setVideoHeight(height) {
    this.wantHeight = height;
    const tracks = this.shaka.getVariantTracks();
    const target = tracks.find((t) => t.height === height);
    if (!target || target.active) return false;
    this.shaka.selectVariantTrack(target, false);
    return true;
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
