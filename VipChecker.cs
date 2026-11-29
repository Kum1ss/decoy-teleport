using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Linq;
using System.Text.Json.Serialization;
using System.Threading.Tasks;
using CounterStrikeSharp.API.Core;
using MySqlConnector;

namespace DecoyTeleportPlugin;

public class PluginConfig : BasePluginConfig
{
    [JsonPropertyName("DbHost")]     public string DbHost        { get; set; } = "127.0.0.1";
    [JsonPropertyName("DbPort")]     public int    DbPort        { get; set; } = 3306;
    [JsonPropertyName("DbName")]     public string DbName        { get; set; } = "css";
    [JsonPropertyName("DbUser")]     public string DbUser        { get; set; } = "root";
    [JsonPropertyName("DbPassword")] public string DbPassword    { get; set; } = "";
    [JsonPropertyName("ServerId")]   public int    ServerId      { get; set; } = 1;
    [JsonPropertyName("AllowedGroups")]
    public List<string> AllowedGroups { get; set; } = new() { "VIPTEST", "PRO", "SPONSOR", "DIVINE", "SO-OWNER" };
    [JsonPropertyName("RecheckSeconds")]   public int    RecheckSeconds  { get; set; } = 300;
    [JsonPropertyName("NotVipMessage")]    public string NotVipMessage   { get; set; } = " \x01[\x06DecoyTeleport\x01] \x07Эта функция доступна только VIP-игрокам.";
}

public class VipChecker
{
    private readonly PluginConfig _cfg;

    // steamId64 -> (isVip, cachedAt)
    private readonly ConcurrentDictionary<ulong, (bool isVip, DateTime at)> _cache = new();

    public VipChecker(PluginConfig cfg) => _cfg = cfg;

    // Вызывается при авторизации игрока — прогревает кэш в фоне
    public void Preload(ulong steamId64)
    {
        Task.Run(() => FetchAndCacheAsync(steamId64));
    }

    // Синхронная проверка из кэша; если записи нет — возвращает false
    public bool IsVip(CCSPlayerController player)
    {
        if (player?.AuthorizedSteamID == null)
            return false;

        ulong sid64 = player.AuthorizedSteamID.SteamId64;

        if (_cache.TryGetValue(sid64, out var entry))
        {
            // Перепроверяем в фоне, если кэш устарел
            if ((DateTime.UtcNow - entry.at).TotalSeconds > _cfg.RecheckSeconds)
                Task.Run(() => FetchAndCacheAsync(sid64));

            return entry.isVip;
        }

        // Данных в кэше нет — запускаем запрос и возвращаем false до его завершения
        Task.Run(() => FetchAndCacheAsync(sid64));
        return false;
    }

    private async Task FetchAndCacheAsync(ulong steamId64)
    {
        try
        {
            // SteamID64 → SteamID32 (account_id в таблице vip_users)
            uint accountId = (uint)(steamId64 - 76561197960265728UL);

            long now = DateTimeOffset.UtcNow.ToUnixTimeSeconds();
            bool isVip = false;

            string connStr = $"Server={_cfg.DbHost};Port={_cfg.DbPort};Database={_cfg.DbName};" +
                             $"User={_cfg.DbUser};Password={_cfg.DbPassword};SslMode=None;AllowPublicKeyRetrieval=true;";

            await using var conn = new MySqlConnection(connStr);
            await conn.OpenAsync();

            await using var cmd = conn.CreateCommand();
            cmd.CommandText = @"
                SELECT `group`, `expires`
                FROM `vip_users`
                WHERE `account_id` = @aid AND `sid` = @sid
                LIMIT 1";
            cmd.Parameters.AddWithValue("@aid", accountId);
            cmd.Parameters.AddWithValue("@sid", _cfg.ServerId);

            await using var reader = await cmd.ExecuteReaderAsync();
            if (await reader.ReadAsync())
            {
                string group   = reader.GetString(0);
                long   expires = reader.GetInt64(1);

                bool notExpired = expires == 0 || expires > now;
                bool groupOk    = _cfg.AllowedGroups.Any(g => string.Equals(g, group, StringComparison.OrdinalIgnoreCase));

                isVip = notExpired && groupOk;
            }

            _cache[steamId64] = (isVip, DateTime.UtcNow);
        }
        catch (Exception ex)
        {
            Console.WriteLine($"[DecoyTeleport] VipChecker DB error: {ex.Message}");
        }
    }

    public void Invalidate(ulong steamId64) => _cache.TryRemove(steamId64, out _);
}
