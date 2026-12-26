# PirateSim

A realistic first-person pirate sim in Unreal Engine 5.9. Current milestone: **Under Way**, a greybox sailing course.

## Play it (Windows)
You need Unreal 5.9 and Visual Studio 2022 with **Game development with C++**.
1. Double-click `PirateSim.uproject`.
2. Say **Yes** when it offers to rebuild missing modules. The first build is slow.
3. Press **Play**, then click the view.

If it says the project could not be compiled: right-click `PirateSim.uproject`, choose **Generate Visual Studio project files**, open the `.sln`, and build. Keep the first error message.

On a Mac you need Xcode instead of Visual Studio.

## Controls
| Key | Does |
|---|---|
| WASD, mouse | Walk, look |
| E | Take or leave the helm (stern) |
| A / D | Steer |
| W / S | Haul in or ease the sail; you now trim it yourself |
| T | Crew trims the sails, on or off |
| F | Full sail, half sail, none |

Change the weather from the console (`~`): `Wind 25 90` is 25 knots from bearing 90.

## Let Claude work in the editor
Run on the machine where the editor is open:
1. In Unreal's console: `ModelContextProtocol.GenerateClientConfig ClaudeCode`
2. Open a terminal in this folder and run `claude`. Accept the project's plugin and the `unreal-mcp` server.
3. Ask it to list the actors in the level.

Optional community C++ skills (written for 5.8): `npx skills add quodsoler/unreal-engine-skills`

## Test the sailing without Unreal
```
cmake -S . -B build && cmake --build build --config Release && ctest --test-dir build -C Release --output-on-failure
```
