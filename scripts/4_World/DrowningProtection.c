modded class DrowningMdfr
{
	override bool ActivateCondition(PlayerBase player)
	{
        // Preserve normal swimming damage. Only occupants of a vehicle are
        // protected from the drowning modifier.
        if (WastelandSettings.Get().EnablePlayerDrowningProtection && player && player.GetCommand_Vehicle())
            return false;

		return super.ActivateCondition(player);
	}
    
    // Safety check just in case it was already active
	override bool DeactivateCondition(PlayerBase player)
	{
        if (WastelandSettings.Get().EnablePlayerDrowningProtection && player && player.GetCommand_Vehicle())
            return true;
            
		return super.DeactivateCondition(player);
	}

    override void OnTick(PlayerBase player, float deltaT)
    {
        // This is a defensive guard for a modifier that was active when the
        // player entered a vehicle. Activation/deactivation use the same
        // predicate, so on-foot swimming always remains vanilla.
        if (WastelandSettings.Get().EnablePlayerDrowningProtection && player && player.GetCommand_Vehicle())
            return;

        super.OnTick(player, deltaT);
    }
};
