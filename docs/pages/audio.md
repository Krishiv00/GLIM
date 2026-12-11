# Audio

GLIM plays sound through OpenAL. There are two playable types and one device object:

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
> Create the `AudioDevice` **before** any `Sound` or `Music`, and keep it alive until they are destroyed (declare it first in `main`). Creating a `Sound` with no device throws `std::runtime_error("AudioDevice: no instance exists...")`, and a second device throws too.

## Supported formats

| Format | Notes |
|---|---|
| WAV | Uncompressed PCM, 8 or 16 bit, mono or stereo |
| MP3 | Decoded with minimp3 |

The format is detected from the file's first bytes, not its extension. A missing file or an unsupported format throws `std::runtime_error`.

## Controls (`Sound` and `Music`)

Both derive from `gl::AudioSource`, so they share one interface:

| Method | Description |
|---|---|
| `Play()` | Start from the beginning |
| `Pause()` | Pause at the current position |
| `Resume()` | Continue after `Pause()` (does nothing if not paused) |
| `Stop()` | Stop and rewind |
| `SetVolume(float)` / `GetVolume()` | `1.0` is full volume; `0` is silent; values above `1` may amplify, depending on the OpenAL implementation |
| `SetPitch(float)` / `GetPitch()` | Speed and pitch multiplier, `1.0` is normal |
| `SetLoop(bool)` | Repeat when finished |
| `IsPlaying()`, `IsPaused()`, `IsStopped()` | State queries |

## Sound

```cpp
gl::Sound shot;                        // empty
shot.LoadFromFile("assets/shot.wav");  // throws on failure
shot.Play();
```

`Sound` is movable, so you can keep it in a `std::vector` or `std::map`.

One `Sound` has one playback voice: calling `Play()` while it is already playing restarts it. For overlapping effects (rapid gunfire), load the same file into several `Sound` objects and rotate through them:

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

`Music` keeps only a couple of small buffers in memory and refills them from a background thread, so a 10-minute track costs almost no RAM. It can't be copied or moved. Create it where it will live (a variable in `main`, or a member).

`Music::SetLoop` is the one to use on music objects; it makes the stream restart from the beginning when it ends.

## Changing audio devices

`AudioDevice` checks about once per second whether the system default output changed (headphones plugged in, for example). If it did, it reopens the device and re-creates all playing sources, restoring their volume, pitch, loop flag and playback position. You don't need to do anything.

## Member reference

| Class | Members |
|---|---|
| `AudioDevice` | `AudioDevice()` (throws if one exists), `static AudioDevice& instance()` |
| `Sound` | `Sound()`, `explicit Sound(path)`, `void LoadFromFile(path)`, `Play()`, plus the shared controls. Movable. |
| `Music` | `Music()`, `explicit Music(path)`, `void LoadFromFile(path)`, `Play()`, `Pause()`, `Resume()`, `Stop()`, `SetLoop(bool)`, plus the shared controls. Not movable. |
