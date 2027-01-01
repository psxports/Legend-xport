#include "online_game.h"
#if USE_NET
    #include "online.h"
    #include "online_world.h"
    #include "stage_script.h"
    #include "campaign.h"
    #include "player.h"
    #include "controls.h"
    #include "display.h"
    #include "hud.h"
    #include <string.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <math.h>

enum
{
    WORLD_LIMIT = 1024 * 1024,
    QUEUE = 128
};

    #define GAME_TICK_LIMIT 0x10000000u
    #define GAME_LOAD 0xFFFFFFF9u
    #define GAME_ACK 0xFFFFFFFAu
    #define GAME_BEGIN 0xFFFFFFFFu
    #define GAME_PING 0xFFFFFFFEu
    #define GAME_PONG 0xFFFFFFFDu
    #define GAME_SIGNAL 0xFFFFFFFBu
    #define GAME_SYNC 0xFFFFFFFCu

typedef struct ONLINE_STEP
{
    uint32 buttons, check;
} ONLINE_STEP;

static struct
{
    NET_SESSION *session;
    const NET_SESSION_VIEW *view;
    uint32 match, epoch, remote, generation, slot, stage;
    uint32 tick, received, sent, input, head, count, last_input;
    uint32 ping, pong, latency, held, signal;
    uint64 network_period;
    uint32 wire_buttons, flush_tick;
    uint64 deadline, next_ping, notice_end, last_seen, signal_end;
    sint32 begun, running, selecting, host, ending, syncing, pause, leave, failed, pending;
    const char *notice;
    ONLINE_STEP steps[QUEUE];
    uint32 request, loading, snapshot, parked, action, characters, migration;
    uint16 commands[QUEUE];
    uint32 source[QUEUE], applied, acknowledged, submitted, sent_buttons;
} game;

static void online_game_notice(const char *text)
{
    game.notice = text;
    game.notice_end = xport_frame() + 4 * FIELD_RATE;
}

static void online_game_fail(const char *text)
{
    online_game_notice(text);
    game.failed = 1;
    online_status(WND_TITLE " - Offline - Sync lost");
}

static uint32 online_game_check(void)
{
    if (game.selecting)
        return game_frame.number;
    uint32 check = game_progress.stage * 65537u + game_progress.time_left;
    check = check * 31 + game_frame.number;
    for (uint32 i = 0; i < 2; ++i)
    {
        const PLAYER *p = &players[i];
        check = check * 31 + p->character + 256 * p->active;
        check = check * 31 + p->health + 256 * p->lives;
        check = check * 31 + p->action;
        check = check * 31 + p->pos.ux;
        check = check * 31 + p->pos.uy;
        check = check * 31 + p->pos.uz;
    }
    return check;
}

void online_game_reset(void)
{
    memset(&game, 0, sizeof(game));
}

static sint32 online_game_send(uint32 tick, uint32 buttons, uint32 check)
{
    return net_session_command_send(game.session, game.remote, game.match, tick, buttons, check) == NET_OK;
}

void online_game_receive(uint32 token, uint32 tick, uint32 input, uint32 check)
{
    if (!game.session || token != game.remote || !game.generation || game.generation != net_session_connection(game.session, token) || game.view->match != game.match || game.view->room.directory.epoch != game.epoch || game.failed)
        return;
    game.last_seen = xport_frame();
    if (tick == GAME_SIGNAL)
    {
        if (input >= 1 && input <= 4 && xport_frame() >= game.signal_end)
        {
            game.signal = input;
            game.signal_end = xport_frame() + 2 * FIELD_RATE;
        }
        return;
    }
    if (tick == GAME_PING)
    {
        game.pong = input;
        // a reliable heartbeat follows all earlier input edges on this link
        if (game.host && !game.syncing && !game.count && check <= 65535 && !(check & PADstart))
            game.input = check;
        return;
    }
    if (tick == GAME_PONG)
    {
        if (input == game.ping)
            game.latency = (uint32)(xport_timer_get() / 1000) - input;
        return;
    }
    if (tick == GAME_ACK)
    {
        if (!game.host && input <= game.submitted && input > game.acknowledged)
            game.acknowledged = input;
        return;
    }
    if (game.host)
    {
        if (tick == GAME_SYNC)
        {
            if (game.snapshot || game.request || (!game.syncing && (!input || input >= game.tick)))
                return;
            if (game.running && !game.selecting && (!game.migration || input != game.tick || check != online_game_check()))
            {
                game.syncing = game.request = 1;
                game.migration = 0;
                return;
            }
            if (input != game.tick)
                return;
            game.migration = 0;
            game.sent = game.tick;
            game.syncing = 0;
            game.pending = 1;
            return;
        }
        if (game.syncing)
            return;
        if (input > 65535 || (input & PADstart) || tick <= game.last_input || tick > game.tick + QUEUE)
            return;
        if (game.count == QUEUE)
        {
            online_game_fail("QUEUE FULL");
            return;
        }
        game.last_input = tick;
        uint32 tail = (game.head + game.count) % QUEUE;
        game.commands[tail] = (uint16)input;
        game.source[tail] = tick;
        ++game.count;
        return;
    }
    if (tick == GAME_LOAD)
    {
        if (!game.syncing || game.loading)
            return;
        uint32 snapshot = check;
        check = input >> 8;
        input &= 255;
        if (!snapshot || snapshot < game.tick || input >= 22 || input == 7 || (check & 255) >= 3 || (check >> 8) >= 3 || (game.running && (game_progress.stage != input || game.selecting)))
        {
            online_game_fail("INVALID STAGE");
            return;
        }
        game.snapshot = snapshot;
        game.characters = check;
        game.stage = input;
        game.loading = 1;
        game.begun = 1;
        game.syncing = 0;
        return;
    }
    if (tick == GAME_BEGIN)
    {
        if (input || check != game.tick)
        {
            online_game_fail("INVALID GAME");
            return;
        }
        game.begun = 1;
        game.syncing = 0;
        return;
    }
    // paired ticks inherit the last transmitted buttons and carry two full checks
    sint32 paired = tick & 1;
    tick >>= 1;
    if (tick <= game.received || game.syncing || game.loading)
        return;
    if (tick != game.received + 1 || tick + paired >= GAME_TICK_LIMIT || tick + paired - game.tick > QUEUE)
    {
        online_game_fail("SYNC FAILED");
        return;
    }
    if (paired)
    {
        game.steps[tick % QUEUE] = (ONLINE_STEP){game.wire_buttons, input};
        ++tick;
    }
    else
        game.wire_buttons = input;
    game.steps[tick % QUEUE] = (ONLINE_STEP){game.wire_buttons, check};
    game.received = tick;
}

static void online_game_link(void)
{
    const NET_SESSION_VIEW *v = game.view;
    uint32 remote = 0;
    sint32 owner = v->token == v->room.directory.host;
    for (uint32 i = 0; i < v->player_count; ++i)
    {
        const NET_SESSION_PLAYER *p = &v->players[i];
        if (p->token == v->token)
        {
            if (p->slot < 2)
                game.slot = p->slot;
        }
        else
            remote = p->token;
    }
    uint32 gen = remote ? net_session_connection(game.session, remote) : 0;
    if (game.epoch != v->room.directory.epoch || game.remote != remote || game.generation != gen)
    {
        if (game.running)
            online_game_notice(!remote ? (owner && !game.host ? "YOU ARE HOST" : "PARTNER LEFT") : "SYNCHRONIZING");
        game.migration = game.running && game.epoch != v->room.directory.epoch && remote && !game.parked;
        if (game.loading)
        {
            online_game_fail("WORLD LOST");
            return;
        }
        game.request = game.snapshot = 0;
        game.deadline = game.migration ? xport_frame() + 2 * FIELD_RATE : 0;
        game.epoch = v->room.directory.epoch;
        game.remote = remote;
        game.generation = gen;
        game.host = owner;
        game.syncing = 1;
        game.pending = 0;
        game.applied = game.acknowledged = game.submitted = game.sent_buttons = 0;
        game.head = game.count = game.input = game.last_input = 0;
        game.sent = game.received = game.flush_tick = game.tick;
        game.wire_buttons = 0;
        game.last_seen = xport_frame();
        game.next_ping = 0;
        if (owner && game.running)
            game.begun = 1;
    }
}

static void online_game_clear_inputs(void)
{
    game.head = game.count = game.last_input = game.input = 0;
    game.applied = game.acknowledged = game.submitted = game.sent_buttons = 0;
    game.held = game.signal = game.pause = game.ending = 0;
    game.sent = game.received = game.flush_tick = game.tick;
    game.wire_buttons = 0;
    memset(game.steps, 0, sizeof(game.steps));
    memset(game.commands, 0, sizeof(game.commands));
    memset(pads, 0, sizeof(pads));
    display_reset_clock();
}

void online_game_restore_slot(void)
{
    if (game.parked)
    {
        players[game.parked - 1].active = (uint8)game.parked;
        game.parked = 0;
    }
}

static void online_game_hide_slot(void)
{
    if (game.slot >= 2 || game.parked || !game.running || game.selecting || stage_events.special_active)
        return;
    PLAYER *p = &players[game.slot ^ 1];
    if (p->active && !p->eliminated)
    {
        game.parked = p->active;
        p->active = p->holding = p->buttons = p->interaction = p->attacking = 0;
    }
}

static sint32 online_game_transfer(void)
{
    if (!game.action || game.leave || game.failed)
        return 0;
    if (game.loading)
    {
        NET_SESSION_STATE state;
        if (game.host)
        {
            online_game_fail("WORLD LOST");
            return 0;
        }
        if (net_session_state_read(game.session, game.match, &state) != NET_OK || state.tick != game.snapshot || state.size <= 8)
            return 1;
        if (!online_world_load(state.data, state.size, state.tick))
        {
            online_game_fail("INVALID WORLD");
            return 0;
        }
        game.tick = state.tick;
        online_game_clear_inputs();
        game.snapshot = game.loading = game.parked = 0;
        net_session_state_applied(game.session, state.tick);
        online_game_notice("CONNECTED");
        return 1;
    }
    if (!game.host)
        return 0;
    if (game.migration && game.syncing && game.remote)
    {
        if (xport_frame() < game.deadline)
            return 1;
        game.migration = 0;
    }
    if (!game.remote || (game.syncing && !game.migration && !game.snapshot))
        online_game_hide_slot();
    if (game.snapshot)
    {
        if (net_session_checkpoint_ack(game.session, game.remote, game.match) == game.snapshot)
        {
            if (game.remote == game.view->room.directory.founder && net_session_handoff_wait(game.session, xport_frame()))
                return 1;
            game.snapshot = game.syncing = 0;
            online_game_notice("PARTNER BACK");
            return 0;
        }
        if (xport_frame() < game.deadline)
            return 1;
        game.snapshot = game.pending = 0;
        online_game_hide_slot();
        online_game_notice("SYNC TIMEOUT");
        return 0;
    }
    if (!game.request || !game.tick || stage_events.special_active || stage_events.exiting || game.view->finished || !(game.view->loaded & (1u << (game.slot ^ 1))) || !net_session_player_loaded(game.session, game.remote))
        return 0;
    if (game.generation != net_session_connection(game.session, game.remote) || !game.generation)
        return 0;
    uint8 *data = malloc(WORLD_LIMIT);
    online_game_restore_slot();
    uint32 size = data ? online_world_save(data, WORLD_LIMIT, game.tick) : 0;
    sint32 sent = size && net_session_command_checkpoint(game.session, game.remote, game.match, game.tick, data, size) == NET_OK;
    free(data);
    if (!sent)
    {
        online_game_hide_slot();
        return 0;
    }
    online_game_clear_inputs();
    game.snapshot = game.tick;
    game.request = 0;
    game.deadline = xport_frame() + 15 * FIELD_RATE;
    game.pending = 1;
    return 1;
}

static void online_game_service(void)
{
    const NET_SESSION_VIEW *v = game.view;
    if (!v->admitted || v->match != game.match || game.failed || game.leave || !v->prepared || v->finished)
        return;
    online_game_link();
    if (!game.remote)
        return;
    if (game.host)
    {
        if (!net_session_player_loaded(game.session, game.remote))
            return;
        for (uint32 i = 0; i < v->player_count; ++i)
        {
            const NET_SESSION_PLAYER *p = &v->players[i];
            if (p->token == game.remote && p->slot == NET_SESSION_CAPACITY)
            {
                if (!p->resume)
                    net_session_resume_decision(game.session, p->token, 1);
                net_session_assign_slot(game.session, p->token, game.slot ^ 1);
            }
        }
        if (game.applied && online_game_send(GAME_ACK, game.applied, 0))
            game.applied = 0;
        if (game.pending)
        {
            uint32 level = game_progress.stage | ((uint32)players[0].character << 8) | ((uint32)players[1].character << 16);
            if (game.snapshot ? !online_game_send(GAME_LOAD, level, game.snapshot) : !online_game_send(GAME_BEGIN, 0, game.tick))
                return;
            game.pending = 0;
        }
        // input edges flush the ordered prefix without moving the periodic deadline
        uint64 period = xport_timer_get() / 100000;
        if (!game.action || period != game.network_period)
        {
            game.network_period = period;
            game.flush_tick = game.tick;
        }
        for (uint32 n = 0; !game.syncing && game.sent < game.flush_tick && n < 64; ++n)
        {
            uint32 tick = game.sent + 1;
            const ONLINE_STEP *first = &game.steps[tick % QUEUE];
            const ONLINE_STEP *second = &game.steps[(tick + 1) % QUEUE];
            if (tick < game.flush_tick && first->buttons == game.wire_buttons && second->buttons == game.wire_buttons)
            {
                if (!online_game_send((tick << 1) | 1, first->check, second->check))
                    break;
                game.sent += 2;
            }
            else
            {
                if (!online_game_send(tick << 1, first->buttons, first->check))
                    break;
                game.wire_buttons = first->buttons;
                ++game.sent;
            }
        }
    }
    else if (game.syncing && xport_frame() >= game.next_ping)
    {
        if (online_game_send(GAME_SYNC, game.tick, game.tick ? online_game_check() : 0))
            game.next_ping = xport_frame() + FIELD_RATE;
        return;
    }
    if (game.pong && online_game_send(GAME_PONG, game.pong, 0))
        game.pong = 0;
    if (!game.syncing && xport_frame() >= game.next_ping)
    {
        game.ping = (uint32)(xport_timer_get() / 1000);
        if (online_game_send(GAME_PING, game.ping, game.sent_buttons))
            game.next_ping = xport_frame() + 2 * FIELD_RATE;
    }
}

void online_game_poll(void)
{
    if (!game.session || !game.running || game.leave || game.failed)
        return;
    net_session_poll(game.session);
    online_game_service();
}

sint32 online_game_prepare(NET_SESSION *session)
{
    const NET_SESSION_VIEW *v = net_session_view(session);
    if (!game.session)
    {
        game.session = session;
        game.view = v;
        game.match = v->match;
        game.slot = NET_SESSION_CAPACITY;
        game.stage = v->room.settings.stage;
        online_game_link();
    }
    if (net_session_loaded(session, v->match) != NET_OK || !v->prepared)
        return 0;
    online_game_link();
    if (game.host)
        game.begun = 1;
    online_game_service();
    return game.begun && game.slot < 2 && !game.syncing;
}

uint32 online_game_slot(void)
{
    return game.running ? game.slot : NET_SESSION_CAPACITY;
}

void online_game_select(void)
{
    if (game.loading)
    {
        game.running = 1;
        for (uint32 i = 0; i < 2; ++i)
        {
            players[i].active = (uint8)(i + 1);
            players[i].character = (uint8)(game.characters >> (8 * i));
            players[i].weapon = 0;
        }
        return;
    }
    game.running = game.selecting = 1;
    pads[0].buttons = pads[1].buttons = 0;
}

void online_begin_campaign(void)
{
    if (!game.session)
        return;
    game.selecting = 0;
    game.held = 0;
    online_status(game.host ? WND_TITLE " - Host - Campaign" : WND_TITLE " - Guest - Campaign");
    game_progress.stage = (uint16)game.stage;
    game_frame.number = 0;
}

sint32 online_game_loading(void)
{
    return game.loading;
}

void online_game_action(sint32 active)
{
    game.action = active;
    if (!active && game.running)
        online_game_service();
}

static uint16 online_game_input(uint16 buttons)
{
    uint16 pressed = buttons & ~game.held;
    game.held = buttons;
    if (game.selecting)
        return buttons & (PADLleft | PADLright | PADRdown | PADRup);
    if (pressed & PADstart)
    {
        game.pause = !game.pause;
        game.ending = 0;
    }
    if ((buttons & PADL2) && !game.pause)
    {
        uint32 signal = pressed & PADLup ? 1 : pressed & PADLright ? 2 : pressed & PADLdown ? 3 : pressed & PADLleft ? 4 : 0;
        if (signal && game.remote && online_game_send(GAME_SIGNAL, signal, 0))
        {
            game.signal = signal;
            game.signal_end = xport_frame() + 2 * FIELD_RATE;
        }
        return 0;
    }
    if (game.pause)
    {
        if (game.host && (pressed & PADRleft))
            game.ending = !game.ending;
        if (pressed & PADRdown)
        {
            game.pause = 0;
            if (game.ending && game.host)
            {
                game.ending = 0;
                return PADstart;
            }
        }
        if (pressed & PADRup)
        {
            game.leave = 1;
            net_session_leave(game.session);
            net_session_poll(game.session);
        }
        return 0;
    }
    return buttons & ~PADstart;
}

void online_exchange(void)
{
    if (!game.running)
        return;
    if (game.loading && !game.action)
    {
        pads[0].buttons = pads[1].buttons = 0;
        return;
    }
    uint16 local = game.loading ? 0 : online_game_input(pads[0].buttons);
    uint64 end = xport_frame() + 105 * FIELD_RATE;
    uint32 next = game.tick + 1;
    while (!game.failed && !game.leave)
    {
        online_game_poll();
        if (!game.view->admitted)
        {
            online_game_fail("ROOM CLOSED");
            break;
        }
        if (online_game_transfer())
        {
            next = game.tick + 1;
            local = 0;
            if (xport_frame() >= end || (game.loading && (xport_input_read(0) & PADRup)))
            {
                online_game_fail("SYNC CANCELLED");
                break;
            }
            xport_poll();
            online_wait();
            continue;
        }
        if (!game.host && !game.syncing && !game.failed && !game.loading)
        {
            // preserve every edge, including release, while the host repeats held buttons
            if (local != game.sent_buttons)
            {
                if (!online_game_send(next, local, 0))
                {
                    if (xport_frame() >= end)
                        online_game_fail("CONNECTION LOST");
                    xport_poll();
                    online_wait();
                    continue;
                }
                game.submitted = next;
                game.sent_buttons = local;
            }
            game.commands[next % QUEUE] = local;
        }
        if (game.host || game.received >= next)
            break;
        if (xport_frame() > game.last_seen + 3 * FIELD_RATE)
        {
            online_status(WND_TITLE " - Reconnecting - Triangle to leave");
            if (xport_input_read(0) & PADRup)
            {
                game.leave = 1;
                break;
            }
            if (!game.syncing)
            {
                game.syncing = 1;
                game.next_ping = 0;
            }
        }
        if (xport_frame() >= end)
        {
            online_game_fail("CONNECTION LOST");
            break;
        }
        xport_poll();
        online_wait();
    }
    if (game.host && !game.failed && !game.leave)
    {
        if (next >= GAME_TICK_LIMIT || (!game.syncing && game.tick - game.sent >= QUEUE))
            online_game_fail("QUEUE FULL");
        else
        {
            if (game.count)
            {
                game.input = game.commands[game.head];
                game.applied = game.source[game.head];
                game.head = (game.head + 1) % QUEUE;
                --game.count;
            }
            else if (!game.remote || game.syncing || xport_frame() > game.last_seen + 4 * FIELD_RATE)
                game.input = 0;
            if (game.selecting && !game.remote)
                local = PADRup;
            uint32 pair = game.slot ? ((uint32)local << 16) | game.input : local | (game.input << 16);
            if (pair != game.wire_buttons || game.applied)
                game.flush_tick = next;
            game.steps[next % QUEUE] = (ONLINE_STEP){pair, online_game_check()};
        }
    }
    if (!game.leave && !game.failed && game.steps[next % QUEUE].check != online_game_check())
        online_game_fail("OUT OF SYNC");
    if (game.leave || game.failed)
    {
        game_progress.exit_reason = 1;
        pads[0].buttons = pads[1].buttons = 0;
        return;
    }
    // the next command verifies the completed tick, before its own input is applied
    if (!game.host && game.action && game.tick && !game.syncing && !game.loading && game.slot < 2)
        net_session_command_confirmed(game.session, game.match, game.tick);
    game.tick = next;
    uint32 buttons = game.steps[next % QUEUE].buttons;
    // start is reserved for a confirmed end request from the host
    if (buttons & (PADstart | ((uint32)PADstart << 16)))
    {
        game_progress.exit_reason = 1;
        buttons = 0;
    }
    pads[0].buttons = (uint16)buttons;
    pads[1].buttons = (uint16)(buttons >> 16);
    pads[0].type = pads[1].type = 65;
    online_game_service();
}

// extrapolate only the local walking pose, never the collision or simulation state
void online_game_predict(const MESH *mesh, float *position)
{
    if (!game.running || game.host || game.syncing || game.pause || game.leave || game.failed || !game.acknowledged || game.slot >= 2 || game.loading)
        return;
    const PLAYER *p = &players[game.slot];
    if (!p->active || !p->skeleton || p->skeleton->root != mesh || p->action > 2 || !p->fall.landed || p->slide_speed)
        return;
    if (game.acknowledged >= game.submitted)
        return;
    uint32 pending = game.tick - game.submitted + 1;
    if (pending > 3)
        pending = 3;
    float angle = (p->heading & 4095) * (6.28318530718f / 4096.0f);
    float right = sinf(angle), forward = cosf(angle);
    for (uint32 i = 0; i < pending; ++i)
    {
        uint16 keys = game.commands[(game.tick - i) % QUEUE];
        sint32 x = !!(keys & PADLright) - !!(keys & PADLleft);
        sint32 z = !!(keys & PADLdown) - !!(keys & PADLup);
        float speed = x && z ? 42.0f : 60.0f;
        position[0] += (x * right + z * forward) * speed;
        position[2] += (x * forward - z * right) * speed;
    }
}

void online_game_hud(void)
{
    if (!game.running)
        return;
    char line[32];
    if (!game.failed)
    {
        if (game.pause)
            online_status(WND_TITLE " - Local menu");
        else if (game.host)
            online_status(game.remote ? WND_TITLE " - Host - Campaign" : WND_TITLE " - Host - Partner offline");
        else
            online_status(WND_TITLE " - Guest - Campaign");
    }
    if (game.pause)
    {
        hud_draw_text(72, 87, game.ending ? "CROSS END GAME" : "CROSS RESUME", 160, 160, 160, 1);
        hud_draw_text(72, 113, "TRIANGLE LEAVE", 160, 160, 160, 1);
        if (game.host)
            hud_draw_text(64, 139, game.ending ? "SQUARE CANCEL" : "SQUARE END GAME", 160, 160, 160, 1);
    }
    const char *text = NULL;
    static const char *signals[] = {"", "HELP", "GO", "WAIT", "THANKS"};
    if (game.signal && xport_frame() < game.signal_end)
        text = signals[game.signal];
    else if (game.notice && xport_frame() < game.notice_end)
        text = game.notice;
    else if (game.remote && !game.failed && (game.latency >= 150 || (game.held & PADL2)))
    {
        snprintf(line, sizeof(line), "%u MS", game.latency);
        text = line;
    }
    if (text)
        hud_draw_text(184 - (uint32)strlen(text) * 8, 192, text, 158, 144, 102, 1);
}

sint32 online_game_failed(void)
{
    return game.failed;
}

sint32 online_game_left(void)
{
    return game.leave || game.failed;
}

uint32 online_game_score(uint32 slot)
{
    uint32 result = 0;
    for (uint32 n = 0; n < 6; ++n)
    {
        result = result * 10 + (players[slot].score[n] - '0') % 10;
    }
    return result;
}

void online_game_stage(void)
{
    if (!game.running || !game.host || game.failed || game.leave || !game_progress.stage || game_progress.stage >= 24)
        return;
    char stage[12];
    snprintf(stage, sizeof(stage), "%u", game_progress.stage);
    if (!online_save_stage(stage))
        online_game_notice("SAVE FAILED");
}

void online_game_finish(void)
{
    if (!game.running || game.leave || game.failed)
        return;
    if (game.host)
    {
        NET_SESSION_STANDINGS s = {0};
        uint32 tokens[NET_SESSION_CAPACITY] = {0};
        for (uint32 i = 0; i < game.view->player_count; ++i)
        {
            const NET_SESSION_PLAYER *p = &game.view->players[i];
            if (p->slot < 2)
                tokens[p->slot] = p->token;
        }
        memset(s.choices, 255, sizeof(s.choices));
        for (uint32 i = 0; i < 2; ++i)
        {
            s.scores[i] = game.selecting ? 0 : (sint32)online_game_score(i);
            s.choices[i] = game.selecting ? i : players[i].character;
            strcpy(s.names[i], i ? "P2" : "P1");
        }
        s.winner = s.scores[1] > s.scores[0];
        // the campaign has released all stage objects, only the results remain
        if (net_session_state_publish(game.session, game.match, game.tick, (const uint8 *)&s, sizeof(s)) == NET_OK)
            net_session_finish(game.session, game.match, game.tick, tokens, &s);
    }
}
#endif
