// Transport is a native engine class and cannot be modded in Enforce Script.
// Share the server-side crew crash guard and throttled debug logger here for
// script vehicle bases (CarScript, MotorbikeScript) in 4_World.
class WLM_CrewCrashProtection
{
    static bool ShouldBlockCrewCrashDamage()
    {
        return GetGame() && GetGame().IsServer() && WastelandSettings.Get().EnablePlayerCollisionProtection;
    }

    static void LogCrewCrashBlocked(Transport vehicle, string source, float value, inout int lastLogMs)
    {
        if (!vehicle || !GetGame() || !WastelandSettings.Get().DebugCollisionLogs)
            return;

        int now = GetGame().GetTime();
        if (now - lastLogMs >= 2000)
        {
            lastLogMs = now;
            Print("[WastelandMod][CollisionDebug] Crew crash damage blocked (" + source + ") on " + vehicle.GetType() + " value=" + value);
        }
    }
}
