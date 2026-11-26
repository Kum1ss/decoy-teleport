using CounterStrikeSharp.API;
using CounterStrikeSharp.API.Core;
using CounterStrikeSharp.API.Core.Attributes;
using CounterStrikeSharp.API.Modules.Events;
using System;
using System.Collections.Generic;

namespace DecoyTeleportPlugin;

[MinimumApiVersion(80)]
public class DecoyTeleportPlugin : BasePlugin
{
    public override string ModuleName => "Decoy Teleport";
    public override string ModuleVersion => "1.0.0";
    public override string ModuleAuthor => "Developer";
    public override string ModuleDescription => "Teleports player to decoy grenade landing position";

    private Dictionary<CBaseGrenade, CCSPlayerController> _decoyGrenades = new();
    private HashSet<CBaseGrenade> _processedGrenades = new();

    public override void Load(bool hotReload)
    {
        RegisterEventHandler<EventGrenadeThrown>(OnGrenadeThrown);
        RegisterEventHandler<EventItemEquip>(OnItemEquip);
        
        HookEntityOutput("decoy_projectile", "OnCreate", OnDecoyCreate);

        base.Load(hotReload);
    }

    private HookResult OnGrenadeThrown(EventGrenadeThrown @event, GameEventInfo info)
    {
        if (@event == null || @event.Userid == null)
            return HookResult.Continue;

        var player = @event.Userid;
        
        if (player == null || !player.IsValid)
            return HookResult.Continue;

        // Получаем брошенный объект гранаты
        var grenadeEntity = GetPlayerGrenadeEntity(player);
        
        if (grenadeEntity != null && grenadeEntity.DesignerName == "decoy_projectile")
        {
            _decoyGrenades[grenadeEntity] = player;
        }

        return HookResult.Continue;
    }

    private HookResult OnItemEquip(EventItemEquip @event, GameEventInfo info)
    {
        return HookResult.Continue;
    }

    private void OnDecoyCreate(CEntityInstance entity, string output, CEntityInstance activator, CEntityInstance caller, CVariant value, float delay)
    {
        if (entity == null || entity is not CBaseGrenade grenade)
            return;

        Task.Delay(100).ContinueWith(_ =>
        {
            Server.NextFrame(() =>
            {
                if (!_decoyGrenades.TryGetValue(grenade, out var player))
                    return;

                if (!player.IsValid || player.PlayerPawn == null || !player.PlayerPawn.IsValid)
                {
                    _decoyGrenades.Remove(grenade);
                    return;
                }

                // Получаем позицию гранаты при приземлении
                var grenadePos = grenade.AbsOrigin;
                
                if (grenadePos == null)
                    return;

                // Проверяем, обработали ли уже эту гранату
                if (_processedGrenades.Contains(grenade))
                    return;

                _processedGrenades.Add(grenade);

                // Телепортируем игрока на позицию гранаты
                TeleportPlayer(player, grenadePos);

                // Удаляем из словаря
                _decoyGrenades.Remove(grenade);
            });
        });
    }

    private void TeleportPlayer(CCSPlayerController player, Vector pos)
    {
        if (player == null || !player.IsValid || player.PlayerPawn == null || !player.PlayerPawn.IsValid)
            return;

        try
        {
            var pawn = player.PlayerPawn.Value;
            
            if (pawn == null || !pawn.IsValid)
                return;

            // Устанавливаем новую позицию
            pawn.AbsOrigin = pos;
            pawn.Teleport(pos, pawn.AbsRotation, pawn.AbsVelocity);

            // Логируем телепортацию
            Console.WriteLine($"[DecoyTeleport] Игрок {player.PlayerName} телепортирован в позицию {pos}");
        }
        catch (Exception ex)
        {
            Console.WriteLine($"[DecoyTeleport] Ошибка при телепортации: {ex.Message}");
        }
    }

    private CBaseGrenade? GetPlayerGrenadeEntity(CCSPlayerController player)
    {
        if (player == null || !player.IsValid)
            return null;

        try
        {
            var entities = Utilities.FindAllEntitiesByDesignerName<CBaseGrenade>("decoy_projectile");
            
            foreach (var grenade in entities)
            {
                if (grenade == null || !grenade.IsValid)
                    continue;

                // Проверяем, принадлежит ли граната этому игроку
                if (grenade.OwnerEntity?.Value is CCSPlayerController owner && owner == player)
                {
                    return grenade;
                }
            }
        }
        catch (Exception ex)
        {
            Console.WriteLine($"[DecoyTeleport] Ошибка при поиске гранаты: {ex.Message}");
        }

        return null;
    }

    public override void Unload(bool hotReload)
    {
        _decoyGrenades.Clear();
        _processedGrenades.Clear();
        base.Unload(hotReload);
    }
}
