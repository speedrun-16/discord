# discord
![Author](https://img.shields.io/badge/Author-PWNED-8cf?style=for-the-badge "Author") ![Version](https://img.shields.io/badge/Version-1.0-blue?style=for-the-badge "Version")

Discord webhook integration for AMX Mod X plugins. Queued delivery with automatic rate-limit handling and rich embed support.

---

## ☰ Important

Do not use this library from multiple loaded plugins at the same time unless you fully isolate each instance yourself.

Recommended setup:

- Create one dedicated Discord sender plugin.
- Call `discord_init()` only in that plugin.
- Route all Discord messages through that single owner plugin using your own natives, forwards, or plugin-specific API.

Why:

- Each plugin gets its own in-memory queue and retry state.
- By default, every instance writes to the same cache file: `<amxx_datadir>/.cache/discord_queue.json`.
- Multiple plugins can overwrite each other's queue file, duplicate sends, and break rate-limit handling because retry timing is not coordinated across plugin instances.

If you absolutely must load this library in more than one plugin, give every instance its own `cache_dir` and `queue_file`. Even then, rate-limit coordination is still per-plugin, so a single sender plugin is the recommended architecture.

## ☰ Features

- Persistent message queue: queued messages survive map changes via JSON disk storage.
- Rate-limit handling: parses Discord's `retry_after` and pauses the queue automatically on HTTP 429 responses.
- Rich embeds: title, description, color, footer, timestamp, thumbnail, clickable URL, custom fields, and large image banners.
- Plain text messages: lightweight option for simple notifications.

## ☰ Installation

- Include it in your plugin:

```pawn
#include <discord>
```

- Call `discord_init()` once from your dedicated Discord sender plugin's `plugin_init()`.

## ☰ Quick Start

### Initialization

```pawn
public plugin_init()
{
    discord_init();
}
```

### Simple text message

```pawn
discord_send_simple(webhook_url, "Server is back online!", "My Bot");
```

### Rich embed

```pawn
discord_send_embed(
    webhook_url,
    "My Bot",            // bot display name
    "",                  // author field (pass "" to omit)
    "New Record!",
    "Set by **Player** with a time of **1:23.456**",
    DISCORD_COLOR_SUCCESS,
    "de_dust | 14 players online"
);
```

### Embed with custom fields

```pawn
new EzJSON:fields = ezjson_init_array();

new EzJSON:field = ezjson_init_object();
ezjson_object_set_string(field, "name",   "Jumps");
ezjson_object_set_string(field, "value",  "`42`");
ezjson_object_set_bool  (field, "inline", true);
ezjson_array_append_value(fields, field);
ezjson_free(field);

discord_send_embed(
    webhook_url, "My Bot", "", "Run Stats", "Details below",
    DISCORD_COLOR_DEFAULT, "footer", "", "", fields
);

ezjson_free(fields);
```

### Record card with banner image

```pawn
new EzJSON:fields = ezjson_init_array();
add_field(fields, "Player", "`player`", true);
add_field(fields, "Time", "`12.770 (-0.263)`", true);
add_field(fields, "Additional", "`Sync: 95.19% | Strafes: 53 | Jumps: 16`", false);

discord_send_embed(
    webhook_url,
    "Announcer", "",
    "World Record | speedrun_chemical",
    "Record card example with fields, a thumbnail, and a large image banner.",
    0xF1C40F,
    "bhop",
    "",
    "https://example.com/player-avatar.jpg", // thumbnail_url
    fields,
    "https://example.com/map-banner.jpg",    // image_url
    "",
    "https://example.com/bot-avatar.jpg"     // avatar_url
);

ezjson_free(fields);
```

---

## ☰ API Reference

### `discord_init()`

Initialize the message queue system. Call once from `plugin_init()`.

This library is designed to have a single active owner plugin. Do not call `discord_init()` from multiple loaded plugins against the default cache path.

```pawn
stock discord_init(
    const cache_dir[]       = DISCORD_CACHE_DIR,
    const queue_file[]      = DISCORD_QUEUE_FILE,
    max_retries             = DISCORD_MAX_RETRIES,
    Float:process_interval  = DISCORD_PROCESS_INTERVAL
)
```

Sets up the cache directory at `<amxx_datadir>/<cache_dir>/<queue_file>`, loads any messages that were queued before the last map change, and starts the processing task if needed.

Parameters:

| Parameter | Default | Description |
|---|---|---|
| `cache_dir` | `".cache"` | Subdirectory under `amxx_datadir` where the queue file is stored |
| `queue_file` | `"discord_queue.json"` | Queue file name within `cache_dir` |
| `max_retries` | `20` | Max consecutive 429 responses before a message is dropped |
| `process_interval` | `1.1` | Seconds between queue processing ticks |

### `discord_send_embed()`

Queue a rich embed message for delivery to a webhook.

```pawn
stock discord_send_embed(
    const webhook_url[],
    const bot_name[],
    const author_name[],
    const title[],
    const description[],
    color,
    const footer_text[],
    const title_url[]     = "",
    const thumbnail_url[] = "",
    EzJSON:fields         = EzInvalid_JSON,
    const image_url[]     = "",
    const content[]       = "",
    const avatar_url[]    = ""
)
```

Parameters:

| Parameter | Description |
|---|---|
| `webhook_url` | Discord webhook URL |
| `bot_name` | Display name shown as the message sender |
| `author_name` | Embed author field, pass `""` to omit |
| `title` | Embed title text |
| `description` | Main embed body text, supports Discord markdown |
| `color` | Embed accent color, use `DISCORD_COLOR_*` constants or a raw integer |
| `footer_text` | Footer text shown at the bottom of the embed |
| `title_url` | Optional URL to make the title clickable |
| `thumbnail_url` | Optional small thumbnail image URL shown in the top-right corner |
| `fields` | Optional `EzJSON` array of field objects |
| `image_url` | Optional large image URL displayed below the embed description |
| `content` | Optional plain text shown above the embed, supports `@mentions` |
| `avatar_url` | Optional URL to override the bot's avatar for this message |

Example:

```pawn
discord_send_embed(
    webhook_url,
    "Announcer", "",
    "Player Connected",
    "**PlayerName** joined the server.",
    DISCORD_COLOR_DEFAULT,
    "de_dust2 | 8 players"
);
```

### `discord_send_simple()`

Queue a plain text message for delivery to a webhook.

```pawn
stock discord_send_simple(const webhook_url[], const message[], const bot_name[], const avatar_url[] = "")
```

Parameters:

| Parameter | Description |
|---|---|
| `webhook_url` | Discord webhook URL |
| `message` | Plain text message content |
| `bot_name` | Display name shown as the message sender |
| `avatar_url` | Optional URL to override the bot's avatar for this message |

Example:

```pawn
discord_send_simple(webhook_url, "Map changed to de_dust2.", "Server Bot");
discord_send_simple(webhook_url, "Server restarting.", "Server Bot", "https://example.com/bot.png");
```

---

## ☰ Constants

### Embed colors

```pawn
#define DISCORD_COLOR_DEFAULT   0x3498DB    // blue
#define DISCORD_COLOR_SUCCESS   0x2ECC71    // green
#define DISCORD_COLOR_WARNING   0xE67E22    // orange
#define DISCORD_COLOR_ERROR     0xE74C3C    // red
```

Pass any of these to the `color` parameter of `discord_send_embed()`, or supply your own raw integer such as `0xFFD700` for gold.

### Queue settings

```pawn
#define DISCORD_MAX_RETRIES         20
#define DISCORD_PROCESS_INTERVAL    1.1
#define DISCORD_CACHE_DIR           ".cache"
#define DISCORD_QUEUE_FILE          "discord_queue.json"
```

---

## ☰ Examples

The included `discord_example.sma` plugin demonstrates all API functions using in-game say commands against a configurable webhook.

| Command | Demonstrates | Description |
|---|---|---|
| `/ping` | `discord_send_simple` + `avatar_url` | Plain text ping with custom bot avatar |
| `/info` | `discord_send_embed` | Server info embed with footer |
| `/stats` | `discord_send_embed` + `fields` + `content` | Player stats with inline fields and text above embed |
| `/map` | `discord_send_embed` + `image_url` | Current map embed with large image below description |
| `/record` | `discord_send_embed` + `thumbnail_url` + `image_url` + `fields` | Example world-record card with banner image and metadata |

Compile and load `discord_example.sma`, set the `discord_example_webhook` cvar to your webhook URL, then use the commands above to test each message type.

If only one of `discord_example_avatar_url` or `discord_example_image_url` is configured, the example reuses it for both avatar and map image output.

---

## ☰ Technical Notes

### Queue persistence

Messages are serialized to JSON at `<amxx_datadir>/.cache/discord_queue.json` after every enqueue and dequeue operation. If the server crashes or the map changes mid-queue, messages are reloaded on the next `discord_init()` call and delivery resumes automatically.

### Rate limiting

When Discord responds with HTTP 429, the module reads the `retry_after` value from the response body and pauses the queue for that duration plus a 0.5-second buffer. The retry counter is stored in the queue entry. After `DISCORD_MAX_RETRIES` consecutive rate-limit failures, the message is dropped and an error is written to the AMXX logs.

### Fields serialization

The `EzJSON:fields` array passed to `discord_send_embed()` is serialized to a JSON string and stored in the queue entry. This means fields survive map changes along with the rest of the message. Always call `ezjson_free(fields)` after passing the array to `discord_send_embed()`.

---

## ☰ Dependencies

- `<easy_http>` for HTTP requests and `EzJSON` handling

## ☰ Author

[PWNED](https://github.com/5z3f)
