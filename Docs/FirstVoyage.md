# First Voyage

Shared baseline for Pirate Simulator. Read this before changing code, maps, or binary assets.

This session established the host record, the architecture contracts, and a portable SI marine library. It did **not** create an Unreal project. Unreal Engine 5 is not installed on this machine, and a project, map, or `.uasset` was not faked.

`README.md` is unchanged.

## Host inspection

Inspected 2026-12-19 evening America/Chicago (machine clock 2026-12-20 03:41–03:45 UTC). No platform is claimed tested unless a command below actually ran.

| Item | Exact finding |
|---|---|
| OS | Ubuntu 24.04.5 LTS (Noble), kernel `6.12.120+`, x86_64, KVM guest |
| CPU | 4× Intel Xeon, 1 thread/core |
| RAM | 16387308 kB (~15.6 GiB), no swap |
| Disk | 254G volume, 247G free at inspection |
| GPU | None. `nvidia-smi` missing, `/dev/dri` missing, `/etc/vulkan/icd.d` empty. Vulkan loader `libvulkan1` 1.3.275.0-1build1 is installed with no ICD. |
| Display | `DISPLAY=:1`, X.Org 21.1.11. `Xvfb` present. Editor GUI was not launched. |
| Unreal Engine | **Missing.** No `UnrealEditor`, `UnrealEditor-Cmd`, UBT, UHT, or UAT on PATH or under `/opt`, `/usr`, `/home`. |
| g++ | Ubuntu 13.3.0-6ubuntu2~24.04.1, package `g++-13` 13.3.0-6ubuntu2~24.04.1. Compiles C++20. |
| gcc | 13.3.0 |
| clang / clang++ | Ubuntu clang 18.1.3 (package `clang-18` 1:18.1.3-1ubuntu1). Default `clang++` fails: it selects GCC 14 include paths, `libstdc++-14-dev` is not installed, and link fails with `cannot find -lstdc++`. |
| clang workaround | `clang++ --gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/13` compiled the marine tests. |
| CMake | 3.28.3 |
| Make | GNU Make 4.3 |
| Ninja | missing (`ninja-build` candidate 1.11.1-2) |
| lld | missing (`lld` candidate 1:18.0-59~exp2) |
| glibc | 2.39 |
| Python | 3.12.3 |
| Git | 2.43.0 |
| Blender | **Missing.** Not on PATH, no dpkg. Ubuntu candidate `blender` 4.0.2+dfsg-1ubuntu8. Current upstream stable is Blender 5.3.1 (2026-12-08). |
| .NET | missing |
| Windows | Not present. Not tested. |
| Editor automation | No Unreal editor, so no Unreal Python, commandlets, or `RunUAT`. |

Epic’s UE 5.9 Linux notes recommend Ubuntu 22.04, 32 GB RAM, a dedicated GPU, and clang 20.1.8. This host has 15.6 GiB RAM and no GPU. Even after an engine install, editor play and packaging on this VM are not assumed.

Public source remote `https://github.com/UnrealEngine/UnrealEngine` answered. Tag `5.9.0-release` resolves to `235cb0df573cd3c0608881169a47407e64f4b28e`. Latest GitHub release is Unreal Engine 5.9.0, published 2026-12-10 15:21 UTC. `https://github.com/EpicGames/UnrealEngine` returned HTTP 404 from this host. Linux binary download at `https://www.unrealengine.com/en-US/linux` requires an Epic account; this session did not sign in and did not download the engine.

`curl` to `https://download.blender.org/release/Blender5.3/blender-5.3.1-linux-x64.tar.xz` returned HTTP 403 from this host.

## Missing dependencies and install steps

Blocked for the playable Unreal milestone:

1. Unreal Engine 5.9.0 (stable). Not installed.
2. A working default `clang++` for Unreal’s preferred compiler path. System clang 18.1.3 is present but cannot compile C++ until `libstdc++-14-dev` is installed or Epic’s native toolchain is used. UE 5.9 wants clang 20.1.8; `Setup.sh` / `SetupToolchain.sh` download that toolchain.
3. A Vulkan-capable GPU and ICD. Absent on this VM.
4. Blender, if the art pipeline is to run here.

Do not generate `PirateSimulator.uproject`, maps, or cooked content until Unreal Editor actually runs.

### Unreal Engine 5.9 on Linux

Preferred path, installed build:

1. Sign in at [Unreal Engine on Linux](https://www.unrealengine.com/en-US/linux).
2. Download the 5.9.0 Linux zip.
3. Unzip to a directory such as `/opt/UnrealEngine-5.9`.
4. Run `Engine/Binaries/Linux/UnrealEditor`.

Source path, if the binary zip is unavailable:

```bash
git clone --branch 5.9.0-release --depth 1 https://github.com/UnrealEngine/UnrealEngine.git
cd UnrealEngine
./Setup.sh
./GenerateProjectFiles.sh
make
```

`Setup.sh` downloads Epic’s native clang toolchain. After the editor exists, create a C++ project named `PirateSimulator` with a playable default map, first-person pawn, game mode, and Enhanced Input. Keep physics, validation, and replication in C++.

Also install a complete host toolchain if using system compilers:

```bash
sudo apt-get update
sudo apt-get install -y build-essential clang-18 libstdc++-14-dev cmake ninja-build lld mesa-vulkan-drivers vulkan-tools
```

This session did not run those installs, except `apt-get update` to read candidate versions.

### Blender

Official Linux build (when the CDN is reachable):

```bash
curl -L -o /tmp/blender-5.3.1-linux-x64.tar.xz \
  https://download.blender.org/release/Blender5.3/blender-5.3.1-linux-x64.tar.xz
# SHA256 32949925325bb85ee4273ea4c05841aa7abad81c5549c1543409f6824bc182fe
tar -xf /tmp/blender-5.3.1-linux-x64.tar.xz -C /opt
/opt/blender-5.3.1-linux-x64/blender --version
```

Ubuntu’s `blender` 4.0.2 package is older than current stable. Do not treat apt 4.0.2 as the project Blender until it is installed and `blender --version` is recorded. Art folders were not created this session because Blender is absent.

## What exists now

| Path | Role |
|---|---|
| `/agent/repos/PirateSim/README.md` | Original stub. Unchanged. |
| `/agent/repos/PirateSim/Docs/FirstVoyage.md` | This contract. |
| `/agent/repos/PirateSim/Config/gaff_sloop.json` | Single editable boat definition. |
| `/agent/repos/PirateSim/Config/sea_baseline.json` | Shared wind and wave definition. |
| `/agent/repos/PirateSim/Source/Marine/` | Portable SI marine library. No Unreal headers. |
| `/agent/repos/PirateSim/Tests/Marine/test_main.cpp` | Isolated checks for units, axes, wind, waves, boat data. |
| `/agent/repos/PirateSim/Tools/run_marine_tests.sh` | Configure, build, run marine tests with g++. |
| `/agent/repos/PirateSim/Tools/inspect_host.sh` | Re-print host tool presence. |
| `/agent/repos/PirateSim/CMakeLists.txt` | Portable library and test build. |

Not created: `PirateSimulator.uproject`, `Content/`, maps, Enhanced Input assets, Blender sources, packaged builds.

## Architecture locked before any later split

These decisions are binding for later workers.

### Units and the Unreal boundary

- The marine library is SI: metre, second, kilogram, newton, newton-metre, radian.
- One tested boundary converts SI to Unreal units: `Source/Marine/include/marine/unreal_boundary.hpp`.
- 1 Unreal unit = 1 cm. Position and linear velocity multiply by 100.
- Chaos / gameplay force is kg·cm/s². Multiply newtons by 100.
- Torque is kg·cm²/s². Multiply newton-metres by 10000.
- Angular velocity stays rad/s.
- Library and Unreal share axis directions: +X bow/forward, +Y starboard/right, +Z up. Left-handed. `cross_unreal(+X, +Y) = +Z`.
- +yaw about +Z turns the bow to starboard. +pitch about +Y raises the bow. +roll about +X lowers the starboard rail.
- With forward way, tiller to port turns the bow to starboard. Positive tiller angle is starboard.
- Wind “from” is meteorological. Velocity is “toward”, opposite the from-vector. Heading 0 rad is from/toward +X and increases toward +Y.
- Knots and degrees exist only at UI and authoring edges. 1 knot = 1852/3600 m/s.
- Full sign notes: `Source/Marine/include/marine/axes.hpp`.

### Hull, water, and rendering

- One authoritative Chaos rigid body, six degrees of freedom.
- One buoyancy system only. Do not also enable a second water buoyancy plugin on the same hull.
- Rendering and physics share `Config/sea_baseline.json` (or its successor) and one simulation clock `WaveDefinition::time_s`.
- CPU query `query_water()` returns height, normal, and local water velocity, including Gerstner horizontal-displacement inversion. It does not need a renderer.
- Tiny ripples and spray stay visual.

### Network and camera

- Listen server. Direct localhost or LAN first.
- Server owns vessel, wind clock, rig, anchor, objective, and interactions.
- No competing transform writers. Clients do not also drive the hull transform.
- First person throughout gameplay, including helm, swimming, and climbing.
- Free camera is a developer diagnostic only.

### Provisional boat

Gaff-rigged sloop, about 8.0 m long and 2.7 m wide. All other hull, inertia, sail, and coefficient numbers in `Config/gaff_sloop.json` are estimated and listed in `estimated_fields`. LOA and beam are design values, not estimates.

## File ownership

Until Unreal exists, this baseline worker owns every path in the table above.

When the Unreal project is created, keep this split:

| Owner | Paths |
|---|---|
| Integrator | `Docs/FirstVoyage.md`, `PirateSimulator.uproject`, `Config/`, `Source/PirateSimulator/` shared headers, input assets, maps, `.uasset` / `.umap` |
| Marine simulation | `Source/Marine/` force models and isolated tests. SI only. Call the Unreal boundary at the actor edge. |
| Multiplayer crew | Character, stations, interaction validation. No hull transform writes. |
| Blender | `ArtSource/Blender/`, `Tools/Blender/`. Never two writers on one `.blend`. |
| Ocean visuals | Wave materials and shoreline scripts. Must sample the same `WaveDefinition`. |

Do not start milestones 2–4 from this baseline.

## Interface contracts

```text
marine::BoatDefinition load_boat_definition(path)
marine::SeaDefinition  load_sea_definition(path)
marine::WaterSample    query_water(waves, world_x_m, world_y_m)
marine::Vec3           true_wind_velocity_mps(wind)
marine::Vec3           position_m_to_uu / velocity_mps_to_uu / force_n_to_uu / torque_nm_to_uu
```

`WaterSample` fields: `height_m`, `normal_world`, `velocity_mps`, `displacement_m`.

Unreal actors convert through the boundary immediately before talking to Chaos or scene components. Marine math never stores centimetres.

## Commands

Portable tests, the only game-related build that ran on this host:

```bash
/agent/repos/PirateSim/Tools/inspect_host.sh
/agent/repos/PirateSim/Tools/run_marine_tests.sh
ctest --test-dir /agent/repos/PirateSim/build --output-on-failure
```

Unreal commands below are the intended later interface. They were **not** run.

```bash
# After UE 5.9 exists and PirateSimulator is generated:
# "$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh" PirateSimulatorEditor Linux Development -Project="$PWD/PirateSimulator.uproject"
# "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" PirateSimulator.uproject
```

Solo, host+client, packaging, and capture commands wait on that editor.

## Decisions

1. Engine target once installed: Unreal Engine 5.9.0, the current stable release on 2026-12-19.
2. No fake `.uproject` or binary assets while the editor is missing.
3. Portable C++ marine contracts land first so later Unreal work has a tested SI boundary.
4. Shared axes match Unreal; the boundary changes units only.
5. Boat numbers live only in `Config/gaff_sloop.json`.
6. Sea state lives only in `Config/sea_baseline.json`.
7. Primary packaged target remains Windows, using this Linux host for development. Windows was not tested.
8. Listen server, first person, one Chaos hull, one buoyancy system.

## Measured results

Commands actually run:

- Host inspection commands recorded in the table above.
- `g++ -std=c++20` hello-world: success.
- Default `clang++ -std=c++20` hello-world: fail, `'iostream' file not found`.
- `clang++ --gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/13`: hello-world success; marine tests success.
- `Tools/run_marine_tests.sh` with g++ 13.3.0: **51 checks, 0 failures**.
- Gerstner orbital velocity is the time derivative of the same displacement. A moving-wave finite-difference check covers that sign.
- `ctest --test-dir build`: 1/1 passed.

Marine measurements from that test run:

- 12 knot baseline wind = `(-6.17333, 0, 0)` m/s, from +X, toward −X.
- Baseline sea height at world origin, `t = 0`: `0.078881` m.
- 1 m converts to 100 UU. 8.0 m hull = 800 UU. 2.7 m beam = 270 UU.
- 1 N = 100 Unreal force units. 1 N·m = 10000 Unreal torque units.

Not measured: Unreal frame time, Chaos buoyancy, networking, Blender scale, packaged Windows build.

## Known issues

- Unreal Engine is not installed. Milestone 1 is not playable.
- This VM has no GPU and 15.6 GiB RAM, below Epic’s 32 GB recommendation.
- System `clang++` is broken until libstdc++ 14 development files or Epic’s toolchain are installed.
- Blender is not installed; official tarball download returned HTTP 403 here.
- Boat draft, displacement, inertia, sail areas, and force points are estimates.
- Wave model is analytic Gerstner, not a full ocean solver.
- No first-person pawn, jetty map, sail, or tiller yet.

## Playable now

Nothing in Unreal. The marine test binary is the only runnable artifact.

## Next task

Install Unreal Engine 5.9.0 on a machine that can run the editor, confirm `UnrealEditor` starts, then create the C++ project `PirateSimulator` with a playable default map, first-person player, game mode, and Enhanced Input. Keep `Source/Marine` as the SI library and convert through `unreal_boundary` at the Chaos edge. Do not start Under way, Landfall, or Crew trial until the jetty boot path exists.

When that boot path is playable, the first feel check is: standing on the jetty in first person, can you walk the planks and see your boots before stepping aboard?
