# dates

Library dealing with dates in UTC and 64 bit integer format.

# to build

```
cmake -S . -B build
cmake --build build
ctest -- test-dir build
make test
```

In your CMakeLists.txt you can use like this

```
FetchContent_Declare(
  dates
  GIT_REPOSITORY https://github.com/visualopsholdings/dates.git
  GIT_TAG main
)
FetchContent_MakeAvailable(dates)

include_directories(${dates_SOURCE_DIR}/include)
```

Then use "DatesLib" in your target libraries.

# Windows

powershell

```
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
setx VCPKG_ROOT C:\vcpkg
```

To build:

```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
```
