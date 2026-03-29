#pragma semicolon 1
#pragma compress 1

#include <amxmodx>

#define PLUGIN  "Discord Example"
#define VERSION "1.0"
#define AUTHOR  "PWNED"

#include <discord>

// ============================================================================
// GLOBALS
// ============================================================================

new g_pcvar_webhook;
new g_pcvar_avatar_url;
new g_pcvar_image_url;

// ============================================================================
// LIFECYCLE
// ============================================================================

public plugin_init()
{
    register_plugin(PLUGIN, VERSION, AUTHOR);

    discord_init();

    g_pcvar_webhook    = create_cvar("discord_example_webhook", "", FCVAR_PROTECTED,
                                     "Webhook URL to deliver example messages to");
    g_pcvar_avatar_url = create_cvar("discord_example_avatar_url", "", 0,
                                     "Bot avatar image URL (optional, falls back to discord_example_image_url)");
    g_pcvar_image_url  = create_cvar("discord_example_image_url", "", 0,
                                     "Image URL shown in the !map embed (optional, falls back to discord_example_avatar_url)");

    register_clcmd("say /ping",   "command_ping");
    register_clcmd("say /info",   "command_info");
    register_clcmd("say /stats",  "command_stats");
    register_clcmd("say /map",    "command_map");
    register_clcmd("say /record", "command_record");
}

// ============================================================================
// COMMAND HANDLERS
// ============================================================================

public command_ping(id)
{
    new sz_webhook[256], sz_avatar[256], sz_image[256];
    if (!prepare_command_context(sz_webhook, charsmax(sz_webhook), sz_avatar, charsmax(sz_avatar), sz_image, charsmax(sz_image))) {
        return PLUGIN_CONTINUE;
    }

    send_ping(sz_webhook, sz_avatar);
    return PLUGIN_CONTINUE;
}

public command_info(id)
{
    new sz_webhook[256], sz_avatar[256], sz_image[256];
    if (!prepare_command_context(sz_webhook, charsmax(sz_webhook), sz_avatar, charsmax(sz_avatar), sz_image, charsmax(sz_image))) {
        return PLUGIN_CONTINUE;
    }

    send_server_info(sz_webhook, id);
    return PLUGIN_CONTINUE;
}

public command_stats(id)
{
    new sz_webhook[256], sz_avatar[256], sz_image[256];
    if (!prepare_command_context(sz_webhook, charsmax(sz_webhook), sz_avatar, charsmax(sz_avatar), sz_image, charsmax(sz_image))) {
        return PLUGIN_CONTINUE;
    }

    send_player_stats(sz_webhook, id, sz_avatar);
    return PLUGIN_CONTINUE;
}

public command_map(id)
{
    new sz_webhook[256], sz_avatar[256], sz_image[256];
    if (!prepare_command_context(sz_webhook, charsmax(sz_webhook), sz_avatar, charsmax(sz_avatar), sz_image, charsmax(sz_image))) {
        return PLUGIN_CONTINUE;
    }

    send_map_image(sz_webhook, sz_avatar, sz_image);
    return PLUGIN_CONTINUE;
}

public command_record(id)
{
    new sz_webhook[256], sz_avatar[256], sz_image[256];
    if (!prepare_command_context(sz_webhook, charsmax(sz_webhook), sz_avatar, charsmax(sz_avatar), sz_image, charsmax(sz_image))) {
        return PLUGIN_CONTINUE;
    }

    send_world_record_example(sz_webhook, id, sz_avatar, sz_image);
    return PLUGIN_CONTINUE;
}

// ============================================================================
// STOCK UTILITIES
// ============================================================================

stock send_ping(const sz_webhook[], const sz_avatar[])
{
    // demonstrates: avatar_url on discord_send_simple
    discord_send_simple(sz_webhook, "Server is online and accepting connections.", "Example Bot", sz_avatar);
}

stock send_server_info(const sz_webhook[], id)
{
    new sz_name[32], sz_map[32];
    get_user_name(id, sz_name, charsmax(sz_name));
    get_mapname(sz_map, charsmax(sz_map));

    discord_send_embed(
        sz_webhook,
        "Example Bot", "",
        "🖥️ Server Info",
        fmt("Requested by **%s**", sz_name),
        DISCORD_COLOR_DEFAULT,
        fmt("%s  •  %d players online", sz_map, get_playersnum())
    );
}

stock send_player_stats(const sz_webhook[], id, const sz_avatar[])
{
    new sz_name[32], sz_map[32];
    get_user_name(id, sz_name, charsmax(sz_name));
    get_mapname(sz_map, charsmax(sz_map));

    new EzJSON:fields = ezjson_init_array();
    add_field(fields, "Frags",  fmt("`%d`", get_user_frags(id)),  true);
    add_field(fields, "Deaths", fmt("`%d`", get_user_deaths(id)), true);
    add_field(fields, "Map",    fmt("`%s`", sz_map),               true);

    // demonstrates: content (plain text above the embed) and avatar_url
    discord_send_embed(
        sz_webhook,
        "Example Bot", "",
        fmt("📊 Stats: %s", sz_name),
        "Current session statistics.",
        DISCORD_COLOR_SUCCESS,
        fmt("Players online: %d", get_playersnum()),
        "", "", fields,
        "",                             // image_url — omitted here
        fmt("Stats requested by %s", sz_name), // content: plain text above the embed
        sz_avatar                       // avatar_url
    );

    ezjson_free(fields);
}

stock send_map_image(const sz_webhook[], const sz_avatar[], const sz_image[])
{
    new sz_map[32];
    get_mapname(sz_map, charsmax(sz_map));

    // demonstrates: image_url (large image below embed description) and avatar_url
    discord_send_embed(
        sz_webhook,
        "Example Bot", "",
        fmt("🗺️ Current Map: %s", sz_map),
        fmt("**%d** player(s) online", get_playersnum()),
        DISCORD_COLOR_DEFAULT,
        "Map Info",
        "", "",  EzInvalid_JSON,
        sz_image,   // image_url: large image rendered below the description
        "",         // content — omitted here
        sz_avatar   // avatar_url
    );
}

stock send_world_record_example(const sz_webhook[], id, const sz_avatar[], const sz_image[])
{
    new sz_name[32], sz_map[32], sz_server[64], sz_date[32];
    get_user_name(id, sz_name, charsmax(sz_name));
    get_mapname(sz_map, charsmax(sz_map));
    get_cvar_string("hostname", sz_server, charsmax(sz_server));
    get_time("%Y-%m-%d %H:%M:%S", sz_date, charsmax(sz_date));

    new EzJSON:fields = ezjson_init_array();
    add_field(fields, "Player",     fmt("`%s`", sz_name), true);
    add_field(fields, "Time",       "`45.770 (-0.263)`",  true);
    add_field(fields, "Additional", "`Sync: 92.19% | Strafes: 134 | Jumps: 48`", false);
    add_field(fields, "Date",       fmt("`%s`", sz_date), true);
    add_field(fields, "Run ID",     "`511316`",           true);
    add_field(fields, "Server",     fmt("`%s`", sz_server), false);

    discord_send_embed(
        sz_webhook,
        "Example Bot", "",
        fmt("World Record • %s", sz_map),
        "Example record card with a large image banner below the embed.",
        0xF1C40F,
        "Record Example",
        "", sz_avatar, fields,
        sz_image,   // image_url: large banner below the embed body
        "",         // content
        sz_avatar   // avatar_url
    );

    ezjson_free(fields);
}

stock add_field(EzJSON:fields, const sz_name[], const sz_value[], bool:is_inline)
{
    new EzJSON:field = ezjson_init_object();
    ezjson_object_set_string(field, "name",   sz_name);
    ezjson_object_set_string(field, "value",  sz_value);
    ezjson_object_set_bool  (field, "inline", is_inline);
    ezjson_array_append_value(fields, field);
    ezjson_free(field);
}

stock bool:prepare_command_context(sz_webhook[], webhook_len, sz_avatar[], avatar_len, sz_image[], image_len)
{
    get_pcvar_string(g_pcvar_webhook, sz_webhook, webhook_len);
    if (sz_webhook[0] == EOS) {
        return false;
    }

    resolve_media_urls(sz_avatar, avatar_len, sz_image, image_len);
    return true;
}

stock resolve_media_urls(sz_avatar[], avatar_len, sz_image[], image_len)
{
    get_pcvar_string(g_pcvar_avatar_url, sz_avatar, avatar_len);
    get_pcvar_string(g_pcvar_image_url, sz_image, image_len);

    if (sz_avatar[0] == EOS && sz_image[0] != EOS) {
        copy(sz_avatar, avatar_len, sz_image);
    }

    if (sz_image[0] == EOS && sz_avatar[0] != EOS) {
        copy(sz_image, image_len, sz_avatar);
    }
}
