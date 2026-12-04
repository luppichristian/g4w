# Pinned build inputs

T02 uses SQLite only as an offline dependency and linkage proof; it is not yet
the application's storage implementation. SQLite 3.50.1 is the amalgamation at
<https://sqlite.org/2025/sqlite-amalgamation-3500100.zip>. The archive SHA-256
is `41716b44ac8777188c4c3f1f370f01c9cb9e3b6428eb5c981d086c35de2d9d3f`.
The upstream-published SHA3-256 is
`65e5176c171aff92ff31f3ab4d431a879d648de93f139816f9331a7074859092`.
SQLite is public domain; see <https://www.sqlite.org/copyright.html>. No
third-party files are modified in place.

Explicitly populate the cache, once, on a machine with network access:

```powershell
cmake "-DCACHE_DIR=$PWD/out/dependency cache" -P cmake/populate-cache.cmake
```

Alternatively copy the exact archive from a trusted offline medium into that
directory. Configure with `cmake --preset win-mock-debug -DG4W_WITH_SQLITE=ON`,
then build and test using the corresponding presets. Configure checks the
archive hash before extraction; neither configure, build nor tests download
anything. Each SQLite build also checks the extracted source and headers.
Override `G4W_DEPENDENCY_CACHE` for another local cache. Mock builds
without SQLite remain available without any dependency cache. A mismatched
archive is rejected; replace it explicitly, never bypass the hash check.

The presets require Visual Studio 2022 x64 MSVC 14.42.34433 and Windows SDK
10.0.22621.0 and CMake 3.31.4. CI provisions that version and
the same compiler and SDK. CUDA presets additionally require the local CUDA
13.3.33 toolkit. These presets only detect the toolkit at this stage; they do
not implement or qualify inference. Installing tools, acquiring a model and
populating caches are separate, explicit operations.
