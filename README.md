# Qt Quick 3D Jolt Physics

Qt Quick 3D Jolt Physics provides a high-level API for physics simulation in Qt Quick 3D, built on [Jolt Physics](https://github.com/jrouwe/JoltPhysics). It supports rigid bodies, characters, constraints, vehicles, ragdolls and soft bodies, and runs on desktop and WebAssembly. The API is modeled after Qt Quick 3D Physics, but it is a separate module: `import QtQuick3D.JoltPhysics`.

<p align="center">
  <img src="demo.gif" alt="Qt Quick 3D Jolt Physics demo" width="640">
</p>

## Building

The module is built like any other Qt module repository, against a Qt installation of the version given in `.cmake.conf`:

```bash
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.12.0/gcc_64
cmake --build build --parallel
cmake --install build
```

After that the module is available as `import QtQuick3D.JoltPhysics` in QML and as `find_package(Qt6 COMPONENTS Quick3DJoltPhysics)` in CMake. Pass `-DQT_BUILD_EXAMPLES=ON` to build the `gallery` example; the other examples in `examples/quick3djoltphysics` are built from their own directories against the installed module.

For WebAssembly, point `CMAKE_PREFIX_PATH` at a Qt wasm kit and add `-DCMAKE_TOOLCHAIN_FILE=/path/to/emsdk/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake`.

## Reporting Issues

If you encounter any issues while using Qt Quick 3D Jolt Physics, you can report them on the [GitHub issue tracker](https://github.com/glazunov999/qtquick3djoltphysics/issues).

## License

Qt Quick 3D Jolt Physics is available under the [MIT License](LICENSE). It bundles [Jolt Physics](https://github.com/jrouwe/JoltPhysics), also available under the MIT License. Some example assets are derived from Qt Quick 3D Physics examples under the BSD-3-Clause license; the attributions can be found in [examples/ATTRIBUTION.md](examples/ATTRIBUTION.md).
