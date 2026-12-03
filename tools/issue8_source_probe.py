#!/usr/bin/env python3
"""Issue #8 source regression probe; this is NOT a gameplay fix.

Run: python3 tools/issue8_source_probe.py [OLD_TRANSPORT NEW_TRANSPORT MOD_CAR]
With no arguments, run synthetic parser checks. With three files, additionally
check the pinned source shapes described below. No network access is required.

Old: BohemiaInteractive/DayZ-Script-Diff 78be1c402eec249e4e4cdac7e1fef71006e94d20
New: BohemiaInteractive/DayZ-Script-Diff dd9aaf4bc116df117b460bc77a582b2d6ae25d61
Mod: Smith2912/WastelandNoVehicleDamageComplete 5931cadf8051c5f987cf66925d9810cdca97199c

The new reference is experimental; it is not proof of stable-build behavior.
A source match does not test compilation, native call dispatch, caching, damage
semantics, actual gameplay, installed PBO identity, or mod compatibility.
"""
import re
import sys
import unittest
from pathlib import Path

def body(source, name):
    match = re.search(r"\b" + re.escape(name) + r"\s*\([^;{}]*\)\s*\{", source)
    if not match:
        return None
    start = match.end()
    depth = 1
    for i in range(start, len(source)):
        if source[i] == "{":
            depth += 1
        elif source[i] == "}":
            depth -= 1
            if depth == 0:
                return source[start:i]
    raise ValueError("Unbalanced method: " + name)

def inspect_sources(old, new, mod):
    assert not re.search(r"\bGetCrewContactDamageCoef\s*\(", old), "old source unexpectedly has new hook"
    assert not re.search(r"\bApplyCrewContactDamage\s*\(", old), "old source unexpectedly has native entry"
    assert re.search(r"protected\s+float\s+GetCrewContactDamageCoef\s*\(", new), "new crew coefficient hook missing"
    assert re.search(r"proto\s+native\s+void\s+ApplyCrewContactDamage\s*\(", new), "native crew entry missing"
    cache = body(new, "CheckContactCache")
    assert cache is not None and "ApplyCrewContactDamage(crewDmgBase)" in cache, "manual cache path changed"
    assert "OnContactDamageBig(crewDmgBase)" in cache, "large-impact hook missing"
    assert cache.index("ApplyCrewContactDamage(crewDmgBase)") < cache.index("OnContactDamageBig(crewDmgBase)"), "manual callback ordering changed"
    assert "ApplyCrewContactDamage(dmg)" in (body(new, "DamageCrew") or ""), "compatibility wrapper changed"
    crew = body(mod, "DamageCrew")
    assert crew is not None and "EnablePlayerCollisionProtection" in crew and "super.DamageCrew(dmg)" in crew, "mod legacy guard changed"

class ProbeTests(unittest.TestCase):
    def test_nested_body(self):
        self.assertEqual(body("void X() { if (a) { b(); } c(); }", "X").strip(), "if (a) { b(); } c();")
    def test_missing_and_unbalanced(self):
        self.assertIsNone(body("void X();", "X"))
        with self.assertRaises(ValueError):
            body("void X() { if (a) { b(); }", "X")
    def test_expected_shapes_and_regression(self):
        old = "void Legacy() {}"
        new = ("protected float GetCrewContactDamageCoef() { return 1; } "
               "proto native void ApplyCrewContactDamage(float d); "
               "void CheckContactCache() { ApplyCrewContactDamage(crewDmgBase); OnContactDamageBig(crewDmgBase); } "
               "void DamageCrew(float dmg) { ApplyCrewContactDamage(dmg); }")
        mod = "void DamageCrew(float dmg) { if (!EnablePlayerCollisionProtection) super.DamageCrew(dmg); }"
        inspect_sources(old, new, mod)
        with self.assertRaises(AssertionError):
            inspect_sources(old, new.replace("OnContactDamageBig(crewDmgBase);", ""), mod)
        with self.assertRaises(AssertionError):
            inspect_sources(new, new, mod)

if __name__ == "__main__":
    args = sys.argv[1:]
    if len(args) not in (0, 3):
        raise SystemExit("usage: issue8_source_probe.py [OLD_TRANSPORT NEW_TRANSPORT MOD_CAR]")
    result = unittest.TextTestRunner(verbosity=2).run(unittest.defaultTestLoader.loadTestsFromTestCase(ProbeTests))
    if not result.wasSuccessful():
        raise SystemExit(1)
    if args:
        inspect_sources(*(Path(path).read_text(encoding="utf-8-sig") for path in args))
        print("PASS: supplied source shapes and manual-cache ordering")
    else:
        print("Synthetic checks only; pass three source files to inspect real sources.")
    print("UNVERIFIED: compiler, native dispatch/caching, crash protection, and gameplay.")
