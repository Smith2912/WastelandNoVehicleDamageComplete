# Issue 8: isolated car crew-damage candidate (unverified)

This is review material, not an active mod script or a release. It is outside
the script-module paths and has no effect until deliberately added to a
disposable test build. Do not deploy it on a production server.

## Candidate for a verified compatible build only

After verifying that the target game's scripts define the protected
`CarScript.GetCrewContactDamageCoef()` override, place this snippet in a
separate `.c` file in a disposable test build's World script module:

```c
modded class CarScript
{
    override protected float GetCrewContactDamageCoef()
    {
        if (GetGame().IsServer() && WastelandSettings.Get().EnablePlayerCollisionProtection)
            return 0.0;

        return super.GetCrewContactDamageCoef();
    }
}
```

Do not include this file in a build targeting a version without the hook:
using `override` there can prevent compilation. This explicit separate-file
opt-in avoids guessing an automatic version macro or breaking older builds.
Keep the existing `DamageCrew` guard for the older path. The candidate covers
CarScript-derived vehicles only; it does not claim to protect motorbikes or
other Transport subclasses. It leaves the vehicle coefficient untouched.

## Why this needs a runtime gate

The experimental 1.30.164393 source (Scripts Rev. 128312) exposes the hook,
but matching version numbers do not prove an installed server has identical
scripts or binaries. The native implementation is unavailable here. The
source does not prove whether or when it calls or caches the override, whether
zero prevents every form of crew injury, or that other mods preserve dispatch.
The documented manual-cache path applies crew damage before its big-impact
callback; later callbacks cannot veto that damage. Zero is a hypothesis, not a
verified fail-safe. Do not advertise protection until all checks below pass.

## Acceptance checks on an isolated matching-build test setup

1. Verify server and client build, mounted mod/PBO hashes and configuration;
   compile and load with the exact stable server scripts and capture the RPT.
   Confirm the target hook and signature, and verify older builds continue to
   compile without this opt-in file.
2. Instrument a disposable test build to count and log the hook calls and
   returned coefficient without spamming. Determine whether it is called at
   initialization, on each collision, or cached. Compare setting true and
   false on fresh vehicle instances after restart; if runtime setting changes
   are supported, test those separately. Verify the disabled branch returns the
   stock coefficient, not merely a hard-coded substitute.
3. On a private test server, compare driver and passenger health and shock in
   repeatable survivable and severe crashes, protection on versus off, with
   `EnableNoVehicleDamage` both on and off. Verify vehicle damage independently
   and confirm crash processing, sounds and other vehicle behavior continue.
4. Exercise unrelated damage while seated and after exiting, pedestrian
   transport hits, on-foot damage, and the setting-off vanilla controls. Check
   representative stock and modded CarScript subclasses, a motorbike, and
   other relevant transports; record unsupported classes rather than assuming
   the car hook covers them. Check interactions with other mods.
5. If crash protection, dispatch, caching or collateral behavior fails, retain
   this as an unverified candidate and investigate the actual native/build
   behavior before implementing or publishing a fix.

Source comparison: Bohemia's Experimental 685639541cde413edc9e97f5c331d0694d4897a3
(1.30.164393) has byte-identical transport.c, carscript.c, and
motorbikescript.c to the examined 164423 snapshot dd9aaf4bc116df117b460bc77a582b2d6ae25d61.
This is source evidence, not a gameplay or native-engine test.
