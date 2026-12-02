// Model (MVP): sva komunikacija sa C++ middleware-om — REST (fetch) i SSE događaji (EventSource).
// Ugovor: specification/interfaces.md, Sek. 4.

export class ApiError extends Error {
  constructor(status, code, message, details) {
    super(message);
    this.status = status;
    this.code = code;
    this.details = details;
  }
}

export class Model {
  constructor() {
    this.requestCounter = 0;      // request_id dodeljuje UI (Q-46)
    this.handlers = new Map();    // ime događaja → [funkcije]
    this.events = null;
  }

  nextRequestId() {
    this.requestCounter += 1;
    return this.requestCounter;
  }

  // ---- REST
  async call(method, path, body) {
    const options = { method, headers: {} };
    if (body !== undefined) {
      options.headers['Content-Type'] = 'application/json';
      options.body = JSON.stringify(body);
    }
    let response;
    try {
      response = await fetch(path, options);
    } catch (e) {
      throw new ApiError(0, 'NETWORK', 'Middleware nije dostupan');
    }
    const text = await response.text();
    const data = text ? JSON.parse(text) : {};
    if (!response.ok) {
      const err = data.error || {};
      throw new ApiError(response.status, err.code || 'ERROR', err.message || 'Greška', err.details);
    }
    return data;
  }

  get(path) { return this.call('GET', path); }
  post(path, body = {}) { return this.call('POST', path, body); }
  put(path, body) { return this.call('PUT', path, body); }
  del(path) { return this.call('DELETE', path); }

  session() { return this.get('/api/session'); }
  login(username, password) { return this.post('/api/auth/login', { username, password }); }
  logout() { return this.post('/api/auth/logout', { save_active_recording: true }); }
  channels() { return this.get('/api/channels'); }
  zap(channelId, requestId) { return this.post('/api/zap', { request_id: requestId, channel_id: channelId }); }
  epg(channelId) { return this.get(`/api/epg?channel_id=${encodeURIComponent(channelId)}`); }
  status() { return this.get('/api/status'); }

  recordStart() { return this.post('/api/record/start', { request_id: this.nextRequestId() }); }
  recordPause() { return this.post('/api/record/pause'); }
  recordResume() { return this.post('/api/record/resume'); }
  recordStop() { return this.post('/api/record/stop'); }
  recordSave(recordingId, name, location) { return this.post('/api/record/save', { recording_id: recordingId, name, location }); }

  recordings() { return this.get('/api/recordings'); }
  play(id) { return this.post(`/api/recordings/${id}/play`, { request_id: this.nextRequestId() }); }
  copy(id, name, location) { return this.post(`/api/recordings/${id}/copy`, { request_id: this.nextRequestId(), name, location }); }
  cut(id, side, seconds) { return this.post(`/api/recordings/${id}/cut`, { request_id: this.nextRequestId(), side, seconds }); }
  remove(id) { return this.del(`/api/recordings/${id}`); }

  settings() { return this.get('/api/settings'); }
  saveSettings(changes) { return this.put('/api/settings', changes); }
  storage() { return this.get('/api/storage'); }

  schedule() { return this.get('/api/schedule'); }
  scheduleAdd(item) { return this.post('/api/schedule', item); }
  scheduleCancel(id) { return this.del(`/api/schedule/${id}`); }
  scheduleDecide(id, action) { return this.post(`/api/schedule/${id}/decision`, { action }); }
  scheduleExtend(id, end) { return this.post(`/api/schedule/${id}/extend`, { end }); }

  // ---- SSE događaji (GET /api/events); EventSource se sam ponovo povezuje
  on(name, handler) {
    if (!this.handlers.has(name)) {
      this.handlers.set(name, []);
      if (this.events) this.events.addEventListener(name, (e) => this.dispatch(name, e));
    }
    this.handlers.get(name).push(handler);
  }

  dispatch(name, messageEvent) {
    let data = {};
    try { data = JSON.parse(messageEvent.data); } catch (e) { /* prazno */ }
    for (const handler of this.handlers.get(name) || []) handler(data);
  }

  connectEvents() {
    this.events = new EventSource('/api/events');
    for (const name of this.handlers.keys()) {
      this.events.addEventListener(name, (e) => this.dispatch(name, e));
    }
  }
}
