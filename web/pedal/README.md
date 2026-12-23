# `<loom-pedal>` – the pedal in the browser

A virtual LOOM pedal for a website. It looks like the 3D model of the enclosure, has the same five switches, display and volume knob, and plays the **same sound engine** as the real pedal: `Engine.h` and `Presets.cpp`, compiled to WebAssembly. No recordings, no other libraries.

## Putting it on a page

Everything is in one file, `dist/loom-pedal.js` (about 250 KB). Copy it into the website and add:

```html
<script type="module" src="/loom-pedal.js"></script>

<loom-pedal style="width: min(100%, 800px)"></loom-pedal>
```

It fits any width, and its background is transparent. The page must be served over `https` (or `localhost`), or the browser won't allow the audio engine. With a Content Security Policy, allow `script-src blob: 'wasm-unsafe-eval'`, `img-src data:` and inline styles.

The sound only starts after a click on START, because browsers don't allow it earlier.

## Controlling it from the page

| | |
|---|---|
| Attribute / property `volume` | the knob, 0 to 1 (default 0.7) |
| `start()`, `stop()`, `nextPreset()`, `keyDown()`, `keyUp()` | the five switches; the first `start()` must come from a click |
| `state` | what the display shows, e.g. `{ playing: true, fading: false, current: { sound: "WARM", key: "A" }, next: { sound: "DEEP", key: "D" } }` |
| Event `loom-change` | after every change, with `state` in `event.detail` |
| Event `loom-error` | the audio could not start, with the error in `event.detail` |

## Trying it out

```bash
python3 -m http.server 8000 --directory web/pedal
```

Then open http://localhost:8000/demo.html.

## Building

After changing the sounds or the engine, build `dist/loom-pedal.js` again and copy it to the website. This needs Node and [Zig](https://ziglang.org) as the compiler for WebAssembly:

```bash
node web/pedal/build.mjs
```

Without a Zig installation: `pip install ziglang` and put `WASM_CXX="python3 -m ziglang c++"` in front.

The switches and the display follow `InfinityDrone.ino`, but are written again in `src/loom-pedal.js`. If their behaviour changes there, change it here too.

The pictures in `assets/` are only needed again when the enclosure changes. They are rendered with Blender from `hardware/enclosure`:

```bash
blender -b -P web/pedal/render.py -- hardware/enclosure web/pedal/assets
```
