modded class UnconsciousnessMdfr
{
    protected int m_WLMRagdollStartMs;
    protected int m_WLMStillTicks;
    protected vector m_WLMLastRagdollPos;
    protected bool m_WLMVehicleEjectActive;

    override void OnActivate(PlayerBase player)
    {
        super.OnActivate(player);

        m_WLMVehicleEjectActive = false;
        m_WLMStillTicks = 0;
        if (player && GetGame() && GetGame().IsServer() && WastelandSettings.Get().EnablePlayerCollisionProtection)
        {
            HumanCommandVehicle hcv = player.GetCommand_Vehicle();
            HumanCommandUnconscious hcu = player.GetCommand_Unconscious();
            if ((hcu && hcu.IsRagdoll()) || (hcv && Motorbike.Cast(hcv.GetTransport())))
            {
                m_WLMVehicleEjectActive = true;
                m_WLMRagdollStartMs = GetGame().GetTime();
                m_WLMLastRagdollPos = player.GetPosition();
            }
        }
    }

    override void OnDeactivate(PlayerBase player)
    {
        m_WLMVehicleEjectActive = false;
        m_WLMStillTicks = 0;
        super.OnDeactivate(player);
    }

    override bool DeactivateCondition(PlayerBase player)
    {
        if (m_WLMVehicleEjectActive && player && GetGame() && GetGame().IsServer() && WastelandSettings.Get().EnablePlayerCollisionProtection)
        {
            int elapsedMs = GetGame().GetTime() - m_WLMRagdollStartMs;
            // Hard cap (6.5s) so a rider can never remain stuck unconscious on slopes/jitter.
            if (elapsedMs < 6500)
            {
                HumanCommandUnconscious hcu = player.GetCommand_Unconscious();
                if (!hcu)
                {
                    if (elapsedMs < 1500)
                        return false;
                }
                else if (hcu.IsRagdoll())
                {
                    vector currentPos = player.GetPosition();
                    float movedSq = vector.DistanceSq(currentPos, m_WLMLastRagdollPos);
                    m_WLMLastRagdollPos = currentPos;

                    bool stillMoving = (movedSq > 0.04) || (GetVelocity(player).LengthSq() > 0.25) || player.PhysicsIsFalling(false);
                    if (stillMoving)
                    {
                        m_WLMStillTicks = 0;
                        return false;
                    }

                    m_WLMStillTicks++;
                    // Require 2 consecutive settled 0.5s ticks (~1.0s stationary) and >=2.0s elapsed
                    // before sending WakeUp so client & server finish high-speed ragdoll together.
                    if (elapsedMs < 2000 || m_WLMStillTicks < 2)
                        return false;
                }
            }
        }

        return super.DeactivateCondition(player);
    }
}
