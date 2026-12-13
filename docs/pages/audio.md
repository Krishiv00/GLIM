# Audio

GLIM plays sound through OpenAL.

| Class | Use it for | How it works |
|---|---|---|
| `gl::AudioDevice` | Opening the speakers. Exactly one, created first. | Owns the OpenAL device and context |
| `gl::Sound` | Short effects (clicks, shots, footsteps) | Decoded fully into memory |
| `gl::Music` | Long tracks | Streamed from disk by a background thread |

```cpp
#include "GLIM/Audio.hpp"
```

## Quick start

```cpp
gl::AudioDevice audio;                 // first, and keep it alive

gl::Sound click("assets/click.wav");
gl::Music theme("assets/theme.mp3");
theme.SetLoop(true);
theme.SetVolume(0.5f);
theme.Play();

// later, e.g. in an event handler
click.Play();
```

> [!WARNING]
> Create the `AudioDevice` **before** any `Sound` or `Music` and keep it alive until they are destroyed (declare it first in `main`). Creating a source with no device throws `std::runtime_error`, and so does creating a second device.

## Loading

```cpp
gl::Sound shot;
if (!shot.LoadFromFile("assets/shot.wav")) {
    // reason is on std::cerr
}
```

`LoadFromFile` returns `false` and prints `[AUDIO ERROR] <reason>` to `std::cerr` on failure. It is `[[nodiscard]]`. The `Sound(path)` / `Music(path)` constructors ignore the result, so use the default constructor plus `LoadFromFile` when you need to check.

Loading again replaces the previous audio. On failure the object is left empty.

| Format | Notes |
|---|---|
| WAV | Uncompressed PCM, 8 or 16 bit, mono or stereo. Only the `data` chunk is played, other chunks are skipped. |
| MP3 | Decoded with minimp3 |

The format is detected from the file's first bytes, not the extension. A missing file, an unsupported format (ADPCM, float WAV, ...) or a broken header makes `LoadFromFile` return `false`.

## Controls

`Sound` and `Music` derive from `gl::AudioSource` and share this interface:

| Method | Description |
|---|---|
| `Play()` | Start from the beginning |
| `Pause()` | Pause at the current position |
| `Resume()` | Continue after `Pause()` (does nothing if not paused) |
| `Stop()` | Stop and rewind |
| `SetVolume(float)` / `GetVolume()` | `1.0` full, `0` silent. Negative values are clamped to `0`. Values above `1` may amplify, depending on OpenAL. |
| `SetPitch(float)` / `GetPitch()` | Speed and pitch multiplier, `1.0` is normal. Clamped to at least `0.01`. |
| `SetLoop(bool)` | Repeat when finished |
| `IsPlaying()`, `IsPaused()`, `IsStopped()` | State |

## Sound

```cpp
gl::Sound shot("assets/shot.wav");
shot.Play();
```

`Sound` is movable, so it can live in a `std::vector` or `std::map`. Loading into a `Sound` that is playing stops it first.

One `Sound` has one voice: `Play()` while playing restarts it. For overlapping effects, load the file into several `Sound` objects and rotate:

```cpp
std::vector<gl::Sound> shots;
for (int i = 0; i < 8; ++i) shots.emplace_back("assets/shot.wav");

size_t next = 0;
// on fire:
shots[next].Play();
next = (next + 1) % shots.size();
```

## Music

```cpp
gl::Music bgm("assets/theme.mp3");
bgm.SetLoop(true);
bgm.Play();
```

`Music` keeps two small buffers and refills them from a background thread, so a long track costs almost no RAM. It can't be copied or moved: create it where it will live (a local in `main` or a member).

`Music::SetLoop` restarts the stream from the beginning when it ends. When not looping, the source stops by itself after the last buffer has played.

## Changing audio devices

About once per second `AudioDevice` checks whether the system default output changed (headphones plugged in, for example). If it did, it reopens the device and recreates all sources, restoring volume, pitch, loop flag and position. Nothing to do on your side.

## Member reference

| Class | Members |
|---|---|
| `AudioDevice` | `AudioDevice()` (throws if one exists), `static AudioDevice& instance()` |
| `Sound` | `Sound()`, `explicit Sound(path)`, `bool LoadFromFile(path)`, `Play()`, shared controls. Movable. |
| `Music` | `Music()`, `explicit Music(path)`, `bool LoadFromFile(path)`, `Play()`, `Pause()`, `Resume()`, `Stop()`, `SetLoop(bool)`, shared controls. Not movable. |
