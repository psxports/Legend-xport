#include "billboards.h"
#include "hd.h"
#include "camera.h"
#include "display.h"
#include "geometry.h"
#include "ground.h"
#include "lighting.h"
#include "textures.h"

uint32 billboards_draw_scaled(const uint32 *pos, uint32 tex, uint32 x_scale, uint32 y_scale, uint32 blend, uint32 shade)
{
    GEOMETRY_VERTEX corners[4];
    FUNCTION_MARKER(0x80016738, "SLES_007.30");
    uint32 transform_y, transform_z;

    sint32 result;
    const SPRITE_DEFINITION *desc;
    sint32 offset_x;
    uint8 *packet;
    sint8 opcode;
    uint16 clut;

    blend = (uint16)blend;
    shade = (uint16)shade;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    result = 0;
    if (geometry_workspace.vector.axis[2] <= 0x9C3F)
    {
        result = 0;
        if (geometry_workspace.vector.axis[0] + 20000 <= 0x9C40)
        {
            result = 0;
            if (geometry_workspace.vector.axis[1] + 20000 <= 0x9C40)
            {
                if (geometry_workspace.vector.axis[2] < 32)
                    geometry_workspace.vector.axis[2] = 32;
                desc = textures_get_spr_definition((uint16)tex);
                xport_gte_write_control(1, 0);
                xport_gte_write_control(3, 0);
                xport_gte_write_control(0, 4096);
                xport_gte_write_control(2, 4096);
                xport_gte_write_control(4, 4096);
                transform_y = geometry_workspace.vector.axis[1];
                transform_z = geometry_workspace.vector.axis[2];

                xport_gte_write_control(5, geometry_workspace.vector.axis[0]);
                xport_gte_write_control(6, transform_y);
                xport_gte_write_control(7, transform_z);
                offset_x = -((sint16)desc->origin_x) * x_scale;
                display_check_packet_space(game_frame.packet_cursor, 40);
                packet = game_frame.packet_cursor;
                game_frame.packet_cursor += 40;
                geometry_workspace.vertex.axis[0] = (uint16)(offset_x / 2048);
                geometry_workspace.vertex.axis[1] = (uint16)((sint32)((0u - ((sint16)desc->origin_y)) * y_scale) / 2048);
                geometry_workspace.vertex.axis[2] = (uint16)0;

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                POLY_FT4 *poly = (void *)packet;
                setPolyFT4(poly);
                opcode = 44;
                poly->rgbc.code = 44;
                if (blend)
                    opcode = 46;
                poly->rgbc.code = opcode;
                poly->rgbc.r = shade;
                poly->rgbc.g = shade;
                poly->rgbc.b = shade;

                corners[0] = geometry_workspace.vertex;
                poly->p[0].xy.xy = xport_gte_read_data(14);
                geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] + (sint32)(((sint16)desc->width) * x_scale) / 2048);

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                clut = desc->page;
                poly->p[1].attr = desc->page;
                if (blend)
                    poly->p[1].attr = clut | game_frame.blend_pages[(uint16)blend - 1];

                corners[1] = geometry_workspace.vertex;
                poly->p[1].xy.xy = xport_gte_read_data(14);
                geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + (sint32)(((sint16)desc->height) * y_scale) / 2048);

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                poly->p[0].attr = desc->clut;

                corners[3] = geometry_workspace.vertex;
                poly->p[3].xy.xy = xport_gte_read_data(14);
                geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] - (sint32)(((sint16)desc->width) * x_scale) / 2048);

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                poly->p[0].uv.u = (uint8)desc->u;
                poly->p[0].uv.v = (uint8)desc->v;
                poly->p[1].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
                poly->p[1].uv.v = (uint8)desc->v;
                poly->p[2].uv.u = (uint8)desc->u;
                poly->p[2].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
                poly->p[3].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
                poly->p[3].uv.v = (uint8)desc->v + (uint8)desc->height - 1;

                corners[2] = geometry_workspace.vertex;
                poly->p[2].xy.xy = xport_gte_read_data(14);
                hd_set_billboard(pos, NULL);
                hd_scale_billboard((sint32)x_scale / 2048.0f, (sint32)y_scale / 2048.0f);
                for (uint32 j = 0; j < 4; ++j)
                {
                    corners[j].axis[0] = (j & 1 ? desc->width : 0) - desc->origin_x;
                    corners[j].axis[1] = (j & 2 ? desc->height : 0) - desc->origin_y;
                }
                hd_record_quad(packet, pos, tex, corners);
                if (((sint32)geometry_workspace.vector.axis[2] >> 4) - 1u < 0x9C3)
                {
                    AddPrim((game_frame.ordering_table + ((sint32)geometry_workspace.vector.axis[2] >> 4)), packet);
                }
                return 1;
            }
        }
    }
    return result;
}

uint32 billboards_draw_shifted(const uint32 *pos, uint32 tex, uint32 x_shift, uint32 y_shift, uint32 blend, uint32 shade)
{
    GEOMETRY_VERTEX corners[4];
    FUNCTION_MARKER(0x80016358, "SLES_007.30");
    uint32 transform_y, transform_z;
    uint32 shift_x = x_shift & 31, shift_y = y_shift & 31;

    sint32 result;
    const SPRITE_DEFINITION *desc;
    uint32 offset_y;
    uint8 *packet;
    sint8 opcode;
    uint16 clut;

    blend = (uint16)blend;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    result = 0;
    if (geometry_workspace.vector.axis[2] <= 0x9C3F)
    {
        result = 0;
        if (geometry_workspace.vector.axis[0] + 20000 <= 0x9C40)
        {
            result = 0;
            if (geometry_workspace.vector.axis[1] + 20000 <= 0x9C40)
            {
                if (geometry_workspace.vector.axis[2] < 32)
                    geometry_workspace.vector.axis[2] = 32;
                desc = textures_get_spr_definition((uint16)tex);
                xport_gte_write_control(1, 0);
                xport_gte_write_control(3, 0);
                xport_gte_write_control(0, 4096);
                xport_gte_write_control(2, 4096);
                xport_gte_write_control(4, 4096);
                transform_y = geometry_workspace.vector.axis[1];
                transform_z = geometry_workspace.vector.axis[2];

                xport_gte_write_control(5, geometry_workspace.vector.axis[0]);
                xport_gte_write_control(6, transform_y);
                xport_gte_write_control(7, transform_z);
                geometry_workspace.vertex.axis[0] = (uint16)((0 - (uint32)(sint16)desc->origin_x) << shift_x);
                offset_y = (sint16)desc->origin_y;
                display_check_packet_space(game_frame.packet_cursor, 40);
                packet = game_frame.packet_cursor;
                game_frame.packet_cursor += 40;
                geometry_workspace.vertex.axis[2] = (uint16)0;
                geometry_workspace.vertex.axis[1] = (uint16)((0 - offset_y) << shift_y);

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                POLY_FT4 *poly = (void *)packet;
                setPolyFT4(poly);
                opcode = 44;
                poly->rgbc.code = 44;
                if (blend)
                    opcode = 46;
                poly->rgbc.code = opcode;
                poly->rgbc.r = shade;
                poly->rgbc.g = shade;
                poly->rgbc.b = shade;

                corners[0] = geometry_workspace.vertex;
                poly->p[0].xy.xy = xport_gte_read_data(14);
                geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] + ((uint32)(sint16)desc->width << shift_x));

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                clut = desc->page;
                poly->p[1].attr = desc->page;
                if (blend)
                    poly->p[1].attr = clut | game_frame.blend_pages[(uint16)blend - 1];

                corners[1] = geometry_workspace.vertex;
                poly->p[1].xy.xy = xport_gte_read_data(14);
                geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + ((uint32)(sint16)desc->height << shift_y));

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                poly->p[0].attr = desc->clut;

                corners[3] = geometry_workspace.vertex;
                poly->p[3].xy.xy = xport_gte_read_data(14);
                geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] - ((uint32)(sint16)desc->width << shift_x));

                xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
                xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
                xport_gte_execute(0x180001);
                poly->p[0].uv.u = (uint8)desc->u;
                poly->p[0].uv.v = (uint8)desc->v;
                poly->p[1].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
                poly->p[1].uv.v = (uint8)desc->v;
                poly->p[2].uv.u = (uint8)desc->u;
                poly->p[2].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
                poly->p[3].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
                poly->p[3].uv.v = (uint8)desc->v + (uint8)desc->height - 1;

                corners[2] = geometry_workspace.vertex;
                poly->p[2].xy.xy = xport_gte_read_data(14);
                hd_set_billboard(pos, NULL);
                hd_record_quad(packet, pos, tex, corners);
                if (((sint32)geometry_workspace.vector.axis[2] >> 4) - 1u < 0x9C3)
                {
                    AddPrim((game_frame.ordering_table + (uint32)((sint32)geometry_workspace.vector.axis[2] >> 4)), packet);
                }
                return 1;
            }
        }
    }
    return result;
}

void billboards_draw_model_shadow(const uint32 corners[4][4])
{
    if (!hd_enabled())
        billboards_draw_ground_shadow(corners);
}

void billboards_draw_ground_shadow(const uint32 corners[4][4])
{
    FUNCTION_MARKER(0x80032A20, "SLES_007.30");
    SVECTOR vertices[4] = {0};
    uint32 i, x, z, packed_xy[4];
    uint8 *packet;
    uint32 depth;
    uint32 extent, origin, code, page, mode;
    for (i = 0; i < 4; ++i)
    {
        x = corners[i][0] - game_camera.pos.ux;
        if ((sint32)((sint32)x < 0 ? 0 - x : x) >= 16001)
            return;
        vertices[i].vx = (sint16)x;
        vertices[i].vy = (sint16)((uint16)corners[i][1] - game_camera.pos.uy);
        z = corners[i][2] - game_camera.pos.uz;
        if ((sint32)z < 128)
            return;
        if ((sint32)((sint32)z < 0 ? 0 - z : z) >= 16001)
            return;
        vertices[i].vz = (sint16)z;
    }
    camera_load_view_rot();
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    xport_gte_write_data(0, (uint16)vertices[0].vx | (uint32)(uint16)vertices[0].vy << 16);
    xport_gte_write_data(1, (uint16)vertices[0].vz);
    xport_gte_write_data(2, (uint16)vertices[1].vx | (uint32)(uint16)vertices[1].vy << 16);
    xport_gte_write_data(3, (uint16)vertices[1].vz);
    xport_gte_write_data(4, (uint16)vertices[3].vx | (uint32)(uint16)vertices[3].vy << 16);
    xport_gte_write_data(5, (uint16)vertices[3].vz);
    xport_gte_execute(0x280030);
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = 44;
    poly->p[0].uv.u = (uint8)textures_get_spr_definition(154)->u;
    poly->p[0].uv.v = (uint8)textures_get_spr_definition(154)->v;
    extent = (uint8)textures_get_spr_definition(154)->width;
    poly->p[1].uv.u = (uint8)textures_get_spr_definition(154)->u + extent - 1;
    poly->p[1].uv.v = (uint8)textures_get_spr_definition(154)->v;
    poly->p[2].uv.u = (uint8)textures_get_spr_definition(154)->u;
    extent = (uint8)textures_get_spr_definition(154)->height;
    poly->p[2].uv.v = (uint8)textures_get_spr_definition(154)->v + extent - 1;
    extent = (uint8)textures_get_spr_definition(154)->width;
    origin = (uint8)textures_get_spr_definition(154)->u;
    code = poly->rgbc.code | 2;
    poly->p[3].uv.u = origin + extent - 1;
    extent = (uint8)textures_get_spr_definition(154)->height;
    origin = (uint8)textures_get_spr_definition(154)->v;
    poly->rgbc.code = code & 0xFE;
    poly->p[3].uv.v = origin + extent - 1;
    xport_gte_execute(0x158002D);
    depth = (sint32)xport_gte_read_data(7) >> 2;
    if (depth - 16 >= 0x9B4)
        return;
    packed_xy[0] = xport_gte_read_data(12);
    packed_xy[1] = xport_gte_read_data(13);
    packed_xy[3] = xport_gte_read_data(14);
    poly->p[0].xy.xy = packed_xy[0];
    poly->p[1].xy.xy = packed_xy[1];
    poly->p[2].xy.xy = packed_xy[3];
    xport_gte_write_data(0, (uint16)vertices[2].vx | (uint32)(uint16)vertices[2].vy << 16);
    xport_gte_write_data(1, (uint16)vertices[2].vz);
    xport_gte_execute(0x180001);
    poly->p[0].attr = textures_get_spr_definition(154)->clut;
    page = textures_get_spr_definition(154)->page;
    mode = game_frame.blend_pages[2];
    poly->rgbc.r = 64;
    poly->rgbc.g = 64;
    poly->rgbc.b = 64;
    poly->p[1].attr = page | mode;
    poly->p[3].xy.xy = xport_gte_read_data(14);
    GEOMETRY_VERTEX points[4] = {
        {.val = vertices[0]},
        {.val = vertices[1]},
        {.val = vertices[3]},
        {.val = vertices[2]},
    };
    hd_record_shadow(packet, corners, points);
    game_frame.packet_cursor = packet + 40;
    AddPrim((game_frame.ordering_table + depth), packet);
}

uint32 billboards_align_ground_shadow(const uint32 *pos, uint32 size, GEOMETRY_VERTEX *rot, uint16 region, uint32 corners[4][4])
{
    FUNCTION_MARKER(0x8005178C, "SLES_007.30");
    sint16 local[4];
    uint32 i, x, z;
    local[0] = region;
    rot->axis[2] = 0;
    rot->axis[0] = 0;
    RotMatrix(&rot->val, &geometry_workspace.matrix);
    geometry_load_rot(0);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)size;
    geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, corners[0]);
    geometry_workspace.vertex.axis[0] = (uint16)size;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, corners[1]);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)(0 - size);
    geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, corners[2]);
    geometry_workspace.vertex.axis[0] = (uint16)(0 - size);
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, corners[3]);
    for (i = 0; i < 4; ++i)
    {
        uint32 *dst = corners[i];
        z = dst[2];
        dst[0] += pos[0];
        z += pos[2];
        x = dst[0];
        dst[2] = z;
        dst[1] = ground_get_height(x, z, (uint16 *)local);
    }
    rot->axis[0] = geometry_get_elevation_between(corners[2], corners[0]);
    rot->axis[2] = geometry_get_elevation_between(corners[1], corners[3]);
    return (sint32)(corners[0][1] + corners[1][1] + corners[2][1] + corners[3][1]) >> 2;
}

uint32 billboards_draw_rotated_spr(uint32 x, uint32 y, uint32 bucket, uint32 spr, uint32 angle, uint32 dir)
{
    FUNCTION_MARKER(0x80015364, "SLES_007.30");

    uint8 *packet;
    const SPRITE_DEFINITION *desc;
    sint32 width;
    sint32 height;
    uint8 u_span;
    sint32 v_span;
    sint32 result;
    uint32 top;
    uint32 left_shade;
    uint32 right_shade;
    uint16 clut;
    uint32 *ordering;
    sint16 edge[4] = {0};
    uint32 t[3];
    sint32 half_width;
    sint32 half_depth;

    display_check_packet_space(game_frame.packet_cursor, 80);
    packet = game_frame.packet_cursor;
    desc = textures_get_spr_definition(spr);
    width = desc->width;
    height = desc->height;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    edge[1] = 0;
    edge[2] = 0;
    game_frame.packet_cursor += 80;
    u_span = width - 1;
    v_span = height - 1;
    geometry_workspace.vertex.axis[1] = (uint16)angle;
    edge[0] = (sint16)((uint32)(width - 1) << 4);
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_rotate_short_vector(&geometry_workspace.matrix, edge, t);
    half_width = t[0];
    half_depth = t[2];
    half_width /= 32;
    half_depth /= 32;
    result = ((sint16)dir) * (uint32)half_width;
    top = y - v_span;
    if (result >= 0)
    {
        POLY_GT4 *poly = (void *)packet;
        poly->p[0].xy.x = x - half_width;
        poly->p[0].xy.y = top + (half_depth >> 3);
        poly->p[1].xy.x = x + half_width;
        poly->p[1].xy.y = top - (half_depth >> 3);
        poly->p[2].xy.x = x - half_width;
        poly->p[2].xy.y = y - (half_depth >> 3);
        poly->p[3].xy.x = x + half_width;
        poly->p[3].xy.y = y + (half_depth >> 3);
        poly->p[0].uv.u = (uint8)desc->u;
        poly->p[0].uv.v = (uint8)desc->v;
        poly->p[1].uv.u = (uint8)desc->u + u_span;
        poly->p[1].uv.v = (uint8)desc->v;
        poly->p[2].uv.u = (uint8)desc->u;
        poly->p[2].uv.v = (uint8)desc->v + v_span;
        poly->p[3].uv.u = (uint8)desc->u + u_span;
        poly->p[3].uv.v = (uint8)desc->v + v_span;
        left_shade = 128 - 4 * (uint16)half_depth;
        if ((left_shade & 0x8000) != 0)
            left_shade = 0;
        poly->p[0].rgbc.r = left_shade;
        poly->p[0].rgbc.g = left_shade;
        poly->p[0].rgbc.b = left_shade;
        poly->p[2].rgbc.r = left_shade;
        poly->p[2].rgbc.g = left_shade;
        poly->p[2].rgbc.b = left_shade;
        right_shade = 4 * (uint16)half_depth + 128;
        if ((sint16)right_shade >= 256)
            right_shade = 255;
        setPolyGT4(poly);
        poly->p[1].rgbc.r = right_shade;
        poly->p[1].rgbc.g = right_shade;
        poly->p[1].rgbc.b = right_shade;
        poly->p[3].rgbc.r = right_shade;
        poly->p[3].rgbc.g = right_shade;
        poly->p[3].rgbc.b = right_shade;
        poly->p[0].rgbc.code = 60;
        poly->p[1].attr = desc->page;
        clut = desc->clut;
        poly->p[0].rgbc.code &= 0xFC;
        poly->p[0].attr = clut;
        if ((sint32)bucket >= 2500)
            bucket = 2499;
        ordering = (game_frame.ordering_table + bucket);
        hd_record_flip(packet, desc, x, y, angle, width, height);
        AddPrim(ordering, packet);
        result = *ordering;
    }
    return result;
}

static uint32 billboards_project_enemy_support(void)
{
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    return xport_gte_read_data(14);
}

uint32 billboards_draw_sized(const uint32 *pos, uint32 tex, uint32 width, uint32 height, uint32 semitransparency, uint32 shade, uint32 depth_bias)
{
    GEOMETRY_VERTEX corners[4];
    const SPRITE_DEFINITION *desc;
    FUNCTION_MARKER(0x80015F54, "SLES_007.30");
    uint8 *packet;
    uint32 depth;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    if (geometry_workspace.vector.axis[2] > 39999 || geometry_workspace.vector.axis[0] + 20000 > 40000 || geometry_workspace.vector.axis[1] + 20000 > 40000)
        return 0;
    geometry_workspace.vector.axis[2] -= ((sint16)depth_bias);
    if ((sint32)geometry_workspace.vector.axis[2] < 32)
        geometry_workspace.vector.axis[2] = 32;
    desc = textures_get_spr_definition((uint16)tex);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    xport_gte_write_control(5, geometry_workspace.vector.axis[0]);
    xport_gte_write_control(6, geometry_workspace.vector.axis[1]);
    xport_gte_write_control(7, geometry_workspace.vector.axis[2]);
    geometry_workspace.vertex.axis[0] = (uint16)(-((sint16)width) / 2);
    geometry_workspace.vertex.axis[1] = (uint16)(0 - height);
    geometry_workspace.vertex.axis[2] = (uint16)0;
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    depth = billboards_project_enemy_support();
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = (uint16)semitransparency ? 46 : 44;
    poly->rgbc.r = shade;
    poly->rgbc.g = shade;
    poly->rgbc.b = shade;
    corners[0] = geometry_workspace.vertex;
    poly->p[0].xy.xy = depth;
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] + width);
    depth = billboards_project_enemy_support();
    poly->p[1].attr = desc->page;
    if ((uint16)semitransparency)
        poly->p[1].attr |= game_frame.blend_pages[(uint16)semitransparency - 1];
    corners[1] = geometry_workspace.vertex;
    poly->p[1].xy.xy = depth;
    geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + height);
    depth = billboards_project_enemy_support();
    poly->p[0].attr = desc->clut;
    corners[3] = geometry_workspace.vertex;
    poly->p[3].xy.xy = depth;
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] - width);
    depth = billboards_project_enemy_support();
    poly->p[0].uv.u = (uint8)desc->u;
    poly->p[0].uv.v = (uint8)desc->v;
    poly->p[1].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
    poly->p[1].uv.v = (uint8)desc->v;
    poly->p[2].uv.u = (uint8)desc->u;
    poly->p[2].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
    poly->p[3].uv.u = (uint8)desc->u + (uint8)desc->width - 1;
    poly->p[3].uv.v = (uint8)desc->v + (uint8)desc->height - 1;
    corners[2] = geometry_workspace.vertex;
    poly->p[2].xy.xy = depth;
    hd_set_billboard(pos, NULL);
    hd_record_quad(packet, pos, tex, corners);
    depth = (sint32)geometry_workspace.vector.axis[2] >> 4;
    if (depth - 1 < 2499)
    {
        AddPrim((game_frame.ordering_table + depth), packet);
    }
    return 1;
}

static uint32 billboards_project_gameplay_vertex(void)
{
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    return xport_gte_read_data(14);
}

uint32 billboards_draw_rotated(const uint32 *pos, uint32 tex, uint32 mode, SVECTOR *rot)
{
    GEOMETRY_VERTEX corners[4];
    const SPRITE_DEFINITION *item;
    FUNCTION_MARKER(0x80016F80, "SLES_007.30");
    uint32 depth;
    uint8 *packet;
    uint32 i, shift = mode & 31;
    sint32 sum;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    if (geometry_workspace.vector.axis[2] > 39999 || geometry_workspace.vector.axis[0] + 20000 > 40000 || geometry_workspace.vector.axis[1] + 20000 > 40000)
        return 0;
    if ((sint32)geometry_workspace.vector.axis[2] < 32)
        geometry_workspace.vector.axis[2] = 32;
    depth = (sint32)geometry_workspace.vector.axis[2] >> 4;
    if (depth - 16 >= 2484)
        return 0;
    item = textures_get_spr_definition((uint16)tex);
    RotMatrix(rot, &geometry_workspace.matrix);
    geometry_load_rot(0);
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(i + 5, geometry_workspace.vector.axis[i]);
    }
    geometry_workspace.vertex.axis[0] = (uint16)((0u - ((sint16)item->origin_x)) << shift);
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)((0u - ((sint16)item->origin_y)) << shift);
    i = billboards_project_gameplay_vertex();
    POLY_FT4 *poly = (void *)packet;
    for (uint32 channel = 0; channel < 3; ++channel)
    {
        sum = lighting.output[0][channel] + lighting.output[1][channel] + lighting.output[2][channel];
        ((uint8 *)&poly->rgbc)[channel] = (uint32)(sum < 0 ? sum + 3 : sum) >> 2;
    }
    setPolyFT4(poly);
    poly->rgbc.code = 0x2C;
    corners[0] = geometry_workspace.vertex;
    poly->p[0].xy.xy = i;
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] + ((uint32)(sint32)(sint16)item->width << shift));
    i = billboards_project_gameplay_vertex();
    poly->rgbc.code &= 0xFE;
    corners[1] = geometry_workspace.vertex;
    poly->p[1].xy.xy = i;
    geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + ((uint32)(sint32)(sint16)item->height << shift));
    i = billboards_project_gameplay_vertex();
    poly->p[1].attr = item->page;
    poly->p[0].attr = item->clut;
    corners[3] = geometry_workspace.vertex;
    poly->p[3].xy.xy = i;
    geometry_workspace.vertex.axis[0] = (uint16)(geometry_workspace.vertex.axis[0] - ((uint32)(sint32)(sint16)item->width << shift));
    i = billboards_project_gameplay_vertex();
    poly->p[0].uv.u = (uint8)item->u;
    poly->p[0].uv.v = (uint8)item->v;
    poly->p[1].uv.u = (uint8)item->u + (uint8)item->width - 1;
    poly->p[1].uv.v = (uint8)item->v;
    poly->p[2].uv.u = (uint8)item->u;
    poly->p[2].uv.v = (uint8)item->v + (uint8)item->height - 1;
    poly->p[3].uv.u = (uint8)item->u + (uint8)item->width - 1;
    poly->p[3].uv.v = (uint8)item->v + (uint8)item->height - 1;
    corners[2] = geometry_workspace.vertex;
    poly->p[2].xy.xy = i;
    hd_set_billboard(pos, rot);
    hd_record_quad(packet, pos, tex, corners);
    AddPrim((game_frame.ordering_table + depth), packet);
    return 1;
}

static uint32 billboards_project(void)
{
    xport_gte_write_data(0, geometry_workspace.vertex.packed[0]);
    xport_gte_write_data(1, geometry_workspace.vertex.packed[1]);
    xport_gte_execute(0x180001);
    return xport_gte_read_data(14);
}

uint32 billboards_draw_flipped(const uint32 *pos, uint32 tex, uint32 scale_shift, uint32 blend, uint32 shade, uint32 flip)
{
    GEOMETRY_VERTEX corners[4];
    const SPRITE_DEFINITION *metadata;
    FUNCTION_MARKER(0x800173DC, "SLES_007.30");
    uint8 *packet;
    uint32 x, width, depth;
    uint32 shift = scale_shift & 31;
    geometry_workspace.vector.axis[2] = pos[2] - game_camera.pos.uz;
    geometry_workspace.vector.axis[0] = pos[0] - game_camera.pos.ux;
    geometry_workspace.vector.axis[1] = pos[1] - game_camera.pos.uy;
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, geometry_workspace.vector.axis);
    depth = geometry_workspace.vector.axis[2];
    if (depth > 39999 || geometry_workspace.vector.axis[0] + 20000 > 40000 || geometry_workspace.vector.axis[1] + 20000 > 40000)
        return 0;
    if ((sint32)depth < 32)
        geometry_workspace.vector.axis[2] = 32;
    metadata = textures_get_spr_definition((uint16)tex);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    xport_gte_write_control(5, geometry_workspace.vector.axis[0]);
    xport_gte_write_control(6, geometry_workspace.vector.axis[1]);
    xport_gte_write_control(7, geometry_workspace.vector.axis[2]);
    display_check_packet_space(game_frame.packet_cursor, 40);
    packet = game_frame.packet_cursor;
    game_frame.packet_cursor = packet + 40;
    x = ((sint16)metadata->origin_x);
    if (!(uint16)flip)
        x = 0 - x;
    geometry_workspace.vertex.axis[0] = (uint16)(x << shift);
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)((0u - ((sint16)metadata->origin_y)) << shift);
    x = billboards_project();
    POLY_FT4 *poly = (void *)packet;
    setPolyFT4(poly);
    poly->rgbc.code = (uint16)blend ? 46 : 44;
    poly->rgbc.r = shade;
    poly->rgbc.g = shade;
    poly->rgbc.b = shade;
    corners[0] = geometry_workspace.vertex;
    poly->p[0].xy.xy = x;
    width = (uint32)(sint32)(sint16)metadata->width << shift;
    geometry_workspace.vertex.axis[0] = (uint16)((uint16)flip ? (uint32)geometry_workspace.vertex.axis[0] - width : (uint32)geometry_workspace.vertex.axis[0] + width);
    x = billboards_project();
    poly->p[1].attr = metadata->page;
    if ((uint16)blend)
        poly->p[1].attr = metadata->page | game_frame.blend_pages[(uint16)blend - 1];
    corners[1] = geometry_workspace.vertex;
    poly->p[1].xy.xy = x;
    geometry_workspace.vertex.axis[1] = (uint16)(geometry_workspace.vertex.axis[1] + ((uint32)(sint32)(sint16)metadata->height << shift));
    x = billboards_project();
    poly->p[0].attr = metadata->clut;
    corners[3] = geometry_workspace.vertex;
    poly->p[3].xy.xy = x;
    width = (uint32)(sint32)(sint16)metadata->width << shift;
    geometry_workspace.vertex.axis[0] = (uint16)((uint16)flip ? (uint32)geometry_workspace.vertex.axis[0] + width : (uint32)geometry_workspace.vertex.axis[0] - width);
    x = billboards_project();
    poly->p[0].uv.u = (uint8)metadata->u;
    poly->p[0].uv.v = (uint8)metadata->v;
    poly->p[1].uv.u = (uint8)metadata->u + (uint8)metadata->width - 1;
    poly->p[1].uv.v = (uint8)metadata->v;
    poly->p[2].uv.u = (uint8)metadata->u;
    poly->p[2].uv.v = (uint8)metadata->v + (uint8)metadata->height - 1;
    poly->p[3].uv.u = (uint8)metadata->u + (uint8)metadata->width - 1;
    poly->p[3].uv.v = (uint8)metadata->v + (uint8)metadata->height - 1;
    corners[2] = geometry_workspace.vertex;
    poly->p[2].xy.xy = x;
    hd_set_billboard(pos, NULL);
    hd_record_quad(packet, pos, tex, corners);
    depth = (sint32)geometry_workspace.vector.axis[2] >> 4;
    if (depth - 16 < 2484)
    {
        AddPrim((game_frame.ordering_table + depth), packet);
    }
    return 1;
}
