#include "online.h"

#if USE_NET
    #include "online_game.h"
    #include "controls.h"
    #include "campaign.h"
    #include "player.h"
    #include "startup.h"
    #include "net.h"
    #include <stdio.h>
    #include <string.h>
    #include <ctype.h>
    #if AP_WEB
        #include <emscripten.h>
        #include <strings.h>
        #define _stricmp strcasecmp
        #define SecureZeroMemory(ptr, size) memset(ptr, 0, size)
    #else
        #include <windows.h>
        #include <wincred.h>
        #pragma comment(lib, "advapi32.lib")
    #endif

    #define LEGEND_DIRECTORY "https://xport-net.xproger.workers.dev"

enum
{
    MAIN,
    CREATE,
    BROWSER,
    LOBBY,
    RESULTS
};

enum
{
    NONE,
    NAME,
    PASSWORD,
    JOIN_PASSWORD,
    CHAT,
    FIND_ROOM
};

static const NET_SESSION_CONFIG config = {"legend", "LGRM", "LGPK", "LGLN", 8, 24, 3, 0x4C474E33, 37841, xport_frame, 0, 1, NET_SESSION_SPARSE};
static const char *levels[] = {"EASY", "MEDIUM", "HARD"};
static const char *heroes[] = {"AXEL", "TARA", "KARO"};

enum
{
    LOCAL,
    DIRECTORY,
    SOURCE_COUNT
};

typedef struct ONLINE_LISTING
{
    NET_SESSION *source;
    const NET_SESSION_ROOM *room;
} ONLINE_LISTING;

static struct
{
    NET_SESSION *sources[SOURCE_COUNT], *session;
    const NET_SESSION_VIEW *view;
    const char *title, *message;
    uint64 until, refresh, create_deadline;
    sint32 active, playing, ready, lobby_host, finding, pending, editing, returning;
    uint32 checkpoint;
    uint32 page, item, field, letter, action, limit;
    uint16 opening;
    sint32 capturing;
    char name[33], password[33], draft[33], room[37], endpoint[256], search[21], selected[37];
    NET_SESSION_SETTINGS settings;
    GAME_OPTIONS options;
    HIGH_SCORE scores[10];
} ui;

static uint16 held;
static void online_title(const char *title);
static void online_notice(const char *text);

typedef struct ONLINE_IDENTITY
{
    char endpoint[256], room[37];
    uint32 token;
} ONLINE_IDENTITY;

static ONLINE_IDENTITY identity;
    #if AP_WEB
// clang-format off
EM_JS(int, online_stage_read, (void), {
    try { return Number(localStorage.getItem('legend.stage')) | 0; }
    catch (e) { return 0; }
});

EM_JS(int, online_stage_write, (const char *stage), {
    try {
        localStorage.setItem('legend.stage', UTF8ToString(stage));
        return 1;
    } catch (e) { return 0; }
});

EM_JS(void, online_status_write, (const char *title), {
    document.documentElement.dataset.legendStatus = UTF8ToString(title);
});

EM_JS(void, online_identity_read, (char *room, uint32 *token), {
    try {
        const saved = JSON.parse(sessionStorage.getItem('legend.resume'));
        if (saved && /^[a-f0-9-]{36}$/.test(saved.room) && Number.isInteger(saved.token)) {
            stringToUTF8(saved.room, room, 37);
            HEAPU32[token >> 2] = saved.token;
        }
    } catch (e) {}
});

EM_JS(int, online_identity_write, (const char *room, uint32 token), {
    try {
        sessionStorage.setItem('legend.resume', JSON.stringify({room: UTF8ToString(room), token: token >>> 0}));
        return 1;
    } catch (e) { return 0; }
});
// clang-format on

static void online_identity_open(void)
{
    if (!identity.token)
    {
        strcpy(identity.endpoint, LEGEND_DIRECTORY);
        online_identity_read(identity.room, &identity.token);
    }
}
    #else
static char identity_name[64];

static void online_identity_open(void)
{
    // keep the instance number reserved until process exit, including while in local play
    static HANDLE instance;
    if (instance)
        return;
    for (uint32 i = 0; i < 8; ++i)
    {
        char name[64];
        snprintf(name, sizeof(name), "Local\\Xport.Legend.Online.%u", i);
        HANDLE handle = CreateMutexA(NULL, FALSE, name);
        if (!handle)
            return;
        if (GetLastError() == ERROR_ALREADY_EXISTS)
        {
            CloseHandle(handle);
            continue;
        }
        instance = handle;
        snprintf(identity_name, sizeof(identity_name), "Xport/Legend/Resume/%u", i);
        PCREDENTIALA saved;
        if (CredReadA(identity_name, CRED_TYPE_GENERIC, 0, &saved))
        {
            if (saved->CredentialBlobSize == sizeof(identity))
                memcpy(&identity, saved->CredentialBlob, sizeof(identity));
            CredFree(saved);
        }
        return;
    }
}

    #endif

void online_wait(void)
{
    #if AP_WEB
    emscripten_sleep(1);
    #else
    Sleep(1);
    #endif
}

sint32 online_save_stage(const char *stage)
{
    #if AP_WEB
    return online_stage_write(stage);
    #else
    return WritePrivateProfileStringA("Campaign", "NextLevel", stage, ".\\LegendOnline.ini");
    #endif
}

static void online_upper(char *line)
{
    for (; *line; ++line)
    {
        *line = (char)toupper((unsigned char)*line);
    }
}

static const char *online_endpoint(NET_SESSION *source)
{
    return source == ui.sources[LOCAL] ? "lan" : ui.endpoint;
}

static uint32 online_resume(NET_SESSION *source, const char *room)
{
    if (strncmp(identity.endpoint, online_endpoint(source), sizeof(identity.endpoint)) || strncmp(identity.room, room, sizeof(identity.room)))
        return 0;
    return identity.token;
}

static void online_identity_save(void)
{
    const char *room = ui.view->room.directory.id;
    if (online_resume(ui.session, room) == ui.view->token)
        return;
    memset(&identity, 0, sizeof(identity));
    strcpy(identity.endpoint, online_endpoint(ui.session));
    strcpy(identity.room, room);
    identity.token = ui.view->token;
    #if AP_WEB
    if (!online_identity_write(identity.room, identity.token))
        online_notice("REJOIN THIS SESSION ONLY");
    #else
    if (identity_name[0])
    {
        CREDENTIALA saved = {0};
        saved.Type = CRED_TYPE_GENERIC;
        saved.TargetName = identity_name;
        saved.Persist = CRED_PERSIST_LOCAL_MACHINE;
        saved.CredentialBlob = (LPBYTE)&identity;
        saved.CredentialBlobSize = sizeof(identity);
        if (!CredWriteA(&saved, 0))
            online_notice("REJOIN THIS SESSION ONLY");
    }
    #endif
}

void online_status(const char *title)
{
    if (ui.active && ui.title != title)
        online_title(title);
}

static void online_title(const char *title)
{
    #if AP_WEB
    if (ui.title != title)
        online_status_write(title);
    ui.title = title;
    #else
    HWND window = WindowFromDC(wglGetCurrentDC());
    ui.title = title;
    if (window)
        SetWindowTextA(window, title);
    #endif
}

static void online_notice(const char *text)
{
    ui.message = text;
    ui.until = xport_frame() + 3 * FIELD_RATE;
}

static void online_capture_end(void)
{
    if (ui.capturing)
    {
        ui.capturing = 0;
        xport_text_receiver(NULL);
        xport_text_capture(0);
    }
    ui.field = 0;
    SecureZeroMemory(ui.draft, sizeof(ui.draft));
}

static void online_use_session(NET_SESSION *session)
{
    ui.session = session;
    ui.view = net_session_view(session);
    net_session_command_receiver(session, online_game_receive);
}

static void online_close_sources(NET_SESSION *keep)
{
    for (uint32 i = 0; i < SOURCE_COUNT; ++i)
    {
        if (ui.sources[i] && ui.sources[i] != keep)
        {
            net_session_close(ui.sources[i]);
            ui.sources[i] = NULL;
        }
    }
}

static void online_disconnect(void)
{
    if (ui.session)
    {
        net_session_leave(ui.session);
        uint64 deadline = xport_timer_get() + 1200000;
        do
        {
            net_session_poll(ui.session);
            if (!ui.view->busy)
                break;
            online_wait();
        } while (xport_timer_get() < deadline);
        online_close_sources(NULL);
        ui.session = NULL;
        ui.view = NULL;
    }
    online_game_reset();
    SecureZeroMemory(ui.password, sizeof(ui.password));
    ui.selected[0] = 0;
    ui.create_deadline = 0;
    ui.pending = ui.finding = ui.editing = ui.ready = ui.returning = 0;
    ui.lobby_host = 0;
}

static void online_restore(void)
{
    if (ui.playing)
    {
        game_options = ui.options;
        memcpy(high_scores, ui.scores, sizeof(high_scores));
        ui.playing = 0;
    }
}

void online_close(void)
{
    if (!ui.active)
        return;
    online_capture_end();
    online_disconnect();
    online_restore();
    online_title(WND_TITLE);
    #if !AP_WEB
    xport_set_quit_handoff(NULL);
    #endif
    SecureZeroMemory(&ui, sizeof(ui));
}

sint32 online_active(void)
{
    return ui.active;
}

sint32 online_playing(void)
{
    return ui.playing;
}

static void online_read_text(const XPORT_TEXT_FRAME *frame)
{
    if (!ui.field || ui.action)
        return;
    ui.action = frame->action;
    uint32 n = (uint32)strlen(ui.draft);
    for (uint32 i = 0; i <= XPORT_TEXT_LIMIT; ++i)
    {
        uint8 ch = (uint8)frame->text[i];
        uint32 erase = frame->erase[i];
        n = n > erase ? n - erase : 0;
        if (!ch)
            break;
        if (n < ui.limit)
            ui.draft[n++] = (char)(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    }
    ui.draft[n] = 0;
}

void online_after_scanout(void)
{
    if (ui.active && ui.title)
        online_title(ui.title);
}

static void online_page(uint32 page)
{
    ui.page = page;
    ui.item = 0;
    ui.until = 0;
    if (page == MAIN)
        online_title(WND_TITLE " - Multiplayer");
    else if (page == CREATE)
        online_title(WND_TITLE " - Room settings");
    else if (page == BROWSER)
        online_title(WND_TITLE " - Games");
    else if (page == RESULTS)
        online_title(WND_TITLE " - Results");
}

static void online_open(uint32 page)
{
    online_disconnect();
    #if !AP_WEB
    ui.sources[LOCAL] = net_session_open(&config, "lan");
    #endif
    if (ui.endpoint[0] && _stricmp(ui.endpoint, "lan"))
        ui.sources[DIRECTORY] = net_session_open(&config, ui.endpoint);
    if (!ui.sources[DIRECTORY] && !ui.sources[LOCAL])
    {
        online_notice("NETWORK UNAVAILABLE");
        return;
    }
    online_use_session(ui.sources[DIRECTORY] ? ui.sources[DIRECTORY] : ui.sources[LOCAL]);
    ui.refresh = xport_frame() + FIELD_RATE * 2;
    online_page(page);
}

static void online_move(uint16 keys, uint32 count)
{
    if (!count)
        ui.item = 0;
    else if (ui.item >= count)
        ui.item = count - 1;
    else if ((keys & PADLdown) && ui.item + 1 < count)
        ++ui.item;
    else if ((keys & PADLup) && ui.item)
        --ui.item;
}

// menu bank 9 maps e through h to triangle, square, cross and circle
static void online_hint(ONLINE_LABEL label, const char *text)
{
    if (xport_frame() >= ui.until)
        label(216, text, ONLINE_HINT);
}

static void online_field(uint32 field)
{
    ui.field = field;
    if (field == JOIN_PASSWORD)
        online_title(WND_TITLE " - Password");
    if (field == CHAT)
        online_title(WND_TITLE " - Chat");
    ui.draft[0] = 0;
    ui.letter = ui.action = 0;
    ui.limit = field == FIND_ROOM || field == NAME ? 20 : 32;
    ui.opening = held & (PADRdown | PADRleft | PADRright);
}

static void online_join(const char *password)
{
    net_session_select(ui.session, 0, "P2", 0);
    if (net_session_join(ui.session, ui.room, password, online_resume(ui.session, ui.room)) == NET_OK)
    {
        ui.pending = 1;
        ui.finding = 0;
    }
    else
        online_notice("PLEASE REFRESH THE LIST");
}

static void online_choose(const ONLINE_LISTING *entry)
{
    const NET_SESSION_ROOM *room = entry->room;
    const NET_ROOM_INFO *info = &room->directory;
    if (!room->compatible || info->maximum != 2)
        online_notice("DIFFERENT VERSION");
    else if (info->players >= 2)
        online_notice("ROOM FULL");
    else if (info->playing && !info->join_in_progress && !online_resume(entry->source, info->id))
        online_notice("GAME IN PROGRESS");
    else
    {
        online_use_session(entry->source);
        memcpy(ui.room, info->id, sizeof(ui.room));
        if (info->protected_room)
            online_field(JOIN_PASSWORD);
        else
            online_join("");
    }
}

static void online_refresh(void)
{
    for (uint32 i = 0; i < SOURCE_COUNT; ++i)
    {
        if (ui.sources[i])
            net_session_refresh(ui.sources[i]);
    }
    ui.refresh = xport_frame() + 3 * FIELD_RATE;
}

static void online_edit(uint16 keys, ONLINE_LABEL label)
{
    static const char *titles[] = {"", "ROOM NAME", "NEW PASSWORD", "ENTER PASSWORD", "CHAT", "FIND ROOM"};
    static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
    uint32 n = (uint32)strlen(ui.draft);
    if (keys & PADLleft)
        ui.letter = ui.letter ? ui.letter - 1 : sizeof(letters) - 2;
    if (keys & PADLright)
        ui.letter = (ui.letter + 1) % (sizeof(letters) - 1);
    if ((keys & PADRdown) && n < ui.limit)
        ui.draft[n++] = letters[ui.letter];
    if ((keys & PADRleft) && n)
        --n;
    ui.draft[n] = 0;
    char line[48];
    memcpy(line, ui.draft, n + 1);
    if (ui.field == PASSWORD || ui.field == JOIN_PASSWORD)
        memset(line, '-', n);
    if (n < ui.limit && (xport_frame() & 16))
        strcpy(line + n, "-");
    label(13, titles[ui.field], ONLINE_HEADING);
    label(76, line, ONLINE_MESSAGE);
    if (letters[ui.letter] == ' ')
        strcpy(line, "d  SPACE  b");
    else
        snprintf(line, sizeof(line), "d  %c  b", letters[ui.letter]);
    label(112, line, ONLINE_SELECTED);
    if (ui.field == PASSWORD)
        label(151, "LEAVE BLANK FOR PUBLIC PLAY", ONLINE_HINT);
    label(184, ui.field == CHAT ? "START  SEND" : "START  OK", ONLINE_VALUE);
    label(216, "f ERASE    e CANCEL", ONLINE_HINT);
    if (!ui.action && !(keys & (PADstart | PADRup)))
        return;
    if (ui.action != XPORT_TEXT_CANCEL && !(keys & PADRup))
    {
        if (ui.field == NAME && strspn(ui.draft, " ") < n)
            memcpy(ui.name, ui.draft, n + 1);
        else if (ui.field == PASSWORD)
        {
            memcpy(ui.password, ui.draft, n + 1);
            ui.editing = 1;
        }
        else if (ui.field == JOIN_PASSWORD)
            online_join(ui.draft);
        else if (ui.field == CHAT && n && net_session_chat(ui.session, ui.draft) != NET_OK)
            online_notice("CHAT BUSY");
        else if (ui.field == FIND_ROOM)
        {
            memcpy(ui.search, ui.draft, n + 1);
            ui.finding = n != 0;
            online_refresh();
        }
    }
    if (ui.field == JOIN_PASSWORD)
        online_title(WND_TITLE " - Games");
    if (ui.field == CHAT)
        online_title(ui.view->token == ui.view->room.directory.host ? WND_TITLE " - Lobby Host" : WND_TITLE " - Lobby Guest");
    online_capture_end();
}

static sint32 online_host(NET_SESSION *source)
{
    online_use_session(source);
    net_session_select(source, 0, "P1", 0);
    if (net_session_create(source, ui.name, ui.password, &ui.settings) != NET_OK)
        return 0;
    ui.pending = 1;
    ui.create_deadline = source == ui.sources[DIRECTORY] ? xport_frame() + 8 * FIELD_RATE : 0;
    return 1;
}

static void online_create(uint16 keys, ONLINE_LABEL label)
{
    char line[48];
    sint32 edit = ui.view->admitted;
    uint32 submit = ui.checkpoint ? 4 : 3;
    online_move(keys, submit + 1);
    label(13, edit ? "ROOM SETTINGS" : "CREATE GAME", ONLINE_HEADING);
    snprintf(line, sizeof(line), "NAME   %s", ui.name);
    label(64, line, ui.item == 0 ? ONLINE_SELECTED : ONLINE_OPTION);
    sint32 locked = edit && !ui.editing ? ui.view->room.directory.protected_room : ui.password[0] != 0;
    label(84, locked ? "PASSWORD   SET" : "PASSWORD   NONE", ui.item == 1 ? ONLINE_SELECTED : ONLINE_OPTION);
    if ((keys & (PADLleft | PADLright | PADRdown)) && ui.item == 2)
        ui.settings.score_limit = (ui.settings.score_limit + ((keys & PADLleft) ? 2 : 1)) % 3;
    snprintf(line, sizeof(line), ui.item == 2 ? "d  LEVEL %s  b" : "LEVEL %s", levels[ui.settings.score_limit % 3]);
    label(112, line, ui.item == 2 ? ONLINE_SELECTED : ONLINE_OPTION);
    if (ui.checkpoint)
    {
        if (ui.item == 3 && (keys & (PADLleft | PADLright | PADRdown)))
            ui.settings.stage = ui.settings.stage ? 0 : ui.checkpoint;
        snprintf(line, sizeof(line), ui.item == 3 ? "d  STAGE %u  b" : "STAGE %u", ui.settings.stage + 1);
        label(132, line, ui.item == 3 ? ONLINE_SELECTED : ONLINE_OPTION);
    }
    label(176, edit ? "APPLY" : "CREATE", ui.item == submit ? ONLINE_SELECTED : ONLINE_OPTION);
    online_hint(label, ui.item < 2 ? "g EDIT    e PREVIOUS" : "e PREVIOUS");
    if (keys & PADRdown)
    {
        if (ui.item == 0)
            online_field(NAME);
        if (ui.item == 1)
            online_field(PASSWORD);
    }
    if ((keys & PADstart) || ((keys & PADRdown) && ui.item == submit))
    {
        ui.settings.join_in_progress = 1;
        if (edit)
        {
            if (net_session_configure(ui.session, ui.name, ui.editing ? ui.password : NULL, &ui.settings) == NET_OK)
                ui.pending = 1;
            else
                online_notice("CANNOT UPDATE ROOM");
        }
        else
        {
            if (ui.sources[DIRECTORY] && online_host(ui.sources[DIRECTORY]))
                return;
            if (!ui.sources[LOCAL] || !online_host(ui.sources[LOCAL]))
                online_notice("CANNOT CREATE ROOM");
        }
    }
}

static uint32 online_list(ONLINE_LISTING *entries)
{
    uint32 count = 0;
    for (uint32 i = 0; i < SOURCE_COUNT; ++i)
    {
        NET_SESSION *source = ui.sources[i];
        if (!source)
            continue;
        const NET_SESSION_VIEW *v = net_session_view(source);
        for (uint32 j = 0; j < v->room_count; ++j)
        {
            const NET_SESSION_ROOM *room = &v->rooms[j];
            uint32 k = 0;
            while (k < count && strcmp(entries[k].room->directory.id, room->directory.id))
                ++k;
            if (k == count)
                entries[count++] = (ONLINE_LISTING){source, room};
        }
    }
    return count;
}

static void online_browser(uint16 keys, ONLINE_LABEL label)
{
    ONLINE_LISTING entries[SOURCE_COUNT * NET_SESSION_ROOMS];
    uint32 count = online_list(entries);
    char line[64];
    // preserve selection when one of the two discovery requests finishes
    for (uint32 i = 0; i < count; ++i)
    {
        if (!strcmp(entries[i].room->directory.id, ui.selected))
            ui.item = i;
    }
    online_move(keys, count);
    if (count)
        memcpy(ui.selected, entries[ui.item].room->directory.id, sizeof(ui.selected));
    label(13, "JOIN GAME", ONLINE_HEADING);
    label(48, "ROOM              ACCESS STAGE  PLAYERS", ONLINE_VALUE);
    if (!count)
        label(104, xport_frame() < ui.refresh ? "SEARCHING" : "NO GAMES FOUND", ONLINE_OPTION);
    for (uint32 i = 0; i < count; ++i)
    {
        const NET_SESSION_ROOM *room = entries[i].room;
        const NET_ROOM_INFO *d = &room->directory;
        if (ui.finding && !_stricmp(d->name, ui.search))
        {
            ui.finding = 0;
            online_choose(&entries[i]);
            return;
        }
        if (i / 5 != ui.item / 5)
            continue;
        snprintf(line, sizeof(line), "%-16.16s  %-6s  %2u    %u OF 2 ", d->name, d->protected_room ? "LOCKED" : "OPEN", room->settings.stage + 1, d->players);
        online_upper(line);
        label(68 + 18 * (i % 5), line, i == ui.item ? ONLINE_SELECTED : ONLINE_OPTION);
    }
    if ((keys & PADRdown) && count)
        online_choose(&entries[ui.item]);
    else if (keys & PADRup)
        return;
    else if (keys & PADRright)
        online_field(FIND_ROOM);
    else if (keys & PADRleft)
    {
        online_refresh();
    }
    else if (ui.finding && xport_frame() >= ui.refresh)
    {
        ui.finding = 0;
        online_notice("NO MATCH FOUND");
    }
    if (count)
    {
        const NET_SESSION_ROOM *room = entries[ui.item].room;
        const NET_ROOM_INFO *d = &room->directory;
        const char *state = !room->compatible ? "INCOMPATIBLE" : d->players >= 2 ? "FULL" : !d->playing ? "LOBBY" : d->join_in_progress ? "PLAYING" : "CLOSED";
        snprintf(line, sizeof(line), "%.20s  -  %s", d->name, state);
        online_upper(line);
        label(164, line, ONLINE_VALUE);
        if (count > 5)
        {
            snprintf(line, sizeof(line), "PAGE %u OF %u", ui.item / 5 + 1, (count + 4) / 5);
            label(186, line, ONLINE_HINT);
        }
    }
    online_hint(label, count ? "g JOIN   f REFRESH   h FIND   e BACK" : "f REFRESH    h FIND    e BACK");
}

static const NET_SESSION_PLAYER *online_member(uint32 slot)
{
    for (uint32 i = 0; i < ui.view->player_count; ++i)
    {
        if (ui.view->players[i].slot == slot)
            return &ui.view->players[i];
    }
    return NULL;
}

static void online_select(sint32 ready)
{
    const NET_SESSION_PLAYER *one = online_member(0);
    if (net_session_select(ui.session, 0, one && one->token == ui.view->token ? "P1" : "P2", ready) == NET_OK)
        ui.ready = ready;
}

static sint32 online_lobby(uint16 keys, ONLINE_LABEL label)
{
    const NET_SESSION_VIEW *v = ui.view;
    const NET_ROOM_INFO *room = &v->room.directory;
    const NET_SESSION_PLAYER *one = online_member(0), *two = online_member(1);
    sint32 host = v->token == room->host;
    char line[64];
    if (room->playing && !ui.returning && !v->finished && v->match)
    {
        if (!ui.ready)
            online_select(1);
        online_status(WND_TITLE " - Synchronizing");
        if (!online_game_prepare(ui.session))
        {
            label(104, "SYNCHRONIZING", ONLINE_VALUE);
            online_hint(label, "e CANCEL");
            return 0;
        }
        ui.options = game_options;
        memcpy(ui.scores, high_scores, sizeof(ui.scores));
        game_options.difficulty = (uint16)(v->room.settings.score_limit % 3);
        game_options.arcade_camera = v->room.settings.minutes & 1;
        game_options.auto_lock = (v->room.settings.minutes >> 1) & 1;
        game_options.no_blood = (v->room.settings.minutes >> 2) & 1;
        controls_reset_high_scores();
        startup_seek_random(0);
        srandPSX(0);
        ui.playing = 1;
        ui.returning = 0;
        online_title(online_game_loading() ? WND_TITLE " - Loading world" : WND_TITLE " - Select fighters");
        return 1;
    }
    if (!ui.field && !room->playing)
        online_status(host ? WND_TITLE " - Lobby Host" : WND_TITLE " - Lobby Guest");
    if (ui.returning && room->playing)
    {
        if (v->finished)
            net_session_return(ui.session, v->match, v->finished);
        label(104, "WAITING FOR PARTNER", ONLINE_VALUE);
        online_hint(label, "e LEAVE");
        return 0;
    }
    const NET_SESSION_PLAYER *local = one && one->token == v->token ? one : two;
    if (local && local->token == v->token && !room->playing && (ui.returning || ui.lobby_host != host || (host && !ui.ready)))
    {
        ui.returning = 0;
        ui.lobby_host = host;
        online_select(host);
    }
    snprintf(line, sizeof(line), "%.20s", room->name);
    online_upper(line);
    label(13, line, ONLINE_HEADING);
    snprintf(line, sizeof(line), "STAGE %u  -  %s  -  %s", v->room.settings.stage + 1, levels[v->room.settings.score_limit % 3], room->protected_room ? "PRIVATE" : "PUBLIC");
    label(43, line, ONLINE_VALUE);
    for (uint32 i = 0; i < 2; ++i)
    {
        const NET_SESSION_PLAYER *p = i ? two : one;
        const char *role = !p ? "OPEN" : p->token == room->host ? "HOST" : "GUEST";
        const char *state = !p ? "WAITING" : p->token == room->host ? "" : p->ready ? "READY" : "NOT READY";
        sint32 self = p && p->token == v->token;
        snprintf(line, sizeof(line), "%c P%u   %-5s   %-9s", self ? 'b' : ' ', i + 1, role, state);
        label(63 + i * 17, line, self ? ONLINE_MESSAGE : ONLINE_OPTION);
    }
    for (uint32 i = 0; i < 5 && i < v->chat_count; ++i)
    {
        const NET_SESSION_CHAT *chat = &v->chat[v->chat_count - 1 - i];
        snprintf(line, sizeof(line), "P%u - %.32s", one && one->token == chat->author ? 1u : 2u, chat->text);
        online_upper(line);
        label(162 - i * 14, line, chat->author == v->token ? ONLINE_LOCAL : ONLINE_PARTNER);
    }
    if (keys & PADRleft)
        online_field(CHAT);
    else if ((keys & PADRright) && host && !v->starting && !room->playing)
    {
        ui.settings = v->room.settings;
        snprintf(ui.name, sizeof(ui.name), "%.20s", room->name);
        ui.editing = 0;
        online_page(CREATE);
    }
    else if (!host && (keys & PADRdown))
        online_select(!ui.ready);
    else if (host && (keys & PADstart))
    {
        const NET_SESSION_PLAYER *guest = local == one ? two : one;
        if (!one || !two || !guest->ready)
            online_notice("WAITING FOR GUEST");
        else if (!net_session_can_start(ui.session) || net_session_start(ui.session) != NET_OK)
            online_notice("CANNOT START YET");
    }
    label(187, host ? "START GAME" : ui.ready ? "g UNREADY" : "g READY", ONLINE_SELECTED);
    online_hint(label, host ? "f CHAT    h SETTINGS    e LEAVE" : "f CHAT    e LEAVE");
    return 0;
}

static void online_main(uint16 keys, ONLINE_LABEL label)
{
    online_move(keys, 2);
    label(13, "MULTIPLAYER", ONLINE_HEADING);
    label(90, "CREATE GAME", ui.item == 0 ? ONLINE_SELECTED : ONLINE_OPTION);
    label(126, "JOIN GAME", ui.item == 1 ? ONLINE_SELECTED : ONLINE_OPTION);
    online_hint(label, "e PREVIOUS");
    if (keys & (PADL1 | PADR1))
        ui.item = keys & PADL1 ? 0 : 1;
    if (keys & (PADL1 | PADR1 | PADRdown))
        online_open(ui.item ? BROWSER : CREATE);
}

static void online_admitted(void)
{
    online_close_sources(ui.session);
    ui.create_deadline = 0;
    ui.pending = 0;
    ui.editing = 0;
    SecureZeroMemory(ui.password, sizeof(ui.password));
    online_identity_save();
    online_page(LOBBY);
    online_title(ui.view->token == ui.view->room.directory.host ? WND_TITLE " - Lobby Host" : WND_TITLE " - Lobby Guest");
}

sint32 online_menu(uint16 keys, sint32 enter, ONLINE_LABEL label)
{
    uint16 pressed = keys & ~held;
    held = keys;
    if (!ui.active)
    {
        if (!enter && (!(pressed & (PADL1 | PADR1)) || (keys & PADselect)))
            return 0;
        ui.active = 1;
        online_identity_open();
    #if AP_WEB
        strcpy(ui.endpoint, LEGEND_DIRECTORY);
        ui.checkpoint = online_stage_read();
    #else
        xport_set_quit_handoff(online_close);
        GetPrivateProfileStringA("Network", "Directory", LEGEND_DIRECTORY, ui.endpoint, sizeof(ui.endpoint), ".\\Legend.ini");
        ui.checkpoint = GetPrivateProfileIntA("Campaign", "NextLevel", 0, ".\\LegendOnline.ini");
    #endif
        if (ui.checkpoint >= 24)
            ui.checkpoint = 0;
        strcpy(ui.name, "LEGEND");
        net_session_defaults(&ui.settings);
        ui.settings.maximum = 2;
        ui.settings.score_limit = game_options.difficulty;
        ui.settings.minutes = game_options.arcade_camera | (game_options.auto_lock << 1) | (game_options.no_blood << 2);
        online_page(MAIN);
        if (enter)
            pressed = 0;
    }
    if (ui.session)
    {
        for (uint32 i = 0; i < SOURCE_COUNT; ++i)
        {
            if (ui.sources[i])
                net_session_poll(ui.sources[i]);
        }
        if (ui.create_deadline && !ui.view->admitted && ui.sources[LOCAL] && (ui.view->error[0] || xport_frame() >= ui.create_deadline))
        {
            // abandon the pending directory admission before hosting locally
            net_session_leave(ui.session);
            net_session_poll(ui.session);
            online_close_sources(ui.sources[LOCAL]);
            ui.create_deadline = 0;
            ui.pending = 0;
            if (!online_host(ui.sources[LOCAL]))
                online_notice("CANNOT CREATE ROOM");
        }
        if (ui.pending && !ui.view->busy)
        {
            ui.pending = 0;
            if (ui.view->error[0] || !ui.view->admitted)
            {
                const char *error = ui.view->error;
                if (strstr(error, "password"))
                    online_title(WND_TITLE " - Games - Wrong password");
                online_notice(strstr(error, "password") ? "WRONG PASSWORD" : strstr(error, "full") ? "ROOM FULL" : strstr(error, "unavailable") ? "LAN PORT IN USE" : "ROOM UNAVAILABLE");
            }
            else
                online_admitted();
        }
        if ((ui.page == LOBBY || ui.page == RESULTS) && !ui.view->admitted)
        {
            online_capture_end();
            online_disconnect();
            online_page(MAIN);
            online_notice("ROOM CLOSED");
        }
    }
    if (ui.field && ui.page == LOBBY && ui.view->room.directory.playing)
        online_capture_end();
    if (ui.field)
    {
        // let the opening button go before accepting its keyboard characters
        if (!ui.capturing && !(keys & ui.opening))
        {
            ui.capturing = 1;
            xport_text_receiver(online_read_text);
            xport_text_capture(1);
        }
        online_edit(ui.capturing ? pressed : 0, label);
        return -1;
    }
    if (pressed & PADRup)
    {
        if (ui.page == MAIN)
        {
            online_close();
            return 0;
        }
        if (ui.page == CREATE && ui.view->admitted && !ui.pending)
            online_admitted();
        else
        {
            online_disconnect();
            online_page(MAIN);
        }
        return -1;
    }
    if (ui.pending)
    {
        label(104, "CONNECTING", ONLINE_VALUE);
        online_hint(label, "e CANCEL");
    }
    else if (ui.page == MAIN)
        online_main(pressed, label);
    else if (ui.page == CREATE)
        online_create(pressed, label);
    else if (ui.page == BROWSER)
        online_browser(pressed, label);
    else if (ui.page == RESULTS)
    {
        label(13, "RESULTS", ONLINE_HEADING);
        char line[42];
        for (uint32 i = 0; i < 2; ++i)
        {
            snprintf(line, sizeof(line), "P%u   %.4s   %u POINTS", i + 1, heroes[players[i].character % 3], online_game_score(i));
            label(82 + i * 26, line, ONLINE_VALUE);
        }
        label(168, "g RETURN TO LOBBY", ONLINE_SELECTED);
        online_hint(label, "e LEAVE");
        if (pressed & PADRdown)
        {
            if (ui.view->finished)
                net_session_return(ui.session, ui.view->match, ui.view->finished);
            ui.returning = 1;
            online_admitted();
        }
    }
    else if (online_lobby(pressed, label))
        return 1;
    if (xport_frame() < ui.until)
        label(216, ui.message, ONLINE_MESSAGE);
    return -1;
}

void online_cancel_selection(void)
{
    if (!ui.playing)
        return;
    online_game_finish();
    online_restore();
    if (online_game_left() || !ui.view->admitted)
    {
        online_disconnect();
        online_page(MAIN);
    }
    else
    {
        ui.returning = 1;
        online_admitted();
        online_game_reset();
    }
    held = 0xFFFF;
}

void online_end_campaign(void)
{
    if (!ui.playing)
        return;
    sint32 failed = online_game_failed();
    online_game_finish();
    online_restore();
    if (ui.view && ui.view->admitted && !online_game_left())
        online_page(RESULTS);
    else
    {
        online_disconnect();
        online_page(MAIN);
        online_notice(failed ? "CONNECTION LOST" : "LEFT GAME");
    }
    online_game_reset();
    held = 0xFFFF;
}
#endif
