// <loom-pedal>: the LOOM pedal as a web component. It behaves like
// InfinityDrone.ino and plays the same sound engine, see README.md.
// ASSETS (engine, pictures, font, preset names) is put in front by build.mjs.
const NOTE_NAMES = ["C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"];
const LOWEST = 61, HIGHEST = 72; // C#4 ... C5, as on the pedal
const { geometry: GEO, presets: PRESETS, font: FONT } = ASSETS;
const pct = (v) => `${+(v * 100).toFixed(4)}%`;
const place = ([x, y, w, h]) => `left:${pct(x)};top:${pct(y)};width:${pct(w)};height:${pct(h)}`;

const SWITCHES = [
  ["stop", "Stop", "stop"],
  ["start", "Start", "start"],
  ["key-down", "Key down", "keyDown"],
  ["preset", "Next sound", "nextPreset"],
  ["key-up", "Key up", "keyUp"],
];

const TEMPLATE = `
<style>
  :host { display: block; max-width: ${GEO.width}px; }
  :host([hidden]) { display: none; }
  .pedal { position: relative; aspect-ratio: ${GEO.width} / ${GEO.height}; user-select: none; -webkit-user-select: none; }
  .photo { position: absolute; inset: 0; width: 100%; height: 100%; pointer-events: none; }
  .stage { position: absolute; left: 0; top: 0; width: 0; height: 0; transform-origin: 0 0; pointer-events: none; }
  canvas, .dial { position: absolute; left: 0; top: 0; transform-origin: 0 0; }
  canvas { width: 512px; height: 256px; }
  .dial { width: 240px; height: 240px; }
  .pointer { position: absolute; left: 114px; top: 30px; width: 12px; height: 72px; border-radius: 2px;
    background: #e4e4e2; transform-origin: 6px 90px; }
  button, .knob { position: absolute; margin: 0; padding: 0; border: 0; background: none; cursor: pointer;
    border-radius: 50%; -webkit-tap-highlight-color: transparent; }
  button { touch-action: manipulation; }
  button img { width: 100%; height: 100%; display: block; opacity: 0; pointer-events: none;
    -webkit-mask: radial-gradient(closest-side, #000 86%, transparent);
    mask: radial-gradient(closest-side, #000 86%, transparent); }
  button.down img { opacity: 1; }
  .knob { cursor: grab; touch-action: none; }
  .knob:active { cursor: grabbing; }
  :focus { outline: none; }
  :focus-visible { outline: 3px solid #2f6fed; outline-offset: 2px; }
  .status { position: absolute; width: 1px; height: 1px; overflow: hidden; clip-path: inset(50%); white-space: nowrap; }
</style>
<div class="pedal" role="group" aria-label="LOOM drone pad pedal">
  <img class="photo" alt="" draggable="false" src="${ASSETS.pedal}">
  <div class="stage">
    <canvas width="1024" height="512" aria-hidden="true"></canvas>
    <div class="dial"><div class="pointer"></div></div>
  </div>
  ${SWITCHES.map(([id, label, action]) => `<button type="button" data-action="${action}" aria-label="${label}"
    style="${place(GEO.switches[id])}"><img alt="" draggable="false" src="${ASSETS.pressed[id]}"></button>`).join("")}
  <div class="knob" role="slider" tabindex="0" aria-label="Volume" aria-valuemin="0" aria-valuemax="100"
    style="${place(GEO.knob)}"></div>
  <div class="status" role="status"></div>
</div>`;

// CSS matrix that puts a w x h box onto four points (top left, clockwise)
function onto(w, h, [[x0, y0], [x1, y1], [x2, y2], [x3, y3]]) {
  const dx1 = x1 - x2, dx2 = x3 - x2, dx3 = x0 - x1 + x2 - x3;
  const dy1 = y1 - y2, dy2 = y3 - y2, dy3 = y0 - y1 + y2 - y3;
  const det = dx1 * dy2 - dx2 * dy1;
  const g = (dx3 * dy2 - dx2 * dy3) / det, k = (dx1 * dy3 - dx3 * dy1) / det;
  const m = [
    (x1 - x0 + g * x1) / w, (y1 - y0 + g * y1) / w, 0, g / w,
    (x3 - x0 + k * x3) / h, (y3 - y0 + k * y3) / h, 0, k / h,
    0, 0, 1, 0,
    x0, y0, 0, 1,
  ];
  return `matrix3d(${m.map((v) => +v.toFixed(9)).join(",")})`;
}
const pixels = (points) => points.map(([x, y]) => [x * GEO.width, y * GEO.height]);

class LoomPedal extends HTMLElement {
  static observedAttributes = ["volume"];

  #current = null; // { preset, midi } that plays (or fades out)
  #next = { preset: 0, midi: 69 };
  #stopped = true;
  #fading = false;
  #volume = 0.7;
  #audio = null; // { context, gain, ready }
  #node = null;
  #root = this.attachShadow({ mode: "open" });
  #resize = new ResizeObserver(() => this.#fit());

  constructor() {
    super();
    this.#root.innerHTML = TEMPLATE;
    const $ = (s) => this.#root.querySelector(s);
    $("canvas").style.transform = onto(512, 256, pixels(GEO.display));
    $(".dial").style.transform = onto(240, 240, pixels(GEO.knobTop));
    for (const button of this.#root.querySelectorAll("button")) this.#wireSwitch(button);
    this.#wireKnob($(".knob"));
    this.#showVolume();
    this.#draw();
  }

  connectedCallback() {
    this.#resize.observe(this);
    this.#fit();
  }

  disconnectedCallback() {
    this.#resize.disconnect();
    // moved within the page: keep playing; removed: shut the audio down
    queueMicrotask(() => { if (!this.isConnected) this.#close(); });
  }

  attributeChangedCallback(_, __, value) {
    if (value !== null && value.trim() !== "" && Number.isFinite(+value)) this.volume = +value;
  }

  // ---- what the five switches do (as loop() in InfinityDrone.ino) ----
  start() {
    const { preset, midi } = this.#next;
    this.#openAudio();
    // already playing exactly this: a double tap must not restart the fade-in
    if (!this.#stopped && this.#current.preset === preset && this.#current.midi === midi) return;
    this.#current = { preset, midi };
    this.#stopped = this.#fading = false;
    this.#send({ type: "play", preset, midi });
    this.#changed();
  }
  stop() {
    if (this.#stopped) return;
    this.#stopped = this.#fading = true;
    this.#send({ type: "stop" });
    this.#changed();
  }
  nextPreset() {
    this.#next.preset = (this.#next.preset + 1) % PRESETS.length;
    this.#changed();
  }
  keyDown() {
    this.#next.midi = this.#next.midi > LOWEST ? this.#next.midi - 1 : HIGHEST;
    this.#changed();
  }
  keyUp() {
    this.#next.midi = this.#next.midi < HIGHEST ? this.#next.midi + 1 : LOWEST;
    this.#changed();
  }

  /** Volume knob, 0..1 */
  get volume() { return this.#volume; }
  set volume(v) {
    if (!Number.isFinite(+v)) return;
    this.#volume = Math.min(1, Math.max(0, +v));
    this.#showVolume();
    if (this.#audio) this.#audio.gain.gain.setTargetAtTime(this.#gain(), this.#audio.context.currentTime, 0.03);
  }

  /** What the display shows: { playing, fading, current, next } */
  get state() {
    const name = (s) => s && { sound: PRESETS[s.preset], key: NOTE_NAMES[s.midi % 12] };
    return {
      playing: !this.#stopped,
      fading: this.#fading,
      current: this.#stopped && !this.#fading ? null : name(this.#current),
      next: name(this.#next),
    };
  }

  // ---- audio ----
  #gain() { return this.#volume ** 2; } // roughly a log pot

  // The browser only allows sound after a click, so this waits for Start.
  #openAudio() {
    if (!this.#audio) {
      // play on iPhones even when the ring switch is on silent
      if (navigator.audioSession) navigator.audioSession.type = "playback";
      const context = new AudioContext({ sampleRate: 48000, latencyHint: "playback" });
      const gain = new GainNode(context, { gain: this.#gain() });
      gain.connect(context.destination);
      const url = URL.createObjectURL(new Blob([ASSETS.worklet], { type: "text/javascript" }));
      const audio = (this.#audio = { context, gain });
      audio.ready = context.audioWorklet.addModule(url).then(() => {
        if (this.#audio !== audio) return; // closed in the meantime
        const node = new AudioWorkletNode(context, "loom-engine", {
          numberOfInputs: 0,
          outputChannelCount: [2],
          processorOptions: { wasm: Uint8Array.from(atob(ASSETS.wasm), (c) => c.charCodeAt(0)) },
        });
        node.port.onmessage = () => this.#silent();
        node.onprocessorerror = () => this.#failed(new Error("the sound engine stopped"));
        node.connect(gain);
        this.#node = node;
      }).finally(() => URL.revokeObjectURL(url));
      audio.ready.catch((error) => this.#failed(error));
    }
    this.#audio.context.resume().catch(() => {});
  }

  #send(message) {
    // in order, also while the engine is still loading
    this.#audio?.ready.then(() => this.#node?.port.postMessage(message), () => {});
  }

  #silent() {
    // the pad has faded out: clear the left half of the display
    if (!this.#fading) return;
    this.#fading = false;
    this.#changed();
  }

  #failed(error) {
    console.error("<loom-pedal>:", error);
    this.#close();
    this.dispatchEvent(new CustomEvent("loom-error", { detail: error, bubbles: true, composed: true }));
  }

  #close() {
    if (!this.#audio) return;
    this.#node?.port.postMessage({ type: "close" });
    this.#audio.context.close().catch(() => {});
    this.#audio = this.#node = null;
    this.#stopped = true;
    this.#fading = false;
    this.#changed();
  }

  // ---- looks ----
  #changed() {
    this.#draw();
    const { playing, fading, current, next } = this.state;
    const now = playing ? `Playing ${current.sound} in ${current.key}.` : fading ? "Fading out." : "Stopped.";
    this.#root.querySelector(".status").textContent = `${now} Next: ${next.sound} in ${next.key}.`;
    this.dispatchEvent(new CustomEvent("loom-change", { detail: this.state, bubbles: true, composed: true }));
  }

  #fit() {
    const scale = this.#root.querySelector(".pedal").clientWidth / GEO.width;
    this.#root.querySelector(".stage").style.transform = `scale(${scale})`;
  }

  // The 128 x 64 OLED, drawn as drawUi() does
  #draw() {
    const g = this.#root.querySelector("canvas").getContext("2d");
    const on = "#e9f3ff", off = "#020203", mid = 64, split = 21;
    g.setTransform(8, 0, 0, 8, 0, 0);
    g.fillStyle = off;
    g.fillRect(0, 0, 128, 64);
    const centered = (text, size, x, y, w, h) => {
      let px = x + Math.trunc((w - text.length * 6 * size) / 2);
      const py = y + Math.trunc((h - 8 * size) / 2);
      for (const c of text) {
        const at = (c.charCodeAt(0) - 32) * 5;
        for (let col = 0; col < 5; col++) {
          for (let row = 0; row < 8; row++) {
            if ((FONT[at + col] >> row) & 1) g.fillRect(px + col * size, py + row * size, size, size);
          }
        }
        px += 6 * size;
      }
    };
    const { playing, fading, current, next } = this.state;
    g.fillStyle = on;
    if (current) {
      centered(fading ? "..." : current.sound, 2, 0, 0, mid, split);
      centered(current.key, 3, 0, split, mid, 64 - split);
    }
    // inverted while a change is prepared and waits for Start
    if (!playing || next.sound !== current.sound || next.key !== current.key) {
      g.fillRect(mid, 0, 128 - mid, 64);
      g.fillStyle = off;
    }
    centered(next.sound, 2, mid, 0, 128 - mid, split);
    centered(next.key, 3, mid, split, 128 - mid, 64 - split);
  }

  #showVolume() {
    this.#root.querySelector(".pointer").style.transform = `rotate(${-135 + 270 * this.#volume}deg)`;
    this.#root.querySelector(".knob").setAttribute("aria-valuenow", Math.round(this.#volume * 100));
  }

  #wireSwitch(button) {
    let since = 0, timer;
    const down = () => { clearTimeout(timer); since = performance.now(); button.classList.add("down"); };
    // stays down long enough to be seen
    const up = () => { timer = setTimeout(() => button.classList.remove("down"), Math.max(0, 120 - (performance.now() - since))); };
    button.addEventListener("pointerdown", (e) => { if (e.button === 0) down(); });
    for (const type of ["pointerup", "pointercancel", "pointerleave"]) button.addEventListener(type, up);
    button.addEventListener("click", (e) => {
      if (e.detail === 0) { down(); up(); } // keyboard
      this[button.dataset.action]();
    });
  }

  #wireKnob(knob) {
    let drag = null;
    knob.addEventListener("pointerdown", (e) => {
      if (e.button !== 0) return;
      knob.setPointerCapture(e.pointerId);
      drag = { x: e.clientX, y: e.clientY };
    });
    knob.addEventListener("pointermove", (e) => {
      if (!drag) return;
      this.volume += (e.clientX - drag.x + drag.y - e.clientY) / 200; // up or right: louder
      drag = { x: e.clientX, y: e.clientY };
    });
    for (const type of ["pointerup", "pointercancel"]) knob.addEventListener(type, () => { drag = null; });
    knob.addEventListener("keydown", (e) => {
      const step = { ArrowUp: 0.05, ArrowRight: 0.05, ArrowDown: -0.05, ArrowLeft: -0.05, PageUp: 0.2, PageDown: -0.2, Home: -1, End: 1 }[e.key];
      if (!step) return;
      e.preventDefault();
      this.volume += step;
    });
  }
}

if (!customElements.get("loom-pedal")) customElements.define("loom-pedal", LoomPedal);
export { LoomPedal };
