# Clock and Profiler

`gl::Clock` measures delta time and elapsed time, and `gl::Profiler` reports FPS and frame timing.

```cpp
#include "GLIM/Graphics.hpp"   // includes System/Clock.hpp and Profiler.hpp
```

## Clock

A stopwatch that starts when it is created. Time is returned in **seconds** as a `float`.

| Method | Description |
|---|---|
| `float GetElapsedTime() const` | Seconds since the clock started or was last restarted |
| `float Restart()` | Returns the elapsed seconds **and** starts counting from zero |

```cpp
gl::Clock clock;

while (window.IsOpen()) {
    const float dt = clock.Restart();
}
```

## Profiler

Counts frames and reports the average FPS over a time interval.

```cpp
gl::Profiler profiler(1.f);   // report once per second

while (window.IsOpen()) {
    if (profiler.Tick()) {
        window.SetMetadata("FPS: " + std::to_string(profiler.GetAverageFPS()));
    }
}
```

| Member | Description |
|---|---|
| `Profiler()` | Interval of 1 second |
| `explicit Profiler(float interval)` | Interval in seconds |
| `bool Tick()` | Call **once per frame**. Returns `true` when an interval has just finished and the average was updated. |
| `unsigned int GetAverageFPS() const` | The average from the last finished interval (`0` before the first one) |
