#include "online_world.h"
#if USE_NET
    #include "audio.h"
    #include "camera.h"
    #include "campaign.h"
    #include "display.h"
    #include "ground.h"
    #include "hud.h"
    #include "lighting.h"
    #include "objects.h"
    #include "stage_script.h"
    #include "startup.h"
    #include <stdlib.h>
    #include <string.h>

// only scalar ranges cross the wire, all references resolve against local resources
typedef struct WORLD
{
    const uint8 *input;
    uint8 *output;
    uint32 size, offset;
    void *allocations[1024];
    uint32 allocated;
    MESH *meshes[2048], **links[6144];
    uint32 mesh_count, link_count;
    COLLIDER *colliders[256];
    uint32 collider_count;
    OBJECT *nodes[80];
    uint32 count;
    PLAYER actors[2];
    GAME_PROGRESS progress;
    STAGE_EVENTS events;
    ENEMY_QUEUE queue;
    SCENE_LIGHTING lights;
    GAME_FRAME frame;
    TARGETS targets;
    uint32 script;
    uint64 identity;
    uint8 random;
} WORLD;

    #define REQUIRE(test) \
        do \
        { \
            if (!(test)) \
                return 0; \
        } while (0)
    #define FIELD(value) REQUIRE(world_bytes(w, &(value), sizeof(value)))
    #define RANGE(first, last) REQUIRE(world_bytes(w, &(first), (uint32)((uint8 *)&(last) - (uint8 *)&(first)) + sizeof(last)))
    #define LINK(value) \
        do \
        { \
            REQUIRE(w->link_count < 6144); \
            w->links[w->link_count++] = &(value); \
        } while (0)

static sint32 world_bytes(WORLD *w, void *field, uint32 size)
{
    REQUIRE(size <= w->size - w->offset);
    if (w->input)
        memcpy(field, w->input + w->offset, size);
    else
        memcpy(w->output + w->offset, field, size);
    w->offset += size;
    return 1;
}

static void *world_allocate(WORLD *w, uint32 size)
{
    if (w->allocated >= 1024)
        return NULL;
    return w->allocations[w->allocated++] = calloc(1, size);
}

static sint32 world_mesh(WORLD *w, MESH *m, MODEL_RESOURCE *custom)
{
    REQUIRE(w->mesh_count < 2048);
    w->meshes[w->mesh_count++] = m;
    uint16 model = 0;
    if (m->model)
    {
        if (m->model == custom)
            model = 513;
        else
        {
            for (model = 1; model <= 512 && models_get_res(model - 1) != m->model; ++model)
            {
            }
            REQUIRE(model <= 512);
        }
    }
    FIELD(model);
    REQUIRE(model <= 512 || (model == 513 && custom));
    if (w->input)
        m->model = model == 513 ? custom : model ? models_get_res(model - 1) : NULL;
    RANGE(m->offset, m->proj);
    RANGE(m->hidden, m->visible);
    RANGE(m->centers, m->render_offset);
    LINK(m->next);
    LINK(m->parent);
    return 1;
}

static sint32 world_single(WORLD *w, MESH **mesh, MODEL_RESOURCE *custom)
{
    uint8 present = *mesh != NULL;
    FIELD(present);
    if (!present)
        return 1;
    if (w->input)
        *mesh = world_allocate(w, sizeof(MESH));
    REQUIRE(*mesh && !(*mesh)->skeleton);
    return world_mesh(w, *mesh, custom);
}

static sint32 world_actor(WORLD *w, SKELETON **owner, ANIMATION_STATE *a)
{
    uint8 present = *owner != NULL;
    FIELD(present);
    if (!present)
        return 1;
    RANGE(a->bank, a->clip);
    RANGE(a->x, a->hit_started);
    REQUIRE(a->bank < 32);
    ANIMATION_BANK *bank = models_get_anim_bank(a->bank);
    REQUIRE(a->clip < bank->count && bank->bone_count < 128);
    if (w->input)
    {
        SKELETON *s = *owner = world_allocate(w, sizeof(SKELETON));
        REQUIRE(s);
        s->references = 1;
        s->count = bank->bone_count + 1;
        s->root = world_allocate(w, s->count * sizeof(MESH));
        uint32 size = bank->max_keys * (6 * s->count + 2);
        s->track = world_allocate(w, sizeof(ANIMATION_TRACK) + size);
        REQUIRE(s->root && s->track && bank->clips[a->clip].output_bytes <= size);
        s->track->capacity = size;
        a->track = s->track;
        ANIMATION_STATE decode = *a;
        decode.trail = 0xFFFF;
        models_start_anim(&decode, a->clip);
        a->trail = 0xFFFF;
    }
    SKELETON *s = *owner;
    REQUIRE(s->count == bank->bone_count + 1);
    for (uint32 i = 0; i < s->count; ++i)
    {
        if (w->input)
            s->root[i].skeleton = s;
        REQUIRE(world_mesh(w, s->root + i, NULL));
    }
    return 1;
}

static sint32 world_body(WORLD *w, BODY **body)
{
    uint8 present = *body != NULL;
    FIELD(present);
    if (present)
    {
        if (w->input)
            *body = world_allocate(w, sizeof(BODY));
        REQUIRE(*body);
        FIELD(**body);
    }
    return 1;
}

static sint32 world_collider(WORLD *w, COLLIDER **ptr, sint32 source)
{
    uint16 id = 0;
    if (*ptr)
    {
        for (id = 1; id <= w->collider_count && w->colliders[id - 1] != *ptr; ++id)
        {
        }
    }
    FIELD(id);
    if (!id)
        return 1;
    if (id <= w->collider_count)
    {
        REQUIRE(source);
        if (w->input)
            *ptr = collision_retain_collider(w->colliders[id - 1]);
        return 1;
    }
    REQUIRE(id == w->collider_count + 1 && id <= 256);
    if (w->input)
        *ptr = world_allocate(w, sizeof(COLLIDER));
    COLLIDER *c = *ptr;
    REQUIRE(c);
    w->colliders[w->collider_count++] = c;
    FIELD(c->identity);
    if (w->input)
        c->references = 1;
    if (source)
        return 1;
    RANGE(c->center, c->count);
    FIELD(c->modes);
    FIELD(c->owner);
    RANGE(c->mask, c->damage);
    RANGE(c->heading, c->contact);
    REQUIRE(c->count <= 20);
    for (uint32 i = 0; i < c->count; ++i)
    {
        LINK(c->parts[i]);
    }
    return 1;
}

static sint32 world_player_ref(WORLD *w, PLAYER **ptr)
{
    uint8 idx = !*ptr ? 0 : *ptr == players ? 1 : 2;
    FIELD(idx);
    REQUIRE(idx <= 2);
    if (w->input && idx)
        *ptr = &players[idx - 1];
    return 1;
}

static sint32 world_enemy(WORLD *w, ENEMY *e)
{
    REQUIRE(world_actor(w, &e->skeleton, &e->anim) && e->skeleton);
    REQUIRE(world_body(w, &e->body) && e->body);
    REQUIRE(world_collider(w, &e->attack, 0) && e->attack);
    REQUIRE(world_collider(w, &e->defense, 0) && e->defense);
    REQUIRE(world_player_ref(w, &e->holder) && world_player_ref(w, &e->target));
    FIELD(e->dst);
    RANGE(e->motion, e->fall);
    RANGE(e->shadow, e->stump);
    REQUIRE(e->kind < 27 && (e->slot < 16 || e->slot == 1024));
    if (w->input)
        REQUIRE(enemy_bind_config(e));
    return 1;
}

static sint32 world_object(WORLD *w, OBJECT *o)
{
    FIELD(o->kind);
    switch (o->kind)
    {
        case 0:
        case 1:
        case 44:
        case 59:
            FIELD(o->particle);
            break;
        case 4:
            FIELD(o->quad);
            break;
        case 5:
        case 10:
            REQUIRE(world_single(w, &o->prop.mesh, NULL) && o->prop.mesh);
            REQUIRE(world_single(w, &o->prop.child, NULL));
            REQUIRE(world_body(w, &o->prop.body));
            REQUIRE(world_collider(w, &o->prop.attack, 0) && world_collider(w, &o->prop.defense, 0));
            REQUIRE(o->prop.body && o->prop.attack && o->prop.defense && (o->kind != 10 || o->prop.child));
            RANGE(o->prop.fall, o->prop.tick);
            REQUIRE(o->prop.state != 2 || o->prop.carrier < 2);
            break;
        case 6:
            REQUIRE(world_single(w, &o->pickup.mesh, NULL) && o->pickup.mesh);
            RANGE(o->pickup.fall, o->pickup.count);
            break;
        case 7:
            FIELD(o->indicator);
            REQUIRE(o->indicator.player < 2);
            break;
        case 8:
        case 55:
            RANGE(o->falling.pos, o->falling.floor);
            RANGE(o->falling.step, o->falling.dir);
            break;
        case 9:
        case 14:
        case 60:
        case 62:
            FIELD(o->region);
            break;
        case 11:
        case 15:
            FIELD(o->flame);
            break;
        case 12:
        case 26:
        case 32:
            FIELD(o->walker);
            break;
        case 13:
            REQUIRE(world_enemy(w, &o->enemy));
            break;
        case 16:
        case 28:
            FIELD(o->water);
            break;
        case 17:
            RANGE(o->drop_spr.pos, o->drop_spr.frame);
            break;
        case 18:
        case 34:
            FIELD(o->sound);
            break;
        case 19:
            FIELD(o->light_spr);
            break;
        case 20:
            FIELD(o->shard);
            break;
        case 21:
        case 23:
        case 29:
        case 41:
        case 57:
            REQUIRE(world_single(w, &o->drop.root, NULL) && o->drop.root);
            REQUIRE(world_single(w, &o->drop.mesh, NULL) && o->drop.mesh);
            REQUIRE(world_single(w, &o->drop.child, NULL));
            REQUIRE(world_collider(w, &o->drop.col, 0) && o->drop.col && (o->kind != 57 || o->drop.child));
            RANGE(o->drop.fall, o->drop.trail);
            if (w->input)
                o->drop.trail = 0xFFFF;
            break;
        case 22:
            REQUIRE(world_single(w, &o->debris.mesh, NULL) && o->debris.mesh);
            RANGE(o->debris.fall, o->debris.speed);
            break;
        case 24:
            REQUIRE(world_single(w, &o->floating.mesh, NULL) && o->floating.mesh);
            RANGE(o->floating.pos, o->floating.last);
            break;
        case 25:
            REQUIRE(world_body(w, &o->fixed_body.body) && o->fixed_body.body);
            FIELD(o->fixed_body.pos);
            break;
        case 27:
            FIELD(o->spark);
            break;
        case 30:
            FIELD(o->sequence);
            break;
        case 31:
            REQUIRE(world_single(w, &o->shot.mesh, NULL) && o->shot.mesh);
            REQUIRE(world_collider(w, &o->shot.col, 0) && o->shot.col);
            RANGE(o->shot.fall, o->shot.flags);
            break;
        case 33:
            FIELD(o->fragment);
            break;
        case 35:
            REQUIRE(world_actor(w, &o->model_slot.skeleton, &o->model_slot.anim) && o->model_slot.skeleton);
            RANGE(o->model_slot.requested, o->model_slot.offset);
            break;
        case 42:
            FIELD(o->glow);
            break;
        case 43:
        case 45:
        case 51:
            REQUIRE(world_single(w, &o->magic.mesh, &o->magic.model) && o->magic.mesh);
            RANGE(o->magic.model.radius, o->magic.model.col_radius);
            REQUIRE(o->magic.model.center_count <= 4);
            REQUIRE(world_collider(w, &o->magic.col, 0) && o->magic.col);
            RANGE(o->magic.target, o->magic.voice);
            break;
        case 46:
            FIELD(o->spr_trail);
            break;
        case 47:
            REQUIRE(world_single(w, &o->blast.first, NULL) && o->blast.first);
            REQUIRE(world_single(w, &o->blast.second, NULL) && o->blast.second);
            RANGE(o->blast.growth, o->blast.damage);
            FIELD(o->blast.owner);
            break;
        case 48:
        case 52:
        case 56:
        case 63:
            RANGE(o->arc.step, o->arc.end);
            FIELD(o->arc.owner);
            RANGE(o->arc.count, o->arc.voice);
            break;
        case 49:
        case 50:
            REQUIRE(world_single(w, &o->trap.mesh, NULL) && o->trap.mesh);
            REQUIRE(world_body(w, &o->trap.contact));
            REQUIRE(world_collider(w, &o->trap.col, 0) && o->trap.col && (o->kind != 49 || o->trap.contact));
            RANGE(o->trap.fall, o->trap.dir);
            break;
        case 53:
        case 58:
            FIELD(o->burst.pos);
            FIELD(o->burst.owner);
            RANGE(o->burst.yaw, o->burst.damage);
            break;
        case 54:
        case 61:
            FIELD(o->flare);
            break;
        default:
            return 0;
    }
    return 1;
}

static sint32 world_references(WORLD *w)
{
    for (uint32 i = 0; i < w->count; ++i)
    {
        OBJECT *o = w->nodes[i];
        REQUIRE(world_collider(w, &o->src, 1));
        LINK(o->origin);
        uint16 id = 0;
        for (uint32 j = 0; !w->input && j < w->count; ++j)
        {
            OBJECT *other = w->nodes[j];
            if ((o->kind == 13 && o->enemy.model_slot == &other->model_slot) || ((o->kind == 8 || o->kind == 55) && o->falling.counter == &other->region.timer) || (o->kind == 17 && o->drop_spr.counter == &other->water.drops) || (o->kind == 56 && o->arc.state == &other->enemy.state))
                id = (uint16)(j + 1);
        }
        FIELD(id);
        REQUIRE(id <= w->count);
        OBJECT *other = id ? w->nodes[id - 1] : NULL;
        switch (o->kind)
        {
            case 13:
                REQUIRE(!other || other->kind == 35);
                if (w->input && other)
                    o->enemy.model_slot = &other->model_slot;
                break;
            case 8:
            case 55:
                REQUIRE(other && (other->kind == 9 || other->kind == 14));
                if (w->input)
                    o->falling.counter = &other->region.timer;
                break;
            case 17:
                REQUIRE(other && other->kind == 16);
                if (w->input)
                    o->drop_spr.counter = &other->water.drops;
                break;
            case 56:
                REQUIRE(other && other->kind == 13);
                if (w->input)
                    o->arc.state = &other->enemy.state;
                break;
        }
    }
    for (uint32 i = 0; i < w->link_count; ++i)
    {
        MESH **ptr = w->links[i];
        uint16 id = 0;
        if (*ptr)
        {
            for (id = 1; id <= w->mesh_count && w->meshes[id - 1] != *ptr; ++id)
            {
            }
        }
        FIELD(id);
        REQUIRE(id <= w->mesh_count);
        if (w->input && id)
            *ptr = w->meshes[id - 1];
    }
    for (uint32 i = 0; i < w->count; ++i)
    {
        OBJECT *o = w->nodes[i];
        if (o->origin)
        {
            REQUIRE(o->origin->skeleton);
            if (w->input)
                models_retain_origin(o->origin);
        }
        if (o->kind == 48 || o->kind == 52 || o->kind == 56 || o->kind == 63)
            REQUIRE(o->origin);
    }
    if (w->input)
    {
        for (uint32 i = 0; i < w->mesh_count; ++i)
        {
            MESH *mesh = w->meshes[i];
            uint32 length = 0;
            for (MESH *m = mesh; m; m = m->next)
            {
                REQUIRE(++length <= w->mesh_count);
            }
            length = 0;
            for (MESH *m = mesh; m; m = m->parent)
            {
                REQUIRE(++length <= w->mesh_count);
            }
        }
    }
    for (uint32 i = 0; i < w->collider_count; ++i)
    {
        COLLIDER *c = w->colliders[i];
        for (uint32 j = 0; j < c->count; ++j)
        {
            REQUIRE(c->parts[j]);
        }
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        GRAB_TARGET *g = i < 2 ? &w->targets.front[i] : &w->targets.back[i - 2];
        FIELD(g->proximity);
        uint16 id = 0;
        for (uint32 j = 0; j < w->count; ++j)
        {
            if (w->nodes[j]->kind == 13 && &w->nodes[j]->enemy == g->enemy)
                id = (uint16)(j + 1);
        }
        FIELD(id);
        REQUIRE(id <= w->count && (!id || w->nodes[id - 1]->kind == 13));
        if (w->input && id)
            g->enemy = &w->nodes[id - 1]->enemy;
    }
    return 1;
}

static sint32 world_transfer(WORLD *w, uint32 *tick)
{
    uint32 version = 0x3147574C;
    FIELD(version);
    FIELD(*tick);
    REQUIRE(version == 0x3147574C && *tick && *tick < 0xFFFFFF00u);
    FIELD(w->progress);
    FIELD(w->events);
    FIELD(w->queue);
    FIELD(w->lights);
    FIELD(w->script);
    FIELD(w->identity);
    FIELD(w->random);
    RANGE(w->frame.splashes, w->frame.radar_height);
    FIELD(w->frame.number);
    RANGE(w->frame.fade_level, w->frame.fade_blend);
    RANGE(w->targets.objects, w->targets.heading);
    REQUIRE(w->progress.stage == game_progress.stage && !w->events.special_active && w->targets.count <= 8);
    for (uint32 i = 0; i < 2; ++i)
    {
        PLAYER *p = &w->actors[i];
        RANGE(p->pos, p->rot);
        RANGE(p->holding, p->vulnerable);
        REQUIRE(p->character == players[i].character && (!p->active || p->active == i + 1));
        REQUIRE(world_actor(w, &p->skeleton, &p->anim));
        REQUIRE(world_body(w, &p->body));
        REQUIRE(world_collider(w, &p->attack, 0) && world_collider(w, &p->defense, 0));
        REQUIRE(!p->active || (p->skeleton && p->anim.bank == p->character && p->body && p->attack && p->defense));
    }
    FIELD(w->count);
    REQUIRE(w->count <= 80);
    for (uint32 i = 0; i < w->count; ++i)
    {
        if (w->input)
        {
            w->nodes[i] = objects_staging() + i;
            memset(w->nodes[i], 0, sizeof(OBJECT));
        }
        REQUIRE(world_object(w, w->nodes[i]));
    }
    return world_references(w);
}

uint32 online_world_save(uint8 *data, uint32 size, uint32 tick)
{
    WORLD *w = calloc(1, sizeof(WORLD));
    REQUIRE(w);
    w->output = data;
    w->size = size;
    w->progress = game_progress;
    w->events = stage_events;
    w->queue = enemy_queue;
    w->lights = lighting;
    w->script = stage_script_position();
    w->identity = collision_identity();
    w->random = startup_random_position();
    w->frame = game_frame;
    w->targets = object_targets;
    memcpy(w->actors, players, sizeof(players));
    for (OBJECT *o = objects_first(); o; o = o->next)
    {
        w->nodes[w->count++] = o;
    }
    uint32 result = world_transfer(w, &tick) ? w->offset : 0;
    free(w);
    return result;
}

sint32 online_world_load(const uint8 *data, uint32 size, uint32 tick)
{
    WORLD *w = calloc(1, sizeof(WORLD));
    REQUIRE(w);
    w->input = data;
    w->size = size;
    uint32 next = 0;
    if (!world_transfer(w, &next) || next != tick || w->offset != size || !stage_script_seek(w->script))
    {
        for (uint32 i = 0; i < w->allocated; ++i)
        {
            free(w->allocations[i]);
        }
        free(w);
        return 0;
    }
    // swap the validated graph between frames, keeping the local display and camera
    objects_release();
    campaign_release_players();
    collision_reset_bodies();
    collision_reset_colliders();
    display_release_trails();
    display_initialize_trails();
    audio_reset_sound_queue();
    hud_reset_pickup_messages();
    objects_install(w->count);
    memcpy(players, w->actors, sizeof(players));
    game_progress = w->progress;
    stage_events = w->events;
    enemy_queue = w->queue;
    lighting = w->lights;
    collision_restore_identity(w->identity);
    startup_seek_random(w->random);
    game_frame.number = w->frame.number;
    game_frame.splashes = w->frame.splashes;
    memcpy(game_frame.flash, w->frame.flash, sizeof(game_frame.flash));
    game_frame.flash_step = w->frame.flash_step;
    game_frame.shake_offset = w->frame.shake_offset;
    game_frame.shake_speed = w->frame.shake_speed;
    game_frame.radar_height = w->frame.radar_height;
    game_frame.fade_level = w->frame.fade_level;
    game_frame.fade_step = w->frame.fade_step;
    game_frame.fade_blend = w->frame.fade_blend;
    object_targets = w->targets;
    game_camera.anchor = game_camera.saved_anchor = game_camera.subject = NULL;
    game_camera.special_origin = game_camera.special_target = NULL;
    camera_init_targets();
    track_players = snap_camera = 1;
    free(w);
    return 1;
}
#endif
