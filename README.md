# dates

Library dealing with dates in UTC and 64 bit integer format.

# to build

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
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

You need VCPKG.

```
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
```

You will also need to do this in Powershell:

```
[System.Environment]::SetEnvironmentVariable("VCPKG_ROOT", "C:\vcpkg", "User")
```

## License

Dates is licensed under [version 3 of the GNU General Public License] contained in LICENSE.

## Change Log

### 2-Dec-2026

- Windows build support.

### 4-Dec-2026

- Add extractAfter.


