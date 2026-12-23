// Runs the pedal's engine (WebAssembly) on the browser's audio thread.
class LoomProcessor extends AudioWorkletProcessor {
  constructor({ processorOptions }) {
    super();
    const instance = new WebAssembly.Instance(new WebAssembly.Module(processorOptions.wasm));
    const e = (this.engine = instance.exports);
    e._initialize();
    e.init(sampleRate);
    this.bind();
    this.fading = false;
    this.alive = true;
    this.quiet = Infinity; // samples of silence so far; nothing has played yet
    this.port.onmessage = ({ data }) => {
      if (data.type === "play") {
        e.play(data.preset, data.midi);
        this.fading = false;
        this.quiet = 0;
      } else if (data.type === "stop") {
        e.stop();
        this.fading = true;
      } else if (data.type === "close") {
        this.alive = false;
      }
    };
  }

  bind() {
    const { memory, left, right } = this.engine;
    this.left = new Float32Array(memory.buffer, left(), 256);
    this.right = new Float32Array(memory.buffer, right(), 256);
  }

  process(_, [out]) {
    // two seconds of silence after Stop: rest until the next Start
    if (this.quiet > 2 * sampleRate) return this.alive;
    const n = out[0].length; // 128 today, may become variable
    for (let done = 0; done < n; done += 256) {
      const len = Math.min(256, n - done);
      this.engine.process(len);
      out[0].set(this.left.subarray(0, len), done);
      if (out[1]) out[1].set(this.right.subarray(0, len), done);
    }
    if (this.fading) {
      const sounding = this.engine.sounding();
      if (!sounding && this.quiet === 0) this.port.postMessage("silent");
      let peak = 0;
      for (const x of out[0]) peak = Math.max(peak, Math.abs(x));
      // the pad is gone, but the hall may still ring
      if (!sounding) this.quiet = peak < 1e-5 ? this.quiet + n : 1;
    }
    return this.alive;
  }
}
registerProcessor("loom-engine", LoomProcessor);
