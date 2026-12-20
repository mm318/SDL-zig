# SDL2 for Zig

SDL **2.32.10**, packaged for Zig **0.17.1**. The `release-2.32.x` branch
contains a trimmed SDL2 source distribution.

## Provenance

- Upstream: https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10
- Source archive: `SDL2-2.32.10.tar.gz`
- SHA-256: `5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165`
- Upstream commit: `5d249570393f7a37e037abf22cd6012a4cc56a71`
- Header templates use `.in` filenames and Zig's built-in config-header step.
- Linux includes pthread condition variables, as required by SDL 1.2 compatibility.
- Upstream licensing is preserved in [LICENSE.txt](LICENSE.txt).

## Package interface

Pin a commit of this branch as a Zig dependency. The package provides the
`SDL2` static-library artifact and the `sdl` module of translated C bindings.
Installed public headers live under `SDL2/`.

```zig
const sdl = b.dependency("sdl", .{
    .target = target,
    .optimize = optimize,
});
app.root_module.linkLibrary(sdl.artifact("SDL2"));
app.root_module.addImport("sdl2", sdl.module("sdl"));
```

Supported targets are Linux, Windows desktop, macOS, and Emscripten.
Other operating systems and Android ABIs are rejected explicitly.

For Emscripten, pass `.emscripten_include` as a `std.Build.LazyPath` pointing
to the installed SDK's `upstream/emscripten/cache/sysroot/include`. The caller
links the resulting archive with `emcc` or `em++`.

| Option | Default | Purpose |
| --- | --- | --- |
| `target`, `optimize` | Standard Zig build options | Select the compilation target and optimization mode. |
| `emscripten_include` | Unset | Emscripten sysroot headers for SDL and its translated bindings. |
| `emscripten_pthreads` | `true` | Use pthread-backed Emscripten threading; set `false` for a single-threaded application. |
| `audio_driver_pulse` | `true` | Enable the Linux PulseAudio backend. |

The build also exposes its existing Linux driver options through `zig build --help`.
Pthread-enabled browser applications must use matching linker/thread settings
and cross-origin isolation. Single-threaded applications should pass
`.emscripten_pthreads = false`.

## Building directly

```sh
zig build -Doptimize=fast
zig build -Dtarget=wasm32-emscripten -Doptimize=fast \
  -Dcpu=baseline+atomics+bulk_memory \
  -Demscripten_include=/path/to/emsdk/upstream/emscripten/cache/sysroot/include
```

Run the audio conversion regression without an audio device:

```sh
zig build test-audio -Doptimize=fast
```
