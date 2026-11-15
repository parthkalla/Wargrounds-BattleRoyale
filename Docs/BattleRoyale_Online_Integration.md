# Battle Royale online integration

## Structure

- `Plugins/SteamSubsystemKit` remains the Steam provider plugin.
- `Plugins/EpicOnlineServices-Kit` remains the EOS provider plugin.
- `Plugins/BattleRoyaleFramework/Source/BattleRoyaleFramework/Public/Online` contains the provider-neutral Battle Royale API.
- `BR_OnlineBlueprintLibrary` exposes provider discovery and login diagnostics to Blueprint.
- `BR_PartySubsystem` exposes login, friends, invites, party, voice and autofill controls to Blueprint.

The kits are enabled as plugins instead of copying their source into BattleRoyaleFramework. This keeps module ownership, third-party SDK staging and future updates safe.

## Blueprint entry points

Use the `Battle Royale|Online` nodes:

- `Get Active Provider`
- `Get Active Subsystem Name`
- `Is EOS Available`
- `Is Steam Available`
- `Is Local User Logged In`
- `Get Local User ID`
- `Get Game Instance Subsystem: BR Party Subsystem`, then `Login`, `Refresh Friends`, `Invite Friend`, `Accept Invite`, `Set Mic On`, `Set Speaker On` and `Set Auto Fill`

## Provider configuration

`Config/DefaultEngine.ini` currently selects `EOK` as the default subsystem. Steam builds can select Steam by changing `DefaultPlatformService=Steam` after the Steam App ID and Steam SDK settings are configured. Do not ship with the test App ID.

EOS Kit licensing must be verified through its own editor/license flow before EOS login or sessions can be used. No license check was bypassed.

## Verification

UE5.8 Editor and Game targets compile successfully. A commandlet smoke run confirms both kit modules load; the local project still has missing configured map/GameInstance/content assets, which must be restored before a full gameplay launch can pass.
