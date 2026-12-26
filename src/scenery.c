#include "scenery.h"
#include "hd.h"
#include "archive.h"
#include "billboards.h"
#include "camera.h"
#include "devices.h"
#include "display.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "mesh_render.h"
#include "models.h"
#include "objects.h"
#include "stage_script.h"
#include "startup.h"
#include "textures.h"

#include "xport.h"
#include <stdlib.h>
#include <string.h>

static uint32 scenery_get_waterfall_vertex(const GEOMETRY_VERTEX *corners, uint32 column, uint32 row, GEOMETRY_VERTEX *output);

typedef struct SCENERY
{
    GEOMETRY_VECTOR pos;
    uint32 center_x, center_z, radius;
    MODEL_SURFACE surface;
} SCENERY;

static struct
{
    uint16 tex_count, texs[32];
    uint32 count, min_x, max_x, min_z, max_z;
    uint32 cell_width, cell_depth, columns, rows, entry_count;
    SCENERY *objects;
    uint32 *grid;
    uint16 *entries;
    uint16 n_count;
    GEOMETRY_VERTEX *normals;
} scenery;

static void scenery_release_surface(MODEL_SURFACE *surface)
{
    free(surface->vertices);
    for (uint32 i = 0; i < 8; ++i)
    {
        free(surface->groups[i].faces);
    }
    memset(surface, 0, sizeof(*surface));
}

void scenery_release(void)
{
    FUNCTION_MARKER(0x8002B238, "SLES_007.30");
    for (uint32 i = 0; i < scenery.count; ++i)
    {
        scenery_release_surface(&scenery.objects[i].surface);
    }
    free(scenery.objects);
    free(scenery.grid);
    free(scenery.entries);
    free(scenery.normals);
    memset(&scenery, 0, sizeof(scenery));
}

uint32 scenery_register_texs(uint32 image)
{
    FUNCTION_MARKER(0x8002B2A0, "SLES_007.30");
    uint32 result = archive_select_res((uint16)image);
    if ((sint32)result < 0)
        return result;
    archive_read_res(&scenery.tex_count, 2);
    if (scenery.tex_count > 32)
        abort();
    if (scenery.tex_count)
        archive_read_res(scenery.texs, 2 * scenery.tex_count);
    for (uint32 i = 0; i < scenery.tex_count; ++i)
    {
        scenery.texs[i] = (uint16)textures_register_tex(scenery.texs[i], 0xFFFF);
    }
    archive_finish_res_read();
    return 0;
}

static void scenery_reverse_flat_triangle(MODEL_FACE *face)
{
    FUNCTION_MARKER(0x80018E88, "SLES_007.30");
    uint16 vertex = face->vertex[1];
    face->vertex[1] = face->vertex[2];
    face->vertex[2] = vertex;
}

static void scenery_reverse_flat_quad(MODEL_FACE *face)
{
    FUNCTION_MARKER(0x80018E9C, "SLES_007.30");
    uint16 vertex = face->vertex[1];
    face->vertex[1] = face->vertex[2];
    face->vertex[2] = vertex;
}

static void scenery_reverse_shaded_triangle(MODEL_FACE *face)
{
    FUNCTION_MARKER(0x80018EB0, "SLES_007.30");
    uint16 vertex = face->vertex[1];
    face->vertex[1] = face->vertex[2];
    face->vertex[2] = vertex;
    FACE_COLOR first = face->color[1];
    face->color[1].r = face->color[2].r;
    face->color[1].g = face->color[2].g;
    face->color[1].b = face->color[2].b;
    face->color[2].r = first.r;
    face->color[2].g = first.g;
    face->color[2].b = first.b;
}

static void scenery_reverse_shaded_quad(MODEL_FACE *face)
{
    FUNCTION_MARKER(0x80018EF4, "SLES_007.30");
    uint16 vertex = face->vertex[1];
    face->vertex[1] = face->vertex[2];
    face->vertex[2] = vertex;
    FACE_COLOR first = face->color[1];
    face->color[1].r = face->color[2].r;
    face->color[1].g = face->color[2].g;
    face->color[1].b = face->color[2].b;
    face->color[2].r = first.r;
    face->color[2].g = first.g;
    face->color[2].b = first.b;
}

static void scenery_reverse_textured_triangle(MODEL_FACE *face)
{
    FUNCTION_MARKER(0x80018F38, "SLES_007.30");
    uint16 vertex = face->vertex[1];
    face->vertex[1] = face->vertex[2];
    face->vertex[2] = vertex;
    uint16 uv = face->tex[1].uv;
    face->tex[1].uv = face->tex[2].uv;
    face->tex[2].uv = uv;
}

static void scenery_reverse_textured_quad(MODEL_FACE *face)
{
    FUNCTION_MARKER(0x80018F6C, "SLES_007.30");
    uint16 vertex = face->vertex[1];
    face->vertex[1] = face->vertex[2];
    face->vertex[2] = vertex;
    uint16 uv = face->tex[1].uv;
    face->tex[1].uv = face->tex[2].uv;
    face->tex[2].uv = uv;
}

uint32 scenery_decode_faces(MODEL_SURFACE *surface, const uint8 *data, uint32 size, const uint16 *texs, uint32 tex_count, uint32 world)
{
    static const uint32 stride[8] = {12, 16, 20, 28, 24, 28, 24, 28};
    uint32 cursor = 0;
    for (;;)
    {
        uint32 header;
        if (size - cursor < 4)
            abort();
        memcpy(&header, data + cursor, 4);
        cursor += 4;
        if (header == 8)
            return cursor;
        uint32 type = header & 7, count = header >> 16;
        FACE_GROUP *grp = &surface->groups[type];
        if (grp->faces || count > (size - cursor) / stride[type])
            abort();
        grp->count = count;
        if (!count)
            continue;
        grp->faces = calloc(count, sizeof(MODEL_FACE));
        if (!grp->faces)
            abort();
        for (uint32 i = 0; i < count; ++i, cursor += stride[type])
        {
            MODEL_FACE *face = &grp->faces[i];
            uint32 corners = 3 + (type & 1);
            uint32 colors = type == 2 || type == 3 ? corners : 1;
            const uint8 *src = data + cursor;
            memcpy(face->color, src, 4 * colors);
            src += 4 * colors;
            if (type >= 4)
            {
                memcpy(face->tex, src, 12);
                src += 12;
            }
            memcpy(face->vertex, src, 2 * corners);
            src += 2 * corners;
            memcpy(&face->n, src, 2);
            if (corners == 4)
                memcpy(&face->extra, src + 2, 2);
            for (uint32 j = 0; j < corners; ++j)
            {
                if (face->vertex[j] >= surface->vertex_count)
                    abort();
            }
            if (type < 4)
            {
                switch (type)
                {
                    case 0:
                        scenery_reverse_flat_triangle(face);
                        break;
                    case 1:
                        scenery_reverse_flat_quad(face);
                        break;
                    case 2:
                        scenery_reverse_shaded_triangle(face);
                        break;
                    case 3:
                        scenery_reverse_shaded_quad(face);
                        break;
                }
                if (world && face->color[0].code & 64)
                    face->n = 0xFFFF;
                face->color[0].code &= 63;
                continue;
            }
            uint16 prev = face->tex[1].attribute;
            uint32 idx = prev & 31;
            if (idx >= tex_count)
                abort();
            uint16 tex = texs[idx];
            if (tex >= 22)
                abort();
            face->tex[1].attribute = tex_bank.pages[tex].page | (world ? prev & 192 : 0);
            if (tex_bank.pages[tex].format != 2)
            {
                uint16 variant = face->tex[0].attribute;
                if (variant >= 40)
                    abort();
                uint16 pal = tex_bank.variants[tex][variant];
                face->tex[0].attribute = tex_bank.pals[pal].clut;
            }
            if (world && face->color[0].code & 64)
                face->n = 0xFFFF;
            face->color[0].code &= world ? 60 : 252;
            if (type & 1)
                scenery_reverse_textured_quad(face);
            else
                scenery_reverse_textured_triangle(face);
            if (!world)
                face->color[0].code &= 63;
        }
    }
}

uint32 scenery_load(uint32 image)
{
    FUNCTION_MARKER(0x8002B358, "SLES_007.30");
    uint32 result = archive_select_res((uint16)image);
    if ((sint32)result < 0)
        return result;
    uint16 skip;
    uint32 size, cursor = 0, limit = archive_get_res_size((uint16)image);
    archive_read_res(&skip, 2);
    if (skip)
        archive_skip_res_bytes(2 * skip);
    archive_read_res(&scenery.count, 4);
    if (scenery.count > limit / 4 || scenery.objects)
        abort();
    uint32 *offsets = calloc(scenery.count, sizeof(uint32));
    scenery.objects = calloc(scenery.count, sizeof(SCENERY));
    if (!offsets || !scenery.objects)
        abort();
    archive_read_res(offsets, 4 * scenery.count);
    archive_read_res(&size, 4);
    if (size > limit)
        abort();
    uint8 *data = malloc(size);
    if (!data)
        abort();
    archive_read_res(data, size);
    geometry_workspace.vertex.axis[0] = 0;
    geometry_workspace.vertex.axis[1] = 0;
    geometry_workspace.vertex.axis[2] = 2048;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    SetRotMatrix(&geometry_workspace.matrix);
    for (uint32 i = 0; i < scenery.count; ++i)
    {
        SCENERY *object = &scenery.objects[i];
        MODEL_SURFACE *surface = &object->surface;
        if ((offsets[i] & ~3u) != cursor || size - cursor < 28)
            abort();
        memcpy(object->pos.axis, data + cursor, 12);
        memcpy(&object->center_x, data + cursor + 12, 4);
        memcpy(&object->center_z, data + cursor + 16, 4);
        memcpy(&object->radius, data + cursor + 20, 4);
        memcpy(&surface->vertex_count, data + cursor + 24, 4);
        cursor += 28;
        if (surface->vertex_count > (size - cursor) / 8)
            abort();
        surface->vertices = calloc(surface->vertex_count, sizeof(GEOMETRY_VERTEX));
        if (!surface->vertices)
            abort();
        for (uint32 j = 0; j < surface->vertex_count; ++j, cursor += 8)
        {
            GEOMETRY_VERTEX *vertex = &surface->vertices[j];
            memcpy(vertex->axis, data + cursor, 8);
            geometry_rotate_clamped_vector(vertex, geometry_workspace.vector.axis);
            vertex->axis[0] = (uint16)(0 - geometry_workspace.vector.axis[0]);
            vertex->axis[1] = (uint16)geometry_workspace.vector.axis[1];
            vertex->axis[2] = (uint16)geometry_workspace.vector.axis[2];
        }
        cursor += scenery_decode_faces(surface, data + cursor, size - cursor, scenery.texs, scenery.tex_count, 1);
    }
    free(data);
    free(offsets);
    archive_read_res(&scenery.min_x, 4);
    archive_read_res(&scenery.max_x, 4);
    archive_read_res(&scenery.min_z, 4);
    archive_read_res(&scenery.max_z, 4);
    archive_read_res(&scenery.cell_width, 4);
    archive_read_res(&scenery.cell_depth, 4);
    archive_read_res(&scenery.columns, 4);
    archive_read_res(&scenery.rows, 4);
    uint64 cells = (uint64)scenery.columns * scenery.rows;
    if (cells > limit / 4)
        abort();
    scenery.grid = calloc((uint32)cells, sizeof(uint32));
    if (!scenery.grid)
        abort();
    archive_read_res(scenery.grid, 4 * (uint32)cells);
    archive_read_res(&scenery.entry_count, 4);
    if (scenery.entry_count > limit / 2)
        abort();
    scenery.entries = calloc(scenery.entry_count, sizeof(uint16));
    if (!scenery.entries)
        abort();
    archive_read_res(scenery.entries, 2 * scenery.entry_count);
    archive_read_res(&scenery.n_count, 2);
    scenery.normals = calloc(scenery.n_count, sizeof(GEOMETRY_VERTEX));
    if (!scenery.normals)
        abort();
    archive_read_res(scenery.normals, 8 * scenery.n_count);
    for (uint32 i = 0; i < scenery.n_count; ++i)
    {
        GEOMETRY_VERTEX *n = &scenery.normals[i];
        geometry_rotate_clamped_vector(n, geometry_workspace.vector.axis);
        n->axis[0] = (uint16)(0 - 4 * geometry_workspace.vector.axis[0]);
        n->axis[1] = (uint16)(4 * geometry_workspace.vector.axis[1]);
        n->axis[2] = (uint16)(4 * geometry_workspace.vector.axis[2]);
    }
    archive_finish_res_read();
    stage_events.cull_threshold = -1000000;
    return (uint32)-1000000;
}

static void scenery_submit_vertex(const GEOMETRY_VERTEX *vertex, uint32 reg)
{
    xport_gte_write_data(reg, vertex->packed[0]);
    xport_gte_write_data(reg + 1, vertex->packed[1]);
}

static uint32 scenery_is_on_scr(uint8 *packet, uint32 count, uint32 spacing)
{
    const XY *xy = (const XY *)(packet + 8);
    sint32 minx = xy->x, maxx = minx;
    sint32 miny = xy->y, maxy = miny;
    uint32 i;
    for (i = 1; i != count; ++i)
    {
        xy = (const XY *)(packet + 8 + spacing * i);
        sint32 x = xy->x, y = xy->y;
        if (x < minx)
            minx = x;
        if (x > maxx)
            maxx = x;
        if (y < miny)
            miny = y;
        if (y > maxy)
            maxy = y;
    }
    return minx < 384 + hd_margin() && maxx >= -hd_margin() && miny < 251 && maxy >= 0;
}

static uint32 scenery_draw_object(uint32 idx)
{
    FUNCTION_MARKER(0x8002BE18, "SLES_007.30");
    if ((uint16)idx >= scenery.count)
        abort();
    const SCENERY *object = &scenery.objects[(uint16)idx];
    const GEOMETRY_VERTEX *vertices = object->surface.vertices;
    uint32 result, radius, angle, i;
    uint8 *packet;
    uint32 *ordering;
    uint32 type;
    uint32 coord = object->center_x, camera = game_camera.pos.ux, use_lights;
    sint32 threshold;
    static const uint32 output_sizes[8] = {20, 24, 0, 0, 32, 40, 32, 40};
    geometry_workspace.vector.axis[1] = 0;
    geometry_workspace.vector.axis[0] = coord - camera;
    coord = object->center_z;
    camera = game_camera.pos.uz;
    threshold = stage_events.cull_threshold;
    geometry_workspace.vector.axis[2] = coord - camera;
    geometry_rotate_long_vector(&geometry_workspace.camera_yaw, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    radius = object->radius;
    result = geometry_workspace.vector.axis[2] + radius;
    if ((sint32)(geometry_workspace.vector.axis[2] - radius) >= 30001 || (sint32)result < 0)
        return result;
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    angle = game_camera.rot[0] & 4095;
    if (angle >= 1024)
        angle = (angle < 2048 ? 1024 : angle < 3072 ? 3072 : 4096) - angle;
    geometry_workspace.vector.axis[2] += 4 * angle;
    for (i = 0; i != 3; ++i)
    {
        xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
    }
    radius = (uint16)object->radius;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[0] = (uint16)(0 - radius);
    geometry_workspace.vertex.axis[2] = ((uint16)object->radius);
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    geometry_workspace.vertex.axis[0] = ((uint16)object->radius);
    result = (sint16)xport_gte_read_data(14) < 424 + hd_margin();
    if (!result)
        return result;
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    result = (sint16)xport_gte_read_data(14) < -40 - hd_margin();
    if (result)
        return result;
    for (i = 0; i != 2; ++i)
    {
        geometry_workspace.vector.axis[i] = object->pos.axis[i] - game_camera.pos.axis[i];
    }
    coord = object->pos.uz;
    camera = game_camera.pos.uz;
    use_lights = lighting.has_points;
    geometry_workspace.vector.axis[2] = coord - camera;
    if (use_lights)
    {
        for (i = 0; i != 3; ++i)
        {
            lighting.object_pos[i] = object->pos.axis[i];
        }
    }
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    for (i = 0; i != 3; ++i)
    {
        xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
    }
    packet = game_frame.packet_cursor;
    ordering = game_frame.ordering_table;
    hd_set_world(object->pos.axis);
    for (type = 0; type != 8; ++type)
    {
        uint32 count, n;
        result = type;
        count = object->surface.groups[type].count;
        if (!count)
            continue;
        result = count;
        if (type == 2 || type == 3)
            continue;
        for (n = 0; n != count; ++n)
        {
            display_check_packet_space(packet, 52);
            uint32 *words = (uint32 *)packet;
            const MODEL_FACE *face = &object->surface.groups[type].faces[n];
            const GEOMETRY_VERTEX *triangle[3];
            uint32 j, depth, spacing = type < 2 ? 4 : 8, quad = type & 1;
            uint32 light;
            uint32 *dst;
            uint32 page;
            result = (uint16)(count - n - 1);
            for (j = 0; j != 3; ++j)
            {
                triangle[j] = &vertices[face->vertex[j]];
                scenery_submit_vertex(triangle[j], 2 * j);
            }
            xport_gte_execute(0x280030);
            if (type >= 4)
            {
                words[3] = face->tex[0].packed;
                words[5] = face->tex[1].packed;
            }
            if (type < 6)
            {
                xport_gte_execute(0x1400006);
                if (type == 4 || type == 5)
                    light = face->n;
                if (hd_enabled() ? !hd_front_face(object, 0, face, vertices, 3 + quad) : (sint32)xport_gte_read_data(24) < 0)
                    continue;
            }
            xport_gte_execute(0x158002D);
            depth = (sint32)xport_gte_read_data(7) >> 2;
            if (depth - 1 >= 0x943)
                continue;
            for (j = 0; j != 3; ++j)
            {
                words[(8 + spacing * j) / 4] = xport_gte_read_data(12 + j);
            }
            if (quad)
            {
                scenery_submit_vertex(&vertices[face->vertex[3]], 0);
                xport_gte_execute(0x180001);
                if (type >= 4)
                    words[7] = words[7] & 0xFFFF0000 | face->tex[2].uv;
                words[(8 + 3 * spacing) / 4] = xport_gte_read_data(14);
            }
            if (hd_enabled() ? !hd_face_visible(vertices, face, 3 + quad) : !scenery_is_on_scr(packet, quad ? 4 : 3, spacing))
                continue;
            if (type != 4 && type != 5)
                light = face->n;
            if (light == 0xFFFF)
            {
                words[1] = face->color[0].packed;
                if (type >= 4)
                {
                    if (quad)
                        words[9] = words[9] & 0xFFFF0000 | face->tex[2].attribute;
                    else
                        words[7] = face->tex[2].packed;
                }
            }
            else
            {
                xport_gte_write_data(6, face->color[0].packed);
                if (light >= scenery.n_count)
                    abort();
                scenery_submit_vertex(&scenery.normals[light], 0);
                xport_gte_execute(0xE80413);
                if (type >= 4)
                {
                    if (quad)
                        words[9] = words[9] & 0xFFFF0000 | face->tex[2].attribute;
                    else
                        words[7] = face->tex[2].packed;
                }
                if (type >= 4)
                    words[1] = xport_gte_read_data(22);
            }
            if (type >= 4 && (sint32)depth < threshold)
            {
                page = words[5] >> 16;
                if (page & 192)
                {
                    uint32 code;
                    words[5] = words[5] & 0xFFFF | (page & 0xFF3F) << 16;
                    code = packet[7];
                    words[5] = words[5] & 0xFFFF | (page & 0xFF3F | game_frame.blend_pages[0]) << 16;
                    packet[7] = code | 2;
                }
            }
            if (type >= 4 && quad && lighting.has_points)
            {
                for (j = 0; j != 3; ++j)
                {
                    triangle[j] = &vertices[face->vertex[j]];
                }
                mesh_render_shade_triangle((void *)(packet + 4), triangle[0], triangle[1], triangle[2]);
            }
            dst = ordering + depth + (type >= 6 ? 100 : 0);
            setlen(packet, output_sizes[type] / 4 - 1);
            hd_record_face(packet, object, face, vertices, 3 + quad, type < 6);
            hd_shade_face(packet, face, light == 0xffff ? NULL : scenery.normals, type, 0, type >= 4 && quad && lighting.has_points);
            AddPrim(dst, packet);
            if (type < 2 && light != 0xFFFF)
                words[1] = xport_gte_read_data(22);
            packet += output_sizes[type];
        }
    }
    game_frame.packet_cursor = packet;
    return result;
}

void scenery_draw(void)
{
    FUNCTION_MARKER(0x8002B9B4, "SLES_007.30");
    uint32 x = game_camera.pos.ux, minimum_x = scenery.min_x;
    uint32 z = game_camera.pos.uz, minimum_z, dx, dz, cell_x, divisor, idx, val;
    if ((sint32)minimum_x >= (sint32)x)
        x = minimum_x + 1;
    if ((sint32)x >= (sint32)scenery.max_x)
        x = scenery.max_x - 1;
    minimum_z = scenery.min_z;
    if ((sint32)minimum_z >= (sint32)z)
        z = minimum_z + 1;
    dx = x - minimum_x;
    if ((sint32)z >= (sint32)scenery.max_z)
        z = scenery.max_z - 1;
    divisor = scenery.cell_width;
    if (!divisor || divisor == 0xFFFFFFFF && dx == 0x80000000)
        abort();
    cell_x = (sint32)dx / (sint32)divisor;
    divisor = scenery.cell_depth;
    dz = z - minimum_z;
    if (!divisor || divisor == 0xFFFFFFFF && dz == 0x80000000)
        abort();
    lighting.boost = 0;
    uint32 cell = (sint32)dz / (sint32)divisor * scenery.columns + cell_x;
    if (cell >= scenery.columns * scenery.rows)
        abort();
    idx = scenery.grid[cell];
    lighting.bias[0] = 0;
    lighting.bias[1] = 0;
    lighting.bias[2] = 0;
    lighting_apply_scene_light(1);
    for (;;)
    {
        if (idx >= scenery.entry_count)
            abort();
        val = scenery.entries[idx++];
        if (val & 0x8000)
            return;
        scenery_draw_object(val);
    }
}

uint32 scenery_draw_tex_page(uint16 tex)
{
    uint8 *packet;
    uint32 *entry;
    FUNCTION_MARKER(0x80013A64, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = 44;
    poly->p[1].xy.x = 255;
    poly->p[2].xy.y = 255;
    poly->p[3].xy.x = 255;
    poly->p[3].xy.y = 255;
    poly->p[1].uv.u = 255;
    poly->p[2].uv.v = 255;
    poly->p[3].uv.u = 255;
    poly->p[3].uv.v = 255;
    poly->p[0].xy.x = 0;
    poly->p[0].xy.y = 0;
    poly->p[1].xy.y = 0;
    poly->p[2].xy.x = 0;
    poly->p[0].uv.u = 0;
    poly->p[0].uv.v = 0;
    poly->p[1].uv.v = 0;
    poly->p[2].uv.u = 0;
    poly->p[1].attr = tex_bank.pages[tex].page;
    if (tex_bank.pages[tex].format != 2)
        poly->p[0].attr = tex_bank.pals[tex_bank.variants[tex][0]].clut;
    poly->rgbc.code = poly->rgbc.code & 0xFD | 1;
    entry = game_frame.ordering_table + 2499;
    AddPrim(entry, poly);
    return *entry;
}

uint32 scenery_draw_shaded_background(sint16 x, sint16 y, uint32 bucket, uint32 image, uint8 r, uint8 g, uint8 b)
{
    uint8 *packet;
    uint8 *mode;
    uint8 *next_packet;
    uint32 *entry;
    uint32 tex;
    FUNCTION_MARKER(0x80018790, "SLES_007.30");
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    SPRT *spr = (void *)packet;
    setSprt(spr);
    spr->rgbc.code = 100;
    spr->rgbc.r = r;
    spr->rgbc.g = g;
    spr->rgbc.b = b;
    spr->p[0].xy.x = x;
    spr->w = 256;
    spr->p[0].uv.u = 0;
    spr->p[0].uv.v = 0;
    spr->p[0].xy.y = y;
    spr->h = 256;
    tex = tex_bank.background_left[image];
    spr->p[0].attr = tex_bank.pals[tex_bank.variants[tex][0]].clut;
    entry = game_frame.ordering_table + bucket;
    display_check_packet_space(game_frame.packet_cursor, 40);
    mode = game_frame.packet_cursor;
    AddPrim(entry, spr);
    tex = tex_bank.background_left[image];
    game_frame.packet_cursor = mode + 40;
    SetDrawMode((void *)(mode), 1, 1, (uint16)(tex_bank.pages[tex].page), NULL);
    entry = game_frame.ordering_table + bucket;
    display_check_packet_space(game_frame.packet_cursor, 40);
    next_packet = game_frame.packet_cursor;
    game_frame.packet_cursor = next_packet + 40;
    AddPrim(entry, mode);
    spr = (void *)next_packet;
    setSprt(spr);
    spr->rgbc.code = 100;
    spr->rgbc.r = r;
    spr->rgbc.g = g;
    spr->rgbc.b = b;
    spr->p[0].xy.x = x + 256;
    spr->p[0].uv.u = 0;
    spr->p[0].uv.v = 0;
    entry = game_frame.ordering_table + bucket;
    spr->w = 64;
    spr->h = 256;
    spr->p[0].xy.y = y;
    tex = tex_bank.background_left[image];
    display_check_packet_space(game_frame.packet_cursor, 40);
    mode = game_frame.packet_cursor;
    spr->p[0].attr = tex_bank.pals[tex_bank.variants[tex][0]].clut;
    AddPrim(entry, spr);
    tex = tex_bank.background_right[image];
    game_frame.packet_cursor = mode + 40;
    SetDrawMode((void *)(mode), 1, 1, (uint16)(tex_bank.pages[tex].page), NULL);
    entry = game_frame.ordering_table + bucket;
    AddPrim(entry, mode);
    return *entry;
}

uint32 scenery_load_background(uint32 image, uint32 idx, sint32 mode)
{
    uint16 *data, *pixels, *cursor;
    uint32 format, offset = 2, allocation, cur;
    uint32 x, y, count, page;
    PSX_RECT rect;
    FUNCTION_MARKER(0x800134E0, "SLES_007.30");
    if (tex_bank.page_count == 22)
        return 22;

    if (tex_bank.page_count > 20 || (uint16)idx >= 3)
        abort();
    archive_prepare_whole_res(image & 0xFFFF);
    data = (uint16 *)archive_read_whole_res();
    format = data[0];
    if (format != 2)
    {
        uint32 pal = textures_upload_background_pal(format, mode & 0xFFFF, data + 2);
        cur = tex_bank.page_count;
        tex_bank.variants[cur][0] = (uint8)pal;
        offset = format == 0 ? 0x12 : 0x102;
    }
    cur = tex_bank.page_count;
    tex_bank.pages[cur].image = 0xFFFF;
    tex_bank.pages[cur].format = (uint8)format;
    allocation = textures_find_tex_space(format);
    if ((allocation & 0xFFFF) != 0xFFFF)
    {
        textures_get_page_coordinates(allocation & 0xFFFF, &x, &y);
        cur = tex_bank.page_count;
        tex_bank.pages[cur].slot = (uint8)allocation;
        page = GetTPage(format, 0, x, y);
        cur = tex_bank.page_count;
        tex_bank.pages[cur].page = (uint16)page;
        rect.h = 256;
        rect.x = (sint16)x;
        rect.y = (sint16)y;
        switch (format)
        {
            case 0u:
                pixels = data + offset;
                offset += 0x4000;
                rect.w = 64;
                break;
            case 1u:
                pixels = data + offset;
                offset += 0x8000;
                rect.w = 128;
                break;
            case 2u:
                pixels = data + offset;
                offset += 0x10000;
                rect.w = 256;
                if ((mode & 0xFFFFu) == 0)
                {
                    cursor = pixels;
                    for (count = 0; count < 0x10000; ++count)
                    {
                        *cursor++ |= 0x8000;
                    }
                }
                break;
            default:
                /* Unclassified resources retain undefined original pixel and width state */
                abort();
        }
        LoadImagePSX(&rect, (uint32 *)pixels);
        DrawSync(0);
    }

    cur = tex_bank.page_count;
    tex_bank.page_count = (uint16)(cur + 1);
    allocation = tex_bank.page_count;
    tex_bank.background_left[(uint16)idx] = (uint16)cur;
    tex_bank.pages[allocation].image = 0xFFFF;
    tex_bank.pages[allocation].format = (uint8)format;
    allocation = textures_find_tex_space(0);
    if ((allocation & 0xFFFF) != 0xFFFF)
    {
        textures_get_page_coordinates(allocation & 0xFFFF, &x, &y);
        cur = tex_bank.page_count;
        tex_bank.pages[cur].slot = (uint8)allocation;
        page = GetTPage(format, 0, x, y);
        cur = tex_bank.page_count;
        tex_bank.pages[cur].page = (uint16)page;
        rect.h = 256;
        rect.x = (sint16)x;
        rect.y = (sint16)y;
        switch (format)
        {
            case 0u:
                pixels = data + offset;
                rect.w = 16;
                break;
            case 1u:
                pixels = data + offset;
                rect.w = 32;
                break;
            case 2u:
                pixels = data + offset;
                rect.w = 64;
                if ((mode & 0xFFFFu) == 0)
                {
                    cursor = pixels;
                    for (count = 0; count < 0x4000; ++count)
                    {
                        *cursor++ |= 0x8000;
                    }
                }
                break;
            default:
                /* Unclassified resources retain prior original pixel and width state */
                abort();
        }
        LoadImagePSX(&rect, (uint32 *)pixels);
        DrawSync(0);
    }
    cur = tex_bank.page_count;
    tex_bank.page_count = (uint16)(cur + 1);
    tex_bank.background_right[(uint16)idx] = (uint16)cur;
    return archive_release_whole_res();
}

uint32 scenery_draw_background(uint32 x, uint32 y, uint32 depth, uint32 tex)
{
    FUNCTION_MARKER(0x800184C0, "SLES_007.30");

    uint8 *left;
    uint8 *left_state;
    uint8 *right;
    uint8 *right_state;
    uint32 *ordering;
    uint16 page, pal;

    display_check_packet_space(game_frame.packet_cursor, 40);
    left = game_frame.packet_cursor;
    game_frame.packet_cursor = left + 40;
    SPRT *left_spr = (void *)left;
    setSprt(left_spr);
    left_spr->rgbc.code = 101;
    left_spr->p[0].xy.x = x;
    left_spr->p[0].xy.y = y;
    left_spr->p[0].uv.u = 0;
    left_spr->p[0].uv.v = 0;
    left_spr->w = 256;
    left_spr->h = 256;
    display_check_packet_space(game_frame.packet_cursor, 40);
    left_state = game_frame.packet_cursor;
    pal = tex_bank.pals[tex_bank.variants[tex_bank.background_left[tex]][0]].clut;
    ordering = game_frame.ordering_table + depth;
    left_spr->p[0].attr = pal;
    AddPrim(ordering, left);
    page = tex_bank.pages[tex_bank.background_left[tex]].page;
    game_frame.packet_cursor = left_state + 40;
    SetDrawMode((void *)(left_state), 1, 1, (uint16)(page), NULL);
    x += 256;
    ordering = game_frame.ordering_table + depth;
    display_check_packet_space(game_frame.packet_cursor, 40);
    right = game_frame.packet_cursor;
    game_frame.packet_cursor = right + 40;
    AddPrim(ordering, left_state);
    SPRT *right_spr = (void *)right;
    setSprt(right_spr);
    right_spr->rgbc.code = 101;
    right_spr->p[0].xy.x = x;
    right_spr->p[0].xy.y = y;
    right_spr->p[0].uv.u = 0;
    right_spr->p[0].uv.v = 0;
    right_spr->w = 64;
    right_spr->h = 256;
    display_check_packet_space(game_frame.packet_cursor, 40);
    right_state = game_frame.packet_cursor;
    pal = tex_bank.pals[tex_bank.variants[tex_bank.background_left[tex]][0]].clut;
    ordering = game_frame.ordering_table + depth;
    right_spr->p[0].attr = pal;
    AddPrim(ordering, right);
    page = tex_bank.pages[tex_bank.background_right[tex]].page;
    game_frame.packet_cursor = right_state + 40;
    SetDrawMode((void *)(right_state), 1, 1, (uint16)(page), NULL);
    ordering = game_frame.ordering_table + depth;
    AddPrim(ordering, right_state);
    return *ordering;
}

uint32 scenery_show_startup_image(void)
{
    FUNCTION_MARKER(0x80013BAC, "SLES_007.30");
    DISPENV first;
    DISPENV second;
    PSX_RECT rect;
    uint32 val;
    uint32 *image;
    SetDefDispEnv(&first, 0, 0, 640, 256);
    SetDefDispEnv(&second, 0, 256, 640, 256);
    val = (uint16)game_frame.disp[0].screen.y;
    second.screen.h = 256;
    first.screen.h = 256;
    second.screen.y = (sint16)val;
    first.screen.y = (sint16)val;
    PutDispEnv(&first);
    hd_latch();
    hd_show_image(&first);
    display_present(DISPLAY_FIELD);
    archive_prepare_whole_res(0);
    image = (uint32 *)archive_read_whole_res();
    rect.x = 0;
    rect.y = 256;
    rect.w = 640;
    rect.h = 256;
    LoadImagePSX(&rect, image);
    DrawSync(0);
    archive_release_whole_res();
    PutDispEnv(&second);
    hd_latch();
    hd_show_image(&second);
    display_reset_clock();
    display_present(250 * DISPLAY_FIELD);
    startup_clear_video_memory();
    PutDispEnv(&game_frame.disp[0]);
    hd_latch();
    hd_show_image(&game_frame.disp[0]);
    display_present(DISPLAY_FIELD);
    return 0;
}

uint32 scenery_fade_in_background(uint32 image)
{
    FUNCTION_MARKER(0x80014888, "SLES_007.30");
    uint32 result;
    sint32 active;
    game_frame.number = 0;
    textures_reset_tex_counts();
    game_frame.buffer = 0;
    display_reset_clock();
    scenery_load_background(image & 0xFFFF, 0, 0);
    game_frame.fade_level = 0xFE;
    game_frame.fade_step = -16;
    game_frame.fade_blend = 2;
    do
    {
        display_begin_frame();
        ClearOTagR(game_frame.ordering_table, 2500);
        scenery_draw_background(32, 0, 2499, 0);
        display_draw_fade();
        DrawSync(0);
        PutDrawEnv(game_frame.active_draw);
        PutDispEnv(game_frame.active_disp);
        display_present_ordering_table(game_frame.ordering_table + 2499, DISPLAY_FIELD);
        game_frame.number += 1u;
        result = game_frame.buffer;
        active = game_frame.fade_step;
        result ^= 1;
        game_frame.buffer = result;
    } while (active != 0);
    return result;
}

uint32 scenery_spawn_waterfall(uint32 x0, uint32 y0, uint32 z0, uint32 x1, uint32 y1, uint32 z1, uint32 x2, uint32 y2, uint32 z2, uint32 x3, uint32 y3, uint32 z3, uint32 first, uint32 last)
{
    FUNCTION_MARKER(0x80026E60, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 result;
    if (!node)
        return 16;
    node->kind = 16;
    node->water.center.ux = (sint32)(x0 + x1 + x2 + x3) >> 2;
    node->water.center.uy = (sint32)(y0 + y1 + y2 + y3) >> 2;
    node->water.corners[1].axis[0] = x1 - (uint16)node->water.center.ux;
    node->water.first = first;
    node->water.last = last;
    node->water.phase = 0;
    node->water.drops = 0;
    node->water.center.uz = (sint32)(z0 + z1 + z2 + z3) >> 2;
    node->water.corners[3].axis[0] = x3 - (uint16)node->water.center.ux;
    node->water.corners[0].axis[0] = x0 - (uint16)node->water.center.ux;
    node->water.corners[2].axis[0] = x2 - (uint16)node->water.center.ux;
    node->water.corners[1].axis[1] = y1 - (uint16)node->water.center.uy;
    node->water.corners[0].axis[1] = y0 - (uint16)node->water.center.uy;
    node->water.corners[2].axis[1] = y2 - (uint16)node->water.center.uy;
    node->water.corners[3].axis[1] = y3 - (uint16)node->water.center.uy;
    node->water.corners[0].axis[2] = z0 - (uint16)node->water.center.uz;
    node->water.corners[1].axis[2] = z1 - (uint16)node->water.center.uz;
    result = z2 - (uint16)node->water.center.uz;
    node->water.corners[2].axis[2] = result;
    node->water.corners[3].axis[2] = z3 - (uint16)node->water.center.uz;
    return result;
}

static sint32 scenery_divide_water(sint32 val, sint32 divisor)
{
    if (!divisor || val == -2147483647 - 1 && divisor == -1)
        return devices_trap_division("scenery_get_waterfall_vertex division BREAK");
    return val / divisor;
}

static uint32 scenery_get_waterfall_vertex(const GEOMETRY_VERTEX *corners, uint32 column, uint32 row, GEOMETRY_VERTEX *output)
{
    FUNCTION_MARKER(0x80035ED4, "SLES_007.30");
    sint16 edge[2][3];
    uint32 side;
    uint32 axis;
    uint32 from;
    sint32 product;
    uint32 result = 0;
    sint32 divisor;
    for (side = 0; side < 2; ++side)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            from = ((sint16)corners[side].axis[axis]);
            product = (((sint16)corners[side + 2].axis[axis]) - from) * row;
            divisor = axis == 1 ? (sint32)(9 - row) : 4;
            edge[side][axis] = (sint16)(from + scenery_divide_water(product, divisor));
        }
    }
    for (axis = 0; axis < 3; ++axis)
    {
        result = edge[0][axis] + (uint32)scenery_divide_water((edge[1][axis] - edge[0][axis]) * column, 8);
        output->axis[axis] = result;
    }
    return result;
}

static uint32 scenery_spawn_water_drop(const uint32 *pos, uint32 vel, uint16 *counter)
{
    FUNCTION_MARKER(0x80027008, "SLES_007.30");
    OBJECT *node = objects_allocate();
    uint32 y, z, pad, result;
    if (!node)
        return 17;
    node->kind = 17;
    y = pos[1];
    z = pos[2];
    pad = pos[3];
    node->drop_spr.pos.ux = pos[0];
    node->drop_spr.pos.uy = y;
    node->drop_spr.pos.uz = z;
    node->drop_spr.pos.pad = pad;
    node->drop_spr.vel = vel;
    node->drop_spr.frame = 0;
    result = *counter + 1;
    *counter = result;
    node->drop_spr.counter = counter;
    return result;
}

uint32 scenery_update_water_drop(OBJECT *node)
{
    FUNCTION_MARKER(0x8003675C, "SLES_007.30");
    uint32 vel = node->drop_spr.vel, result;
    uint16 *counter;
    uint32 tex = (sint16)node->drop_spr.frame + 167;
    node->drop_spr.pos.uy += (sint32)vel >> 3;
    node->drop_spr.vel = vel + 50;
    billboards_draw_shifted(node->drop_spr.pos.axis, tex, 6, 5, 2, 40);
    result = game_frame.number & 1;
    if (result)
        return result;
    result = node->drop_spr.frame + 1;
    node->drop_spr.frame = result;
    result = ((sint16)result);
    if (result != 7)
        return result;
    counter = node->drop_spr.counter;
    --*counter;
    return objects_recycle(node);
}

static uint32 scenery_is_water_visible(const POLY_GT4 *poly, uint32 vertical, sint32 limit)
{
    sint32 val = vertical ? poly->p[0].xy.y : poly->p[0].xy.x, minimum = val, maximum = val;
    uint32 i;
    for (i = 1; i < 4; ++i)
    {
        val = vertical ? poly->p[i].xy.y : poly->p[i].xy.x;
        if (val < minimum)
            minimum = val;
        if (maximum < val)
            maximum = val;
    }
    sint32 margin = vertical ? 0 : hd_margin();
    return minimum < limit + margin && maximum > -margin;
}

uint32 scenery_update_waterfall(OBJECT *node)
{
    FUNCTION_MARKER(0x800360E8, "SLES_007.30");
    GEOMETRY_VERTEX vertices[4] = {0};
    uint32 region;
    sint32 kind;
    uint8 *packet;
    uint32 *ordering;
    uint32 clut;
    uint32 page;
    uint32 row, column, i, depth, phase, u0, u1, color;
    uint32 result;
    sint32 first, last, span, offset;
    node->water.phase = node->water.phase - 7 & 63;
    region = game_camera.gallery_tile;
    if (region == 0xFFFF)
        return 0xFFFF;
    kind = ground_get_tile(region)->region;
    first = (sint16)node->water.first;
    last = (sint16)node->water.last;
    result = last < kind;
    if (first < last)
    {
        if (kind < first || result)
            return result;
    }
    else if (kind < first && result)
        return result;
    geometry_workspace.vector.axis[2] = node->water.center.uz - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = node->water.center.ux - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = node->water.center.uy - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    camera_load_view_rot();
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, geometry_workspace.vector.axis[i]);
    }
    packet = game_frame.packet_cursor;
    const MODEL_FACE *tex = models_get_res(487)->surface.groups[5].faces;
    clut = tex->tex[0].attribute;
    page = tex->tex[1].attribute;
    ordering = game_frame.ordering_table;
    u0 = (game_frame.number & 1) ? 192 : 255;
    u1 = (game_frame.number & 1) ? 255 : 192;
    for (row = 0; row < 4; ++row)
    {
        for (column = 0; column < 8; ++column)
        {
            phase = (uint8)node->water.phase & 63;
            scenery_get_waterfall_vertex(node->water.corners, column, row, &vertices[0]);
            scenery_get_waterfall_vertex(node->water.corners, column + 1, row, &vertices[1]);
            scenery_get_waterfall_vertex(node->water.corners, column, row + 1, &vertices[2]);
            for (i = 0; i < 6; ++i)
            {
                xport_gte_write_data(i, vertices[i / 2].packed[i & 1]);
            }
            xport_gte_execute(0x280030);
            scenery_get_waterfall_vertex(node->water.corners, column + 1, row + 1, &vertices[3]);
            xport_gte_execute(0x158002D);
            depth = (sint32)xport_gte_read_data(7) >> 2;
            if (depth - 1 >= 2499)
                continue;
            display_check_packet_space(packet, 52);
            POLY_GT4 *poly = (void *)packet;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_write_data(0, vertices[3].packed[0]);
            xport_gte_write_data(1, vertices[3].packed[1]);
            xport_gte_execute(0x180001);
            poly->p[3].xy.xy = xport_gte_read_data(14);
            if (!hd_enabled() && (!scenery_is_water_visible(poly, 0, 384) || !scenery_is_water_visible(poly, 1, 256)))
                continue;
            setPolyGT4(poly);
            poly->p[0].rgbc.code = 60;
            for (i = 0; i < 4; ++i)
            {
                color = 180 - 32 * (row + (i >= 2));
                poly->p[i].rgbc.r = color;
                poly->p[i].rgbc.g = color;
                poly->p[i].rgbc.b = color;
            }
            poly->p[0].attr = clut;
            poly->p[1].attr = page;
            for (i = 0; i < 4; ++i)
            {
                poly->p[i].uv.v = phase + (i >= 2 ? 63 : 0);
                poly->p[i].uv.u = (i & 1) ? u1 : u0;
            }
            hd_record_water(packet, node, node->water.center.axis, node->water.corners, row, column, NULL);
            AddPrim((ordering + depth), packet);
            packet += 52;
        }
    }
    game_frame.packet_cursor = packet;
    result = game_frame.number & 1;
    if (!result)
        return result;
    if ((sint16)node->water.drops >= 32)
        return 0;
    span = (sint16)node->water.corners[1].axis[0] - (sint16)node->water.corners[0].axis[0];
    offset = ((sint32)(startup_next_random() & 63) * span / 80) >> 1;
    if (startup_next_random() & 1)
        offset = -offset;
    geometry_workspace.vector.axis[0] = node->water.center.ux + offset;
    geometry_workspace.vector.axis[1] = node->water.center.uy - 14000;
    geometry_workspace.vector.axis[2] = node->water.center.uz - 6000;
    if ((startup_next_random() & 15) >= 11)
        geometry_workspace.vector.axis[2] -= 7000;
    result = startup_next_random() & 255;
    return scenery_spawn_water_drop(geometry_workspace.vector.axis, 0 - (result + 1000), &node->water.drops);
}
