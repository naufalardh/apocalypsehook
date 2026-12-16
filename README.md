# ApocalypseHook

Open-source **End-Times Apocalypse** native C++ `.asi` mod for **GTA VI (PC / VODKA)** built on [ViceHook](https://github.com/0x000NULL/vicehook).

Runs standalone or side-by-side with [TsunamiHook](https://github.com/naufalardh/tsunamihook). For offline story mode only.

## Features

- **Falling Planes & Crash-Site Fire Rings**: Spawns airliners, private jets, prop planes, and helicopters overhead; they fly level toward a real nearby road, suffer a mid-air engine explosion & fire, nosedive straight onto the street, and leave a blazing 3-point fire & smoke ring on impact.
- **Meteor / Comet Shower**: Launches burning meteorites and rubble diagonally out of the sky with mid-air flame trails, multi-stage impact explosions, crash-site fire rings, and lightning flashes.
- **Real Road, Tree & Building Fires**: Ignites road asphalt, nearby trees, storefronts, and building walls using Molotov fire blasts snapped to ground & raycasted onto surfaces, re-igniting periodically for continuous flames and smoke.
- **Burning Road Wrecks & Wailing Alarms / Sirens**: Scatters flaming, smoking car & police cruiser wrecks along nearby roads with active car alarms and driverless sirens.
- **Hurricane Wind & Tumbling Debris**: Maxes out wind speed and blows burning barrels, dumpsters, and rubble down the street.
- **Sidewalk Gang War, Traffic Riot & Street Brawls**: Actively spawns rival GTA VI gang squads (Cash City / Kingfishers vs. Guardia / M7 Mara / Polilla Negra) on sidewalks inside your Local Chaos Radius, forces reckless traffic + driver bailouts, and arms NPCs with a mix of guns and melee blades (knives, machetes, cleavers, bats, crowbars) so fighters shoot and stab each other (and hostile factions attack you too) — plus a **Real Infected Melee Horde** mode (strips ammo, unarmed sprinting melee).
- **1-Click Scenario Presets**: `Full End-Times`, `Sidewalk Gang War`, `Zombie Outbreak`, `Meteor Storm`, and `Hellfire Night` right from the Main Menu.
- **Apocalypse Sky, Blackout & Dusk Lock**: Smoothly cycles `HURRICANE` / `THUNDER` / `SMOG` (or locks any single weather) with lightning flashes, earthquake camera shake, optional 20:30 dusk lock, and **Blackout / Power Outage** mode (kills far artificial city lights + midnight lock).
- **Local Chaos Radius (`40–160 m`)**: Keeps all disasters, wrecks, fires, and street fights spread evenly around your current neighborhood (with an optional **Forward-Cone Spawning** toggle) and auto-cleans when you leave to avoid lag.
- **Clean Submenu Overlay**: Dedicated ViceHook UI fiber (zero blinking) organized into **Scenario Presets**, **Quick Actions**, **Disasters & Fire**, **Riot & Gang War**, **Sky & Atmosphere**, and **Player & Survival** (optional God Mode + Companion Protection for Lucia/Jason).

## Download & Installation (VODKA + ViceHook 0.9.1+)

Download the latest prebuilt `.zip` from the **[Releases](https://github.com/naufalardh/apocalypsehook/releases/latest)** page (or [build from source](#building-from-source) below):

1. Install [ViceHook](https://github.com/0x000NULL/vicehook/releases/latest) into your VODKA `mods\` folder.
2. Extract `ApocalypseHook.asi` and `ApocalypseHook.ini` from the latest release zip into your VODKA `mods\` folder (next to `ViceHook.dll`).
3. Launch GTA VI story mode.

## Controls

- **Ctrl+7** (top row or Numpad 7) or **RB + D-Pad Down**: Open / close the ApocalypseHook menu.
- **Ctrl+9** (top row or Numpad 9): Quick-toggle Apocalypse Mode ON / OFF.
- **Arrow keys / D-Pad**: Navigate & adjust values.
- **Enter / A**: Open submenu or trigger action.
- **Backspace / Esc / B**: Go back / close menu.

## Building from Source

Requires CMake 3.21+ and MSVC (x64) or MinGW-w64 (`x86_64-w64-mingw32-g++`), plus the ViceHook SDK headers and `ViceHook.lib` in `SDK/` (or pass `-DVICEHOOK_SDK=...`).

```bash
cmake -B build -A x64 -DVICEHOOK_SDK=path/to/vicehook/SDK
cmake --build build --config Release
```

## Credits

- [0x000NULL/vicehook](https://github.com/0x000NULL/vicehook) — ViceHook `.asi` loader, native invoker, overlay renderer, and SDK.
