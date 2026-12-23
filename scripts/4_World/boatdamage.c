modded class BoatScript
{
    protected float m_WLMMaintenanceTimer;
    protected float m_WLMRepairTimer;
    protected bool m_WLMFlipEnabled;
    protected int m_WLMLastRepairLogMs;
    protected ref WLM_NVD_DamageGuard m_WLMVehicleGuard;
    protected ref array<ref WLM_NVD_DamageGuard> m_WLMAttachmentGuards;

    void BoatScript()
    {
        m_WLMAttachmentGuards = new array<ref WLM_NVD_DamageGuard>;
        // False until server state arrives, including for join-in-progress.
        RegisterNetSyncVariableBool("m_WLMFlipEnabled");
    }

    override void EEInit()
    {
        super.EEInit();
        if (GetGame().IsServer())
        {
            WLM_UpdateProtection();
            WLM_UpdateFlipSetting();
            WastelandSettings settings = WastelandSettings.Get();
            if (settings.EnableInfiniteFuel)
                Maintenance_RefillFluids();
            if (settings.EnableInfiniteBattery)
                Maintenance_Battery();
        }
    }

    override void EEOnCECreate()
    {
        super.EEOnCECreate();
        if (GetGame().IsServer() && WastelandSettings.Get().EnableInfiniteFuel)
            Maintenance_RefillFluids();
    }

    bool WLM_IsFlipEnabled()
    {
        if (GetGame().IsServer())
            return WastelandSettings.Get().EnableFlipVehicle;
        return m_WLMFlipEnabled;
    }

    protected void WLM_UpdateFlipSetting()
    {
        bool enabled = WastelandSettings.Get().EnableFlipVehicle;
        if (m_WLMFlipEnabled != enabled)
        {
            m_WLMFlipEnabled = enabled;
            SetSynchDirty();
        }
    }

    protected bool WLM_ShouldProtectAttachment(EntityAI item)
    {
        if (!item || item.GetHierarchyParent() != this)
            return false;
        return WastelandSettings.Get().EnableNoVehicleDamage;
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

    override protected void DecayHealthTick()
    {
        // Passive decay uses AddHealth directly, which bypasses SetAllowDamage(false).
        if (GetGame().IsServer() && WastelandSettings.Get().EnableNoVehicleDamage)
            return;
        super.DecayHealthTick();
    }

    override bool OnBeforeEngineStart()
    {
        if (GetGame().IsServer())
        {
            WastelandSettings settings = WastelandSettings.Get();
            if (settings.EnableNoVehicleDamage)
                Maintenance_RepairAttachments();
            if (settings.EnableInfiniteFuel)
                Maintenance_RefillFluids();
            if (settings.EnableInfiniteBattery)
                Maintenance_Battery();
        }
        return super.OnBeforeEngineStart();
    }

    override void EOnPostSimulate(IEntity other, float timeSlice)
    {
        super.EOnPostSimulate(other, timeSlice);
        if (!GetGame().IsServer())
            return;

        WLM_UpdateProtection();
        WLM_UpdateFlipSetting();

        WastelandSettings settings = WastelandSettings.Get();
        m_WLMRepairTimer += timeSlice;
        if (m_WLMRepairTimer >= 0.5)
        {
            m_WLMRepairTimer = 0;
            if (settings.EnableNoVehicleDamage)
                Maintenance_RepairAttachments();
        }

        m_WLMMaintenanceTimer += timeSlice;
        if (m_WLMMaintenanceTimer >= 1.0)
        {
            m_WLMMaintenanceTimer = 0;
            if (settings.EnableInfiniteBattery)
                Maintenance_Battery();
            if (settings.EnableInfiniteFuel)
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
        float cap = GetFluidCapacity(BoatFluid.FUEL);
        if (cap > 0 && GetFluidFraction(BoatFluid.FUEL) < 0.98)
            Fill(BoatFluid.FUEL, cap);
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

    override protected void SetActions()
    {
        super.SetActions();
        AddAction(ActionFlipVehicle);
    }
}
