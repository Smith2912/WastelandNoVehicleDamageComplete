# Wasteland No Vehicle Damage Complete

Server-configurable vehicle protection, maintenance and recovery for DayZ. The addon must be installed on both server and clients: it adds an action and a synchronized vehicle setting.

## Behavior

- Compatible with DayZ `1.30.164423`+ (verified on `1.30.164484`) native vehicle contact/crew damage processing on cars (`CarScript`) and motorbikes (`MotorbikeScript`), plus full protection and maintenance on boats (`BoatScript`). Native engine class `Transport` is not modded (it cannot be modded in Enforce Script, and DayZ only applies native contact crew damage to `Car` and `Motorbike` subclasses).
- Vehicle protection gates damage on initialization (including parked/persisted vehicles), guards passive `DecayHealthTick()` damage, and maintains direct vehicle attachments. Native collision processing, battery updates, simulation, lights and death handling remain intact.
- Collision protection is independent of vehicle protection. The player setting covers vehicle crew crash injuries/deaths, motorbike crash ejection (`FallOver`), and pedestrian impacts via DayZ `1.30+` contact hooks on `CarScript` and `MotorbikeScript` (routing big impacts through the mid damage tier so native `ApplyCrewContactDamage` is skipped completely, plus the `RegisterTransportHit` guard); infected and animals each have their own setting. These guards suppress transport-hit/crash damage, not unrelated hit/death notifications.
- Motorbikes support vehicle/attachment/tire protection, infinite fuel/fluids (via `ETransportFluid` script wrappers for configured fluid tanks), infinite battery when an electricity source is fitted, the engine water-damage toggle, and crash crew protection. High-speed motorbike crashes (`>= 40 km/h`) trigger `FallOver()` immediately on impact and keep `UnconsciousnessMdfr` active until the ejected ragdoll settles (capped at `6.5s`) to reduce premature `WakeUp()` desync. Motorbikes keep vanilla `ActionPickUpMotorbike` recovery and deep-water exit behavior.
- Boats (`BoatScript`) support hull and direct attachment protection (excluding cargo, preserving pre-existing invulnerability), passive decay blocking when `EnableNoVehicleDamage` is enabled, infinite fuel (plus optional coolant/oil/brake fluid and fitted battery on modded boats via `ETransportFluid`/`GetElectricitySourceDevice`), and `ActionFlipVehicle` recovery on capsized boats alongside vanilla `ActionPushBoat`. Vanilla DayZ 1.30 boat contacts remain sound-only (`HasMidDamageTier` stays `false`).
- Infinite battery uses the native energy-addition path, including displayed quantity updates. Turning it off retains vanilla alternator charging and headlight drain.
- Infinite fuel also replenishes coolant, oil and brake fluid (when configured for the vehicle).
- The master vehicle protection setting includes tire maintenance. The separate tire option also guards and maintains tires immediately on attachment and update even when master protection is off.
- Cargo and attachments on cargo items are excluded. Protection owned by this mod is released when a part detaches; pre-existing invulnerability is preserved.
- Water protection controls the stock engine drowning timer on cars and motorbikes. When disabled, this mod temporarily lifts only its own damage gate around the stock drowning update.
- Player drowning protection applies only to vehicle occupants. On-foot swimming remains vanilla.
- Flip recovery uses native tipped-vehicle detection (`HasCrew()`) and actual vehicle bounds, not client-submitted cursor coordinates. It supports cars (`0.8m` lift) and boats (`0.5m` lift), rejects ruined vehicles, invalid target relationships, occupied/moving vehicles and obstructed destinations. An intact vehicle may be targeted through a ruined attached part. Flip availability is synchronized to clients.

## Settings

The server creates `$profile:WLM_NoVehicleDamageComplete/settings.json` on first initialization. Existing field names are retained. Restart after editing.

```json
{
  "EnableNoVehicleDamage": true,
  "EnableInfiniteFuel": true,
  "EnableInfiniteBattery": true,
  "EnableIndestructibleTires": true,
  "EnableFlipVehicle": true,
  "EnablePlayerDrowningProtection": true,
  "EnablePlayerCollisionProtection": true,
  "EnableZombieCollisionProtection": true,
  "EnableAnimalCollisionProtection": true,
  "EnableVehicleWaterDamageProtection": true,
  "DebugRepairLogs": false,
  "DebugCollisionLogs": false
}
```
The three collision settings work independently of `EnableNoVehicleDamage`. On first load of an older valid settings file, the server adds `"EnableAnimalCollisionProtection": true` while preserving its existing entries and writes the untouched original to `$profile:WLM_NoVehicleDamageComplete/settings.before-animal-protection.json`. The script log prints a success or warning message. Set the new field to `false` to opt out. New settings files include it by default.

## Credits and support

The Songsmith — core logic and development. Inkihh — original wheel-smoke contributions (current effects use the stock lifecycle).

Report issues at the GitHub repository. Repacking is allowed with credit. No source edit constitutes deployment or proof of live gameplay behavior.
