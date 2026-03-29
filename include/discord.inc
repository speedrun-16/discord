#if defined _discord_included
    #endinput
#endif
#define _discord_included

#pragma semicolon 1

/*
 * Usage:
 *   discord_init();   // call once from plugin_init()
 *
 *   discord_send_embed(webhook_url, "Bot", "", "Title", "Body",
 *                      DISCORD_COLOR_SUCCESS, "Footer");
 *   discord_send_embed(webhook_url, "Bot", "", "Title", "Body",
 *                      DISCORD_COLOR_SUCCESS, "Footer", "", "", EzInvalid_JSON,
 *                      "https://example.com/image.png",  // image_url
 *                      "@here New record!",              // content (text above embed)
 *                      "https://example.com/avatar.png"); // avatar_url
 *   discord_send_simple(webhook_url, "plain text", "Bot", "https://example.com/avatar.png");
 */

#include <amxmodx>
#include <xs>
#include <easy_http>

// ============================================================================
// CONSTANTS
// ============================================================================

#define DISCORD_CACHE_DIR           ".cache"
#define DISCORD_QUEUE_FILE          "discord_queue.json"
#define DISCORD_MAX_RETRIES         20
#define DISCORD_PROCESS_INTERVAL    1.1

#define DISCORD_COLOR_DEFAULT       0x3498DB    // blue
#define DISCORD_COLOR_SUCCESS       0x2ECC71    // green
#define DISCORD_COLOR_WARNING       0xE67E22    // orange
#define DISCORD_COLOR_ERROR         0xE74C3C    // red

// ============================================================================
// GLOBALS
// ============================================================================

new EzJSON:g_discord_queue = EzInvalid_JSON;
new bool:g_discord_request_active = false;
new Float:g_discord_resume_at = 0.0;
new g_discord_cache_path[128];
new g_discord_task_id = -1;
new g_discord_max_retries = DISCORD_MAX_RETRIES;
new Float:g_discord_process_interval = DISCORD_PROCESS_INTERVAL;

// ============================================================================
// API
// ============================================================================

/**
 * @brief Initialize the Discord message queue system.
 *
 * Sets up the cache directory, loads any queued messages persisted to disk,
 * and starts the processing task if messages are waiting.
 * Call once from plugin_init().
 *
 * @param[in] cache_dir          Subdirectory under amxx_datadir for the queue file (default: DISCORD_CACHE_DIR)
 * @param[in] queue_file         Queue file name within cache_dir (default: DISCORD_QUEUE_FILE)
 * @param[in] max_retries        Max consecutive 429 retries before dropping a message (default: DISCORD_MAX_RETRIES)
 * @param[in] process_interval   Seconds between queue processing ticks (default: DISCORD_PROCESS_INTERVAL)
 *
 * @noreturn
 */
stock discord_init(const cache_dir[] = DISCORD_CACHE_DIR, const queue_file[] = DISCORD_QUEUE_FILE,
                   max_retries = DISCORD_MAX_RETRIES, Float:process_interval = DISCORD_PROCESS_INTERVAL)
{
    g_discord_max_retries = max_retries;
    g_discord_process_interval = process_interval;

    new sz_data_dir[64], sz_cache_dir[128];

    get_localinfo("amxx_datadir", sz_data_dir, charsmax(sz_data_dir));
    formatex(sz_cache_dir, charsmax(sz_cache_dir), "%s/%s", sz_data_dir, cache_dir);

    if (!dir_exists(sz_cache_dir)) {
        mkdir(sz_cache_dir);
    }

    formatex(g_discord_cache_path, charsmax(g_discord_cache_path), "%s/%s", sz_cache_dir, queue_file);

    g_discord_task_id = xs_find_freetaskid();

    _discord_load_queue();

    if (ezjson_array_get_count(g_discord_queue) > 0) {
        set_task(g_discord_process_interval, "task_discord_process_queue", g_discord_task_id, .flags = "b");
    }
}

/**
 * @brief Queue a rich embed message for delivery to a Discord webhook.
 *
 * @param[in] webhook_url    Discord webhook URL
 * @param[in] bot_name       Display name shown as the message sender
 * @param[in] author_name    Embed author field (pass "" to omit)
 * @param[in] title          Embed title text
 * @param[in] description    Embed body text
 * @param[in] color          Embed accent color (use DISCORD_COLOR_* constants)
 * @param[in] footer_text    Footer text
 * @param[in] title_url      Optional URL to make the title clickable
 * @param[in] thumbnail_url  Optional small thumbnail image URL (top-right corner of embed)
 * @param[in] fields         Optional EzJSON array of embed field objects
 * @param[in] image_url      Optional large image URL displayed below the embed description
 * @param[in] content        Optional plain text shown above the embed (supports @mentions)
 * @param[in] avatar_url     Optional URL to override the bot's avatar for this message
 *
 * @noreturn
 */
stock discord_send_embed(const webhook_url[], const bot_name[], const author_name[], const title[],
                         const description[], color, const footer_text[], const title_url[] = "",
                         const thumbnail_url[] = "", EzJSON:fields = EzInvalid_JSON,
                         const image_url[] = "", const content[] = "", const avatar_url[] = "")
{
    new EzJSON:msg = ezjson_init_object();
    ezjson_object_set_bool(msg, "is_simple", false);
    ezjson_object_set_string(msg, "url", webhook_url);
    ezjson_object_set_string(msg, "bot_name", bot_name);
    ezjson_object_set_string(msg, "author", author_name);
    ezjson_object_set_string(msg, "title", title);
    ezjson_object_set_string(msg, "description", description);
    ezjson_object_set_number(msg, "color", color);
    ezjson_object_set_string(msg, "footer", footer_text);

    if (title_url[0] != EOS) {
        ezjson_object_set_string(msg, "title_url", title_url);
    }
    if (thumbnail_url[0] != EOS) {
        ezjson_object_set_string(msg, "thumbnail_url", thumbnail_url);
    }
    if (fields != EzInvalid_JSON && ezjson_is_array(fields)) {
        new sz_fields[1536];
        ezjson_serial_to_string(fields, sz_fields, charsmax(sz_fields));
        ezjson_object_set_string(msg, "fields_json", sz_fields);
    }
    if (image_url[0] != EOS) {
        ezjson_object_set_string(msg, "image_url", image_url);
    }
    if (content[0] != EOS) {
        ezjson_object_set_string(msg, "content", content);
    }
    if (avatar_url[0] != EOS) {
        ezjson_object_set_string(msg, "avatar_url", avatar_url);
    }

    new sz_timestamp[32];
    _discord_iso_timestamp(sz_timestamp, charsmax(sz_timestamp));
    ezjson_object_set_string(msg, "timestamp", sz_timestamp);

    _discord_enqueue(msg);
}

/**
 * @brief Queue a plain text message for delivery to a Discord webhook.
 *
 * @param[in] webhook_url   Discord webhook URL
 * @param[in] message       Message content
 * @param[in] bot_name      Display name shown as the message sender
 * @param[in] avatar_url    Optional URL to override the bot's avatar for this message
 *
 * @noreturn
 */
stock discord_send_simple(const webhook_url[], const message[], const bot_name[], const avatar_url[] = "")
{
    new EzJSON:msg = ezjson_init_object();
    ezjson_object_set_bool(msg, "is_simple", true);
    ezjson_object_set_string(msg, "url", webhook_url);
    ezjson_object_set_string(msg, "bot_name", bot_name);
    ezjson_object_set_string(msg, "description", message);

    if (avatar_url[0] != EOS) {
        ezjson_object_set_string(msg, "avatar_url", avatar_url);
    }

    _discord_enqueue(msg);
}

// ============================================================================
// TASK HANDLERS
// ============================================================================

/**
 * @brief Periodic task that dequeues and sends the next pending message.
 *
 * Skips if a request is already in flight or the queue is paused for rate
 * limiting. Removes itself when the queue is empty.
 *
 * @noreturn
 */
public task_discord_process_queue()
{
    if (get_gametime() < g_discord_resume_at || g_discord_request_active) {
        return;
    }

    if (ezjson_array_get_count(g_discord_queue) == 0) {
        remove_task(g_discord_task_id);
        return;
    }

    new EzJSON:msg = ezjson_array_get_value(g_discord_queue, 0);
    if (!ezjson_is_object(msg)) {
        // corrupt entry - drop and retry next cycle
        ezjson_array_remove(g_discord_queue, 0);
        _discord_save_queue();
        ezjson_free(msg);
        return;
    }

    new EzJSON:body = ezjson_init_object();
    new sz_url[256], sz_bot[64], sz_avatar[256];

    ezjson_object_get_string(msg, "bot_name", sz_bot, charsmax(sz_bot));
    if (sz_bot[0] != EOS) {
        ezjson_object_set_string(body, "username", sz_bot);
    }
    if (ezjson_object_get_string(msg, "avatar_url", sz_avatar, charsmax(sz_avatar))) {
        ezjson_object_set_string(body, "avatar_url", sz_avatar);
    }

    if (ezjson_object_get_bool(msg, "is_simple")) {
        new sz_desc[1024];
        ezjson_object_get_string(msg, "description", sz_desc, charsmax(sz_desc));
        ezjson_object_set_string(body, "content", sz_desc);
    } else {
        new EzJSON:embeds = ezjson_init_array();
        new EzJSON:embed = ezjson_init_object();

        new sz_author[64];
        ezjson_object_get_string(msg, "author", sz_author, charsmax(sz_author));
        if (sz_author[0] != EOS) {
            new EzJSON:author_obj = ezjson_init_object();
            ezjson_object_set_string(author_obj, "name", sz_author);
            ezjson_object_set_value(embed, "author", author_obj);
            ezjson_free(author_obj);
        }

        new sz_title[128], sz_desc[1024], sz_footer[128], sz_temp[1536];

        ezjson_object_get_string(msg, "title", sz_title, charsmax(sz_title));
        ezjson_object_get_string(msg, "description", sz_desc, charsmax(sz_desc));
        ezjson_object_set_string(embed, "title", sz_title);
        ezjson_object_set_string(embed, "description", sz_desc);
        ezjson_object_set_number(embed, "color", ezjson_object_get_number(msg, "color"));

        if (ezjson_object_get_string(msg, "title_url", sz_temp, charsmax(sz_temp))) {
            ezjson_object_set_string(embed, "url", sz_temp);
        }
        if (ezjson_object_get_string(msg, "thumbnail_url", sz_temp, charsmax(sz_temp))) {
            new EzJSON:thumb = ezjson_init_object();
            ezjson_object_set_string(thumb, "url", sz_temp);
            ezjson_object_set_value(embed, "thumbnail", thumb);
            ezjson_free(thumb);
        }
        if (ezjson_object_get_string(msg, "image_url", sz_temp, charsmax(sz_temp))) {
            new EzJSON:image = ezjson_init_object();
            ezjson_object_set_string(image, "url", sz_temp);
            ezjson_object_set_value(embed, "image", image);
            ezjson_free(image);
        }
        if (ezjson_object_get_string(msg, "timestamp", sz_temp, charsmax(sz_temp))) {
            ezjson_object_set_string(embed, "timestamp", sz_temp);
        }
        if (ezjson_object_get_string(msg, "fields_json", sz_temp, charsmax(sz_temp))) {
            new EzJSON:fields = ezjson_parse(sz_temp);
            if (ezjson_is_array(fields)) {
                ezjson_object_set_value(embed, "fields", fields);
            }
            ezjson_free(fields);
        }

        ezjson_object_get_string(msg, "footer", sz_footer, charsmax(sz_footer));
        if (sz_footer[0] != EOS) {
            new EzJSON:footer_obj = ezjson_init_object();
            ezjson_object_set_string(footer_obj, "text", sz_footer);
            ezjson_object_set_value(embed, "footer", footer_obj);
            ezjson_free(footer_obj);
        }

        ezjson_array_append_value(embeds, embed);
        ezjson_free(embed);
        ezjson_object_set_value(body, "embeds", embeds);
        ezjson_free(embeds);

        if (ezjson_object_get_string(msg, "content", sz_desc, charsmax(sz_desc))) {
            ezjson_object_set_string(body, "content", sz_desc);
        }
    }

    new EzHttpOptions:opts = ezhttp_create_options();
    ezhttp_option_set_header(opts, "Content-Type", "application/json");
    ezhttp_option_set_body_from_json(opts, body);

    ezjson_object_get_string(msg, "url", sz_url, charsmax(sz_url));
    ezhttp_post(sz_url, "discord_on_response", opts);
    g_discord_request_active = true;

    ezjson_free(body);
    ezjson_free(msg);
}

/**
 * @brief HTTP response callback for Discord webhook requests.
 *
 * Handles success, rate limiting (with exponential retry), and hard errors.
 * On rate limit, pauses the queue until Discord's retry_after window expires.
 * Drops the message after DISCORD_MAX_RETRIES consecutive 429 responses.
 *
 * @noreturn
 */
public discord_on_response(EzHttpRequest:request_id)
{
    g_discord_request_active = false;

    new http_status = ezhttp_get_http_code(request_id);
    new EzHttpErrorCode:error_code = ezhttp_get_error_code(request_id);

    if (error_code == EZH_OK && http_status >= 200 && http_status < 300) {
        ezjson_array_remove(g_discord_queue, 0);
        _discord_save_queue();
        return;
    }

    new EzJSON:msg = ezjson_array_get_value(g_discord_queue, 0);

    if (http_status == 429) {
        new retries = ezjson_object_get_number(msg, "retries");

        if (retries < g_discord_max_retries) {
            ezjson_object_set_number(msg, "retries", retries + 1);
            _discord_save_queue();

            // parse retry_after from discord's response body
            new Float:retry_after = 2.0;
            new EzJSON:json_resp = ezhttp_parse_json_response(request_id);
            if (ezjson_is_object(json_resp)) {
                new Float:server_after = ezjson_object_get_real(json_resp, "retry_after");
                if (server_after > 0.0) {
                    retry_after = server_after + 0.5;  // small buffer to avoid immediate re-rate-limit
                }
            }
            ezjson_free(json_resp);

            log_amx("[Discord] rate limited (429) - retrying in %.1fs (attempt %d/%d)",
                    retry_after, retries + 1, g_discord_max_retries);
            g_discord_resume_at = get_gametime() + retry_after;
        } else {
            log_amx("[Discord] failed after %d retries (rate limited) - dropping message", g_discord_max_retries);
            ezjson_array_remove(g_discord_queue, 0);
            _discord_save_queue();
        }

        ezjson_free(msg);
        return;
    }

    new sz_error[256], sz_url[256];
    ezhttp_get_error_message(request_id, sz_error, charsmax(sz_error));
    ezhttp_get_url(request_id, sz_url, charsmax(sz_url));
    log_amx("[Discord] failed to send to %s - status %d, error %d: %s - dropping",
            sz_url, http_status, error_code, sz_error);

    ezjson_array_remove(g_discord_queue, 0);
    _discord_save_queue();
    ezjson_free(msg);
}

// ============================================================================
// INTERNAL
// ============================================================================

stock _discord_enqueue(EzJSON:msg)
{
    ezjson_object_set_number(msg, "retries", 0);
    ezjson_array_append_value(g_discord_queue, msg);
    ezjson_free(msg);

    _discord_save_queue();

    if (!task_exists(g_discord_task_id)) {
        set_task(g_discord_process_interval, "task_discord_process_queue", g_discord_task_id, .flags = "b");
    }
}

stock _discord_save_queue()
{
    ezjson_serial_to_file(g_discord_queue, g_discord_cache_path, true);
}

stock _discord_load_queue()
{
    if (g_discord_queue != EzInvalid_JSON) {
        ezjson_free(g_discord_queue);
    }

    if (file_exists(g_discord_cache_path)) {
        g_discord_queue = ezjson_parse(g_discord_cache_path, true);
        if (ezjson_is_array(g_discord_queue)) {
            log_amx("[Discord] loaded %d message(s) from queue", ezjson_array_get_count(g_discord_queue));
            return;
        }
    }

    g_discord_queue = ezjson_init_array();
}

stock _discord_iso_timestamp(buffer[], len)
{
    new sz_t[12];
    new year, month, day, hour, minute, second;

    // get_time has no batch call, so we make 6 separate calls
    get_time("%Y", sz_t, charsmax(sz_t)); year   = str_to_num(sz_t);
    get_time("%m", sz_t, charsmax(sz_t)); month  = str_to_num(sz_t);
    get_time("%d", sz_t, charsmax(sz_t)); day    = str_to_num(sz_t);
    get_time("%H", sz_t, charsmax(sz_t)); hour   = str_to_num(sz_t);
    get_time("%M", sz_t, charsmax(sz_t)); minute = str_to_num(sz_t);
    get_time("%S", sz_t, charsmax(sz_t)); second = str_to_num(sz_t);

    formatex(buffer, len, "%d-%02d-%02dT%02d:%02d:%02d.000Z",
             year, month, day, hour, minute, second);
}
