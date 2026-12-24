// Runs the ROM in binjgb: picture, sound, buttons and battery memory.
const TICKS_PER_SECOND = 4194304;
const NEW_FRAME = 1, AUDIO_FULL = 2, DONE = 4;
const AUDIO_FRAMES = 2048, LATENCY = 0.08;
const MAX_STEP = 5 / 60;            // after a hiccup, never race to catch up
const COLORS = 0;                   // as drawn; 2 imitates a real screen, but turns the brand blue green

export class Emulator {
  constructor(module, rom, canvas, ram, onSave) {
    this.m = module;
    this.onSave = onSave;
    const size = (rom.byteLength + 0x7fff) & ~0x7fff;
    const at = module._malloc(size);
    this.bytes(at, size).fill(0).set(new Uint8Array(rom));
    this.sound = new AudioContext();
    this.gain = this.sound.createGain();
    this.gain.connect(this.sound.destination);
    this.e = module._emulator_new_simple(at, size, this.sound.sampleRate, AUDIO_FRAMES, COLORS);
    if (!this.e) throw new Error("The game file did not load");
    module._emulator_set_default_joypad_callback(this.e, module._joypad_new());
    if (ram) this.battery((file, data) => {
      if (data.length !== ram.length) return;
      data.set(ram);
      module._emulator_read_ext_ram(this.e, file);
    });
    this.ctx = canvas.getContext("2d");
    this.image = this.ctx.createImageData(160, 144);
    this.running = false;
    this.frame = this.frame.bind(this);
  }

  // Memory can move when it grows, so take a fresh view every time.
  bytes(at, size) { return new Uint8Array(this.m.HEAP8.buffer, at, size); }

  battery(use) {
    const m = this.m, file = m._ext_ram_file_data_new(this.e);
    const out = use(file, this.bytes(m._get_file_data_ptr(file), m._get_file_data_size(file)));
    m._file_data_delete(file);
    return out;
  }

  ram() {
    return this.battery((file, data) => {
      this.m._emulator_write_ext_ram(this.e, file);
      return data.slice();
    });
  }

  press(button, down) { this.m[`_set_joyp_${button}`](this.e, down); }

  set muted(off) { this.gain.gain.value = off ? 0 : 0.5; }

  start() {
    if (this.running) return;
    this.running = true;
    this.last = 0;
    this.playAt = 0;
    this.sound.resume();
    requestAnimationFrame(this.frame);
  }

  stop() {
    this.running = false;
    this.sound.suspend();
  }

  frame(ms) {
    if (!this.running) return;
    requestAnimationFrame(this.frame);
    const step = Math.min((ms - (this.last || ms)) / 1000, MAX_STEP);
    this.last = ms;
    if (step > 0) this.run(step);
  }

  run(seconds) {
    const m = this.m;
    this.target = Math.max(this.target || 0, m._emulator_get_ticks_f64(this.e) - TICKS_PER_SECOND / 10)
      + seconds * TICKS_PER_SECOND;
    let event = 0, drawn = false;
    while (!(event & DONE)) {
      event = m._emulator_run_until_f64(this.e, this.target);
      if (event & NEW_FRAME) drawn = true;
      if (event & AUDIO_FULL) this.play();
    }
    if (drawn) {
      this.image.data.set(this.bytes(m._get_frame_buffer_ptr(this.e), 160 * 144 * 4));
      this.ctx.putImageData(this.image, 0, 0);
    }
    if (m._emulator_was_ext_ram_updated(this.e)) this.onSave();
  }

  play() {
    const now = this.sound.currentTime;
    if (this.sound.state !== "running") return;
    if (this.playAt < now) this.playAt = now + LATENCY;
    if (this.playAt > now + 0.3) return;    // the game runs ahead of the sound card: drop one
    const from = this.bytes(this.m._get_audio_buffer_ptr(this.e), AUDIO_FRAMES * 2);
    const clip = this.sound.createBuffer(2, AUDIO_FRAMES, this.sound.sampleRate);
    for (let side = 0; side < 2; side++) {
      const to = clip.getChannelData(side);
      for (let i = 0; i < AUDIO_FRAMES; i++) to[i] = from[2 * i + side] / 255;
    }
    const node = this.sound.createBufferSource();
    node.buffer = clip;
    node.connect(this.gain);
    node.start(this.playAt);
    this.playAt += clip.duration;
  }
}
