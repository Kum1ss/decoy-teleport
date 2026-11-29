using CounterStrikeSharp.API;
using CounterStrikeSharp.API.Core;
using CounterStrikeSharp.API.Core.Attributes;
using CounterStrikeSharp.API.Modules.Utils;
using System;

namespace DecoyTeleportPlugin;

[MinimumApiVersion(379)]
public class DecoyTeleportPlugin : BasePlugin, IPluginConfig<PluginConfig>
{
    public override string ModuleName        => "Decoy Teleport";
    public override string ModuleVersion     => "1.1.0";
    public override string ModuleAuthor      => "Developer";
    public override string ModuleDescription => "Teleports VIP players to decoy grenade landing position";

    public PluginConfig Config { get; set; } = new();

    private VipChecker? _vip;

    public void OnConfigParsed(PluginConfig config)
    {
        Config = config;
        _vip   = new VipChecker(config);
    }

    public override void Load(bool hotReload)
    {
        RegisterEventHandler<EventDecoyStarted>(OnDecoyStarted);

        RegisterListener<Listeners.OnClientAuthorized>((slot, steamId) =>
        {
            _vip?.Preload(steamId.SteamId64);
        });

        RegisterListener<Listeners.OnClientDisconnect>(slot =>
        {
            var player = Utilities.GetPlayerFromSlot(slot);
            if (player?.AuthorizedSteamID != null)
                _vip?.Invalidate(player.AuthorizedSteamID.SteamId64);
        });

        base.Load(hotReload);
    }

    private HookResult OnDecoyStarted(EventDecoyStarted @event, GameEventInfo info)
    {
        if (@event == null)
            return HookResult.Continue;

        var player = @event.Userid;

        if (player == null || !player.IsValid || player.IsBot || player.IsHLTV)
            return HookResult.Continue;

        if (_vip == null || !_vip.IsVip(player))
        {
            player.PrintToChat(Config.NotVipMessage);
            return HookResult.Continue;
        }

        if (!IsValidDecoyProjectile(@event.Entityid))
            return HookResult.Continue;

        if (player.PlayerPawn == null || !player.PlayerPawn.IsValid)
            return HookResult.Continue;

        var pawn = player.PlayerPawn.Value;
        if (pawn == null || !pawn.IsValid)
            return HookResult.Continue;

        TeleportPlayer(pawn, player, new Vector(@event.X, @event.Y, @event.Z));

        return HookResult.Continue;
    }

    private static bool IsValidDecoyProjectile(int entityId)
    {
        try
        {
            var grenade = Utilities.GetEntityFromIndex<CBaseEntity>(entityId);
            return grenade != null && grenade.IsValid && grenade.DesignerName == "decoy_projectile";
        }
        catch (Exception ex)
        {
            Console.WriteLine($"[DecoyTeleport] Grenade validation error: {ex.Message}");
            return false;
        }
    }

    private static void TeleportPlayer(CCSPlayerPawn pawn, CCSPlayerController player, Vector pos)
    {
        if (pawn == null || !pawn.IsValid || player == null || !player.IsValid)
            return;

        try
        {
            pawn.Teleport(pos, pawn.AbsRotation, pawn.AbsVelocity);
            Console.WriteLine($"[DecoyTeleport] '{player.PlayerName}' teleported to ({pos.X:F2}, {pos.Y:F2}, {pos.Z:F2})");
        }
        catch (Exception ex)
        {
            Console.WriteLine($"[DecoyTeleport] Teleport error for '{player.PlayerName}': {ex.Message}");
        }
    }

    public override void Unload(bool hotReload)
    {
        base.Unload(hotReload);
    }
}
