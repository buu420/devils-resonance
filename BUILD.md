# Build Devil's Resonance

Use Windows x64, Visual Studio 2022 with the C++ desktop tools, CMake, the .NET 9 SDK, Python 3.10 or later and PowerShell 7. Run these commands from the project root.

```powershell
.\tools\Restore-Assets.ps1
dotnet build loader\Tekken7.Reloaded.csproj -c Release -o build\reloaded-managed -p:NuGetAudit=false
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
python tools/Stage.py out/Windows
```

Restore-Assets checks the Windows ZIP checksum and restores the packaged upstream libraries and recorded audio listed in [assets.json](tools/assets.json). For an offline build, pass `-Zip` and the path to the downloaded Windows release. All native and managed mod binaries build from source. No Tekken files, voice reference or speech-generation environment are needed. The recorded narration is 24 kHz, mono, signed 16-bit little-endian PCM. The tab-separated index gives the clip, start and end in milliseconds, byte offset, sample count and description.

Stage.py requires a new directory. The result includes the setup scripts and verified inventory. Run Install.cmd in that folder to test the build with your own supported copy of Tekken. Use a clean installation and keep the folder for removal.

For Amethyst, use [the game definition](release/game.json) in a local buu420 catalog. Run the Amethyst author CLI's package build command with `out/Windows/files` as source. Then run `python release/Finalize-Amethyst.py author.zip manager.zip`. This keeps the installer checks in staging and records all 43 game files individually with their hashes. Validate the final archive using `amm-author package validate --plugin buu420 --game tekken-7 --version 0.4.5 --zip manager.zip`.

See [third-party notices](THIRD_PARTY_NOTICES.md) for the upstream projects and release sources.
