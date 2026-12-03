modded class Transport
{
    protected int m_WLMLastCrewLogMs;

    protected bool WLM_ShouldBlockCrewCrashDamage()
    {
        return GetGame() && GetGame().IsServer() && WastelandSettings.Get().EnablePlayerCollisionProtection;
    }

    protected void WLM_LogCrewCrashBlocked(string source, float value)
    {
        if (!GetGame() || !WastelandSettings.Get().DebugCollisionLogs)
            return;

        int now = GetGame().GetTime();
        if (now - m_WLMLastCrewLogMs >= 2000)
        {
            m_WLMLastCrewLogMs = now;
            Print("[WastelandMod][CollisionDebug] Crew crash damage blocked (" + source + ") on " + GetType() + " value=" + value);
        }
    }

    override protected float GetCrewContactDamageCoef()
    {
        if (WLM_ShouldBlockCrewCrashDamage())
            return 0.0;

        return super.GetCrewContactDamageCoef();
    }

    override protected float GetCrewDamageMassAssumption()
    {
        if (WLM_ShouldBlockCrewCrashDamage())
            return 0.0;

        return super.GetCrewDamageMassAssumption();
    }

    override protected int ContactDamageKillCrew()
    {
        if (WLM_ShouldBlockCrewCrashDamage())
            return int.MAX;

        return super.ContactDamageKillCrew();
    }

    override protected void OnContactDamageBig(float crewDmgBase)
    {
        if (WLM_ShouldBlockCrewCrashDamage())
            WLM_LogCrewCrashBlocked("native", crewDmgBase);

        super.OnContactDamageBig(crewDmgBase);
    }

    // Legacy fallback for custom or older vehicle scripts calling DamageCrew directly.
    override void DamageCrew(float dmg)
    {
        if (WLM_ShouldBlockCrewCrashDamage())
        {
            WLM_LogCrewCrashBlocked("DamageCrew", dmg);
            return;
        }

        super.DamageCrew(dmg);
    }
}
