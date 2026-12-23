modded class MotorbikeScript
{
    protected float m_WLMMaintenanceTimer;
    protected float m_WLMRepairTimer;
    protected const float WLM_MOTORBIKE_HIGH_SPEED_FALLOVER_MPS = 11.1;
    protected int m_WLMLastRepairLogMs;
    protected int m_WLMLastCrewLogMs;
    protected ref WLM_NVD_DamageGuard m_WLMVehicleGuard;
    protected ref array<ref WLM_NVD_DamageGuard> m_WLMAttachmentGuards;

    void MotorbikeScript()
    {
        m_WLMAttachmentGuards = new array<ref WLM_NVD_DamageGuard>;
    }

    override void EEInit()
    {
        super.EEInit();
        if (GetGame().IsServer())
            WLM_UpdateProtection();
    }

    protected bool WLM_IsWheelEntity(EntityAI item)
    {
        if (!item)
            return false;
        for (int i = 0; i < WheelCount(); i++)
        {
            if (WheelGetEntity(i) == item)
                return true;
        }
        return CarWheel.Cast(item) != null;
    }

    protected bool WLM_ShouldProtectAttachment(EntityAI item)
    {
        if (!item || item.GetHierarchyParent() != this)
            return false;
        WastelandSettings settings = WastelandSettings.Get();
        if (settings.EnableNoVehicleDamage)
            return true;
        return settings.EnableIndestructibleTires && WLM_IsWheelEntity(item);
    }

    protected void WLM_SyncAttachmentProtection()
    {
        for (int i = m_WLMAttachmentGuards.Count() - 1; i >= 0; i--)
        {
            WLM_NVD_DamageGuard guard = m_WLMAttachmentGuards[i];
            if (!guard.Target || !WLM_ShouldProtectAttachment(guard.Target))
            {
                guard.Release();
                m_WLMAttachmentGuards.Remove(i);
            }
        }
        if (!GetInventory())
            return;
        for (int index = 0; index < GetInventory().AttachmentCount(); index++)
        {
            EntityAI item = GetInventory().GetAttachmentFromIndex(index);
            if (WLM_ShouldProtectAttachment(item))
                WLM_ProtectAttachment(item);
        }
    }

    protected void WLM_UpdateProtection()
    {
        if (!m_WLMVehicleGuard)
            m_WLMVehicleGuard = new WLM_NVD_DamageGuard(this);
        if (WastelandSettings.Get().EnableNoVehicleDamage)
            m_WLMVehicleGuard.Protect();
        else
            m_WLMVehicleGuard.Release();
        WLM_SyncAttachmentProtection();
    }

    protected void WLM_ProtectAttachment(EntityAI item)
    {
        if (!item || item.GetHierarchyParent() != this)
            return;
        foreach (WLM_NVD_DamageGuard existing : m_WLMAttachmentGuards)
        {
            if (existing.Target == item)
            {
                existing.Protect();
                return;
            }
        }
        WLM_NVD_DamageGuard guard = new WLM_NVD_DamageGuard(item);
        guard.Protect();
        m_WLMAttachmentGuards.Insert(guard);
    }

    protected void WLM_ReleaseAttachments(EntityAI detached = null)
    {
        for (int i = m_WLMAttachmentGuards.Count() - 1; i >= 0; i--)
        {
            WLM_NVD_DamageGuard guard = m_WLMAttachmentGuards[i];
            if (!detached || !guard.Target || guard.Target == detached)
            {
                guard.Release();
                m_WLMAttachmentGuards.Remove(i);
            }
        }
    }

    override void EEItemAttached(EntityAI item, string slot_name)
    {
        super.EEItemAttached(item, slot_name);
        if (GetGame().IsServer() && WLM_ShouldProtectAttachment(item))
            WLM_ProtectAttachment(item);
    }

    override void EEItemDetached(EntityAI item, string slot_name)
    {
        if (GetGame().IsServer())
            WLM_ReleaseAttachments(item);
        super.EEItemDetached(item, slot_name);
    }

    override void EEDelete(EntityAI parent)
    {
        if (GetGame() && GetGame().IsServer())
        {
            WLM_ReleaseAttachments();
            if (m_WLMVehicleGuard)
                m_WLMVehicleGuard.Release();
        }
        super.EEDelete(parent);
    }

    override void OnUpdate(float dt)
    {
        bool resetDrowning = false;
        bool resumeProtection = false;
        if (GetGame().IsServer())
        {
            WLM_UpdateProtection();
            WastelandSettings settings = WastelandSettings.Get();
            if (GetGame().GetWaterDepth(GetEnginePosWS()) > 0)
            {
                resetDrowning = settings.EnableVehicleWaterDamageProtection;
                if (resetDrowning)
                    m_DrownTime = 0;
                else if (settings.EnableNoVehicleDamage && m_WLMVehicleGuard.IsOwned())
                {
                    // Exempt stock drowning from our gate, not third-party protection.
                    m_WLMVehicleGuard.Release();
                    resumeProtection = true;
                }
            }
        }

        super.OnUpdate(dt);
        if (!GetGame().IsServer())
            return;
        if (resumeProtection)
            m_WLMVehicleGuard.Protect();
        if (resetDrowning)
            m_DrownTime = 0;

        m_WLMRepairTimer += dt;
        if (m_WLMRepairTimer >= 0.5)
        {
            m_WLMRepairTimer = 0;
            if (WastelandSettings.Get().EnableNoVehicleDamage)
                Maintenance_RepairAttachments();
            if (WastelandSettings.Get().EnableNoVehicleDamage || WastelandSettings.Get().EnableIndestructibleTires)
                Maintenance_RepairTires();
        }

        m_WLMMaintenanceTimer += dt;
        if (m_WLMMaintenanceTimer >= 1.0)
        {
            m_WLMMaintenanceTimer = 0;
            if (WastelandSettings.Get().EnableInfiniteBattery)
                Maintenance_Battery();
            if (WastelandSettings.Get().EnableInfiniteFuel)
                Maintenance_RefillFluids();
        }
    }

    void Maintenance_Battery()
    {
        EntityAI battery = GetElectricitySourceDevice();
        if (!battery || !battery.GetCompEM())
            return;
        ComponentEnergyManager energy = battery.GetCompEM();
        float missing = energy.GetEnergyMax() - energy.GetEnergy();
        if (missing > 0)
            energy.AddEnergy(missing);
    }

    void Maintenance_RefillFluids()
    {
        float cap = GetFluidCapacityScript(ETransportFluid.FUEL);
        if (cap > 0 && GetFluidFractionScript(ETransportFluid.FUEL) < 0.98)
            FillScript(ETransportFluid.FUEL, cap);
        cap = GetFluidCapacityScript(ETransportFluid.COOLANT);
        if (cap > 0 && GetFluidFractionScript(ETransportFluid.COOLANT) < 0.98)
            FillScript(ETransportFluid.COOLANT, cap);
        cap = GetFluidCapacityScript(ETransportFluid.OIL);
        if (cap > 0 && GetFluidFractionScript(ETransportFluid.OIL) < 0.98)
            FillScript(ETransportFluid.OIL, cap);
        cap = GetFluidCapacityScript(ETransportFluid.BRAKE);
        if (cap > 0 && GetFluidFractionScript(ETransportFluid.BRAKE) < 0.98)
            FillScript(ETransportFluid.BRAKE, cap);
    }

    void Maintenance_RepairTires()
    {
        for (int i = 0; i < WheelCount(); i++)
        {
            EntityAI wheel = WheelGetEntity(i);
            if (!wheel)
                continue;
            if (WLM_ShouldProtectAttachment(wheel))
                WLM_ProtectAttachment(wheel);
            if (wheel.GetHealth() < wheel.GetMaxHealth())
                wheel.SetHealth(wheel.GetMaxHealth());
        }
    }

    void Maintenance_RepairAttachments()
    {
        WLM_SyncAttachmentProtection();
        if (!GetInventory())
            return;
        for (int index = 0; index < GetInventory().AttachmentCount(); index++)
        {
            EntityAI item = GetInventory().GetAttachmentFromIndex(index);
            if (!item)
                continue;
            if (item.GetHealth() < item.GetMaxHealth())
                item.SetHealth(item.GetMaxHealth());
        }
        int now = GetGame().GetTime();
        if (WastelandSettings.Get().DebugRepairLogs && now - m_WLMLastRepairLogMs >= 2000)
        {
            m_WLMLastRepairLogMs = now;
            Print("[WastelandMod][RepairDebug] " + GetType() + " directAttachments=" + GetInventory().AttachmentCount());
        }
    }

    protected bool WLM_ShouldBlockCrewCrashDamage()
    {
        return WLM_CrewCrashProtection.ShouldBlockCrewCrashDamage();
    }

    protected void WLM_LogCrewCrashBlocked(string source, float value)
    {
        WLM_CrewCrashProtection.LogCrewCrashBlocked(this, source, value, m_WLMLastCrewLogMs);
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

    override protected int ContactDamageThresholdSmall()
    {
        int threshold = super.ContactDamageThresholdSmall();
        if (WLM_ShouldBlockCrewCrashDamage() && threshold <= 0)
            return int.MAX;

        return threshold;
    }

    override protected bool HasMidDamageTier()
    {
        if (WLM_ShouldBlockCrewCrashDamage())
            return true;

        return super.HasMidDamageTier();
    }

    override protected int ContactDamageThresholdMid()
    {
        if (WLM_ShouldBlockCrewCrashDamage())
            return int.MAX;

        return super.ContactDamageThresholdMid();
    }

    override protected void OnContactDamageMid()
    {
        if (WLM_ShouldBlockCrewCrashDamage())
        {
            float preSpeed = m_VelocityPrevTick.Length();
            WLM_LogCrewCrashBlocked("motorbike-mid", preSpeed);
            if (preSpeed >= WLM_MOTORBIKE_HIGH_SPEED_FALLOVER_MPS)
            {
                FallOver();
                SynchCrashHeavySound(true);
            }
            else
            {
                SynchCrashLightSound(true);
            }
            return;
        }

        super.OnContactDamageMid();
    }

    override protected void OnContactDamageBig(float crewDmgBase)
    {
        if (WLM_ShouldBlockCrewCrashDamage())
        {
            float preSpeed = m_VelocityPrevTick.Length();
            WLM_LogCrewCrashBlocked("motorbike-big", crewDmgBase);
            if (preSpeed >= WLM_MOTORBIKE_HIGH_SPEED_FALLOVER_MPS)
                FallOver();
            SynchCrashHeavySound(true);
            return;
        }

        super.OnContactDamageBig(crewDmgBase);
    }

    // Legacy fallback for custom or older vehicle scripts calling DamageCrew directly.
    override void DamageCrew(float dmg)
    {
        if (WLM_ShouldBlockCrewCrashDamage())
        {
            WLM_LogCrewCrashBlocked("motorbike-DamageCrew", dmg);
            return;
        }

        super.DamageCrew(dmg);
    }
}
