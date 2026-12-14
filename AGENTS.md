# Repository guide

## Code layout

- Event registration methods are declared in `include/UVEventLoop.h` and
  implemented in `src/UVEventLoop.cpp`. When changing registration behavior,
  check the corresponding `EventSource*` interface and `UVSource*` implementation.
- `UVLoop` manages the underlying libuv loop. When changing an event source's
  lifetime, check when its libuv handle closes and whether callbacks can still
  access the objects they reference.
- Add new implementation files to the `uvloop` target in the root
  `CMakeLists.txt`. The usage example lives in `example/main.cpp`.

## Verify changes

On Linux, run the following commands from the repository root.

```sh
cmake -S . -B build -DUVLOOP_BUILD_EXAMPLE=ON
cmake --build build
./build/uvloop_example
```

The example should exit on its own with status 0. For changes to timers, I/O,
or asynchronous notifications, also verify the affected callback behavior.

## Commit messages

Follow the existing English subject format `area: Imperative summary`, as in
`loop: Handle timer shutdown`. Keep each commit focused on one change. Use the
body to explain the motivation and any change in behavior when needed.
