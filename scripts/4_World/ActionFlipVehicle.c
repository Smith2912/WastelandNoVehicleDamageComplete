class ActionFlipVehicle : ActionInteractBase
{
    void ActionFlipVehicle()
    {
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
        m_StanceMask = DayZPlayerConstants.STANCEMASK_CROUCH | DayZPlayerConstants.STANCEMASK_ERECT;
    }

    override string GetText() { return "Flip Vehicle"; }

    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINone;
        // Check the resolved car below, not the ruin state of a door/wheel.
        m_ConditionTarget = new CCTNone;
    }

    protected Transport ResolveVehicle(ActionTarget target)
    {
        if (!target || !target.GetObject())
            return null;
        Object object = target.GetObject();
        Transport vehicle = CarScript.Cast(object);
        if (!vehicle)
            vehicle = BoatScript.Cast(object);
        if (vehicle)
        {
            if (target.GetParent() && target.GetParent() != vehicle)
                return null;
            return vehicle;
        }
        vehicle = CarScript.Cast(target.GetParent());
        if (!vehicle)
            vehicle = BoatScript.Cast(target.GetParent());
        if (!vehicle)
            return null;
        EntityAI attachment = EntityAI.Cast(object);
        if (attachment && attachment.GetHierarchyParent() == vehicle)
            return vehicle;
        // Some native model proxies use scene rather than inventory parenting.
        if (object.GetParent() == vehicle)
            return vehicle;
        return null;
    }

    protected bool IsFlipEnabledFor(Transport vehicle)
    {
        CarScript car = CarScript.Cast(vehicle);
        if (car)
            return car.WLM_IsFlipEnabled();
        BoatScript boat = BoatScript.Cast(vehicle);
        if (boat)
            return boat.WLM_IsFlipEnabled();
        return false;
    }

    protected float DistanceToVehicleSq(Transport vehicle, vector worldPosition, vector minimum, vector maximum)
    {
        vector localPosition = vehicle.WorldToModel(worldPosition);
        vector closest;
        closest[0] = Math.Clamp(localPosition[0], minimum[0], maximum[0]);
        closest[1] = Math.Clamp(localPosition[1], minimum[1], maximum[1]);
        closest[2] = Math.Clamp(localPosition[2], minimum[2], maximum[2]);
        return vector.DistanceSq(worldPosition, vehicle.ModelToWorld(closest));
    }

    protected bool IsWithinVehicleReach(PlayerBase player, Transport vehicle)
    {
        vector bounds[2];
        if (!player || !vehicle || !vehicle.GetCollisionBox(bounds))
            return false;
        float reachSq = UAMaxDistances.DEFAULT * UAMaxDistances.DEFAULT;
        if (DistanceToVehicleSq(vehicle, player.GetPosition(), bounds[0], bounds[1]) <= reachSq)
            return true;
        vector head;
        MiscGameplayFunctions.GetHeadBonePos(player, head);
        return DistanceToVehicleSq(vehicle, head, bounds[0], bounds[1]) <= reachSq;
    }

    protected bool CanFlip(PlayerBase player, Transport vehicle)
    {
        if (!vehicle || vehicle.IsDamageDestroyed() || !IsFlipEnabledFor(vehicle))
            return false;
        if (!IsWithinVehicleReach(player, vehicle) || vehicle.HasCrew())
            return false;
        if (GetVelocity(vehicle).LengthSq() > 0.25 || dBodyGetAngularVelocity(vehicle).LengthSq() > 0.25)
            return false;
        return vehicle.IsActionFlipped(player);
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        return CanFlip(player, ResolveVehicle(target));
    }

    override void OnExecuteServer(ActionData action_data)
    {
        if (!GetGame().IsServer() || !action_data)
            return;
        Transport vehicle = ResolveVehicle(action_data.m_Target);
        if (!CanFlip(action_data.m_Player, vehicle))
            return;

        vector bounds[2];
        if (!vehicle.GetCollisionBox(bounds))
            return;
        vector orientation = vehicle.GetOrientation();
        orientation[1] = 0;
        orientation[2] = 0;
        vector matrix[4];
        Math3D.YawPitchRollMatrix(orientation, matrix);
        float lift = 0.8;
        if (BoatScript.Cast(vehicle))
            lift = 0.5;
        matrix[3] = vehicle.GetPosition() + Vector(0, lift, 0);

        vector centerLocal = (bounds[0] + bounds[1]) * 0.5;
        vector center = centerLocal.Multiply4(matrix);
        vector size = bounds[1] - bounds[0];
        array<Object> excluded = new array<Object>;
        excluded.Insert(vehicle);
        if (vehicle.GetInventory())
        {
            for (int i = 0; i < vehicle.GetInventory().AttachmentCount(); i++)
                excluded.Insert(vehicle.GetInventory().GetAttachmentFromIndex(i));
        }
        // Do not teleport into a player, wall or low roof; requester is not excluded.
        if (GetGame().IsBoxCollidingGeometry(center, orientation, size, ObjIntersectGeom, ObjIntersectGeom, excluded))
        {
            action_data.m_Player.MessageStatus("Cannot flip: clear the space around and above the vehicle.");
            return;
        }

        dBodySetAngularVelocity(vehicle, vector.Zero);
        SetVelocity(vehicle, vector.Zero);
        vehicle.SetTransform(matrix);
        dBodyActive(vehicle, ActiveState.ACTIVE);
        vehicle.SetSynchDirty();
    }
}
