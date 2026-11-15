# Architecture

## Project shape

Wargrounds is an Unreal Engine 5.7 project whose **primary game module is a stub**. Gameplay systems are delivered as plugins.

## Layers

1. **BattleRoyaleFramework** — authoritative BR match/combat/world systems (C++)
2. **ExtremeMultiplayerLobby** — lobby/session orchestration (C++ source in this package)
3. **EpicOnlineServices-Kit** — EOS online subsystem wrappers (C++ source; EOS SDK not bundled)
4. **MTPSCombat** (optional/disabled) — match scoring/win-condition helpers; depends on ModularTPSFramework (not bundled)

## Design notes (observed)

- BR systems favor actor components attached to Character / GameState-owned managers
- DataAssets configure match rules, weapons, loot, powers
- Blueprint libraries expose team/UI/gameplay helpers to designers
