// Builds dist/loom-pedal.js, one file with everything in it:
//   node build.mjs
// Needs a clang that can make WebAssembly. Default is Zig's ("zig c++"); set
// WASM_CXX for another command, e.g. WASM_CXX="python3 -m ziglang c++".
import { execFileSync } from "node:child_process";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

const here = fileURLToPath(new URL(".", import.meta.url));
const read = (path, encoding) => readFileSync(join(here, path), encoding);

// the engine
const temp = mkdtempSync(join(tmpdir(), "loom-"));
const wasmFile = join(temp, "engine.wasm");
const [cxx, ...cxxArgs] = (process.env.WASM_CXX || "zig c++").split(" ");
execFileSync(cxx, [...cxxArgs, "-target", "wasm32-wasi", "-mexec-model=reactor", "-std=c++20", "-O3", "-msimd128",
  "-fno-exceptions", "-fno-rtti", "-s", join(here, "src/engine.cpp"), join(here, "../../Presets.cpp"), "-o", wasmFile],
  { stdio: "inherit" });
const wasm = readFileSync(wasmFile);
rmSync(temp, { recursive: true });

// the names of the sounds, from Presets.cpp
const e = new WebAssembly.Instance(new WebAssembly.Module(wasm)).exports;
e._initialize();
const presets = Array.from({ length: e.preset_count() }, (_, i) => {
  const bytes = new Uint8Array(e.memory.buffer, e.preset_name(i), 5);
  return String.fromCharCode(...bytes.subarray(0, bytes.indexOf(0)));
});

const webp = (name) => "data:image/webp;base64," + read(`assets/${name}.webp`, "base64");
const geometry = JSON.parse(read("assets/geometry.json", "utf8"));
const assets = {
  geometry,
  presets,
  font: JSON.parse(read("assets/font.json", "utf8")).columns,
  pedal: webp("pedal"),
  pressed: Object.fromEntries(Object.keys(geometry.switches).map((s) => [s, webp(`pressed-${s}`)])),
  worklet: read("src/worklet.js", "utf8"),
  wasm: wasm.toString("base64"),
};

const banner = `// LOOM pedal web component. Built by web/pedal/build.mjs, don't edit.
// GPL-3.0, source: https://github.com/jlsmkr/infinityDrone
// The display font comes from the Adafruit GFX Library:
/*
${read("assets/font-LICENSE.txt", "utf8").trim()}
*/
`;
mkdirSync(join(here, "dist"), { recursive: true });
const out = `${banner}const ASSETS = ${JSON.stringify(assets)};\n${read("src/loom-pedal.js", "utf8")}`;
writeFileSync(join(here, "dist/loom-pedal.js"), out);
console.log(`dist/loom-pedal.js: ${Math.round(out.length / 1024)} KB, sounds: ${presets.join(", ")}`);
