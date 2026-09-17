# Wargrounds Battle Royale

Unreal Engine 5 multiplayer Battle Royale / shooter **source-code package** prepared for licensing and technical review.

This repository contains first-party C++ gameplay frameworks and online-service integration wrappers associated with the Wargrounds project. It is organized for source evaluation (systems, architecture, networking), not as a complete shippable game content dump.

## Overview

Wargrounds is a multiplayer Battle Royale-oriented shooter project built on **Unreal Engine 5.7**. The primary custom gameplay code lives in the `BattleRoyaleFramework` plugin. Lobby/session orchestration and Epic Online Services (EOS) integration are provided by Asrock Studios plugins included here as source.

## Genre

- Multiplayer Battle Royale / Shooter
- Modes represented in code: Classic, Powers, WarGrounds
- Team sizes represented in code: Solo, Trio, Squad

## Engine

- Unreal Engine **5.7**
- Primary game module: `DEFINITIVEFPSKIT` (stub module; gameplay is plugin-driven)
- Target listed in project file: **Windows** (plugin platform allow-lists also include other platforms)

## Platforms / Targets

- Primary project target: Windows
- Plugin modules declare additional platform allow-lists (implementation completeness varies by plugin)

## Multiplayer Architecture

- Server-authoritative Battle Royale gameplay components (`BattleRoyaleFramework`)
- Online subsystem wiring toward **OnlineSubsystemEOK** (Epic Online Services Kit)
- Lobby / session create-find-join APIs in `ExtremeMultiplayerLobby` C++ source
- Match travel helper subsystem in BR (`UBR_MatchTravelSubsystem`)

## Core Gameplay Systems

Implemented in `Plugins/BattleRoyaleFramework`:

- Game framework: GameMode, GameState, PlayerState, PlayerController, Character, HUD
- Match flow + match timer
- Team manager + team Blueprint library
- Shrinking / zone manager
- Aeroplane drop + skydive
- Spectator
- Powers (data-driven)
- Vehicles (base, tank, helicopter, fighter jet) + vehicle spawner
- Loot pickups / loot spawn zones + inventory
- Weapons / fire / ammo / damage receiver (replicated component design)

## Networking

- Replication-oriented component base and replicated BR gameplay actors/components
- Project config references EOK NetDriver / P2P socket usage (see `Config/` and `Docs/Networking.md`)
- Lobby plugin provides session/matchmaking-oriented online helpers

## Lobby & Session System

- `ExtremeMultiplayerLobby` **C++ source** included (AsRock Studios)
- Marketplace/Fab **content assets** for the lobby UI/maps are **not** redistributed in this package (see Third-Party notes)

## Matchmaking

- Session/matchmaking-related APIs exist in Extreme Multiplayer Lobby source
- BR plugin provides travel/pending-match helpers rather than a standalone matchmaking service

## EOS Integration

- `EpicOnlineServices-Kit` **wrapper source** included (Asrock Studios)
- Official **EOS SDK binaries / ThirdParty payloads are excluded**; obtain Epic’s EOS SDK separately under Epic’s terms
- Project is configured to use EOK as online platform service in Config samples

## PlayFab Integration

- **No standalone PlayFab plugin or project Config integration is present** in this package
- EOK source may contain optional Connect helper references; do not treat PlayFab as a first-class shipped integration of this repository

## Squad / Team Systems

- `UBR_TeamManagerComponent`, `UBR_TeamLibrary`, `UBRI_TeamMember`
- Match rules data asset supports team-size configurations

## Battle Royale Systems

- Match phases / timers
- Plane drop + skydive
- Zone manager
- Elimination → spectator hooks
- Mode rules via `UDA_BR_MatchRules`

## Weapons & Combat

- Weapon / ammo / fire components
- Damage receiver + damageable interface
- Weapon stats data assets

## Player Systems

- `ABR_Character` with combat, inventory, skydive, spectator, power components
- PlayerController input hooks for fire/reload/power/plane jump/interact

## UI Systems

- `ABR_HUD` + `UBR_UILibrary`
- Full UMG lobby/game UI content from marketplace packs is not included in this source package

## Mobile Controls

- **No dedicated custom mobile touch-control C++ system** was found in the included first-party BR source
- Engine default touch interface references may exist in Input config; treat mobile controls as not a delivered custom feature of this package

## PC Controls

- Keyboard/mouse and gamepad-oriented Enhanced Input / input config present in project Config
- BR PlayerController exposes callable input handlers for core combat/match actions

## Repository Structure

```
Wargrounds.uproject
Source/                         # Primary game module (stub)
Config/                         # Project configuration (no secrets)
Plugins/
  BattleRoyaleFramework/        # Core BR C++ + generated BR blueprint stubs/data
  ExtremeMultiplayerLobby/      # Lobby/session C++ source
  EpicOnlineServices-Kit/       # EOS integration wrappers (no EOS SDK binaries)
  MTPSCombat/                   # Optional match/scoring framework (CreatedBy: Parth)
Docs/                           # Architecture and setup notes
```

## Build Requirements

- Unreal Engine 5.7
- Visual Studio toolchain suitable for UE5 Win64 Development Editor builds
- Epic Online Services SDK (separate) if building EOK modules that depend on ThirdParty EOS
- Optional: ModularTPSFramework if enabling `MTPSCombat` (third-party dependency; not included)

## Dependencies

- Unreal Engine Online Subsystem interfaces
- Extreme Multiplayer Lobby (source included; Fab content excluded)
- Epic Online Services Kit wrappers (source included; EOS SDK excluded)
- Optional MTPSCombat → requires ModularTPSFramework (not included)

## Third-Party Software

See `Docs/ThirdParty.md`. Marketplace packs (FPS animation, cosmetics, editor utilities, ALS locomotion content, ModularTPSFramework, etc.) are **excluded** from this repository because redistribution rights are not assumed.

## Development Status

- Battle Royale framework: functional C++ scaffold with replicated systems and Blueprint-facing types
- Content/maps/UI polish and full end-to-end shippable game packaging are outside this source-review package

## Source Code Notes

- Main module `DEFINITIVEFPSKIT` is intentionally minimal; gameplay value is in plugins
- Binary `.uasset` BR stubs may be present for framework wiring; treat C++ as the review source of truth

## Git History Notes

**No original long-lived GitHub history existed for the local project workspace at packaging time.**

The Git history in this repository was **newly reconstructed** from the existing codebase to organize modules for review (feature branches + pull requests corresponding to real systems).

This reconstructed history:

- Does **not** claim to be the original chronological development timeline
- Does **not** invent contributors
- Does **not** fabricate features that are absent from the code
- Exists to make the existing source easier to evaluate module-by-module

## License / Rights

First-party plugins in this package are attributed to **Asrock Studios** / **AsRock Studios** (and `MTPSCombat` to **Parth**) via `.uplugin` metadata. Buyers must confirm commercial redistribution rights with the rights holder before any license/acquisition closes. Third-party/Marketplace content is excluded.
