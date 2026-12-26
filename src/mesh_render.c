#include "mesh_render.h"
#include "hd.h"
#include "camera.h"
#include "display.h"
#include "geometry.h"
#include "lighting.h"
#include "models.h"

#include <stdlib.h>

void mesh_render_draw_lit(MESH *mesh)
{
    FUNCTION_MARKER(0x8001C4B8, "SLES_007.30");
    static const uint8 packet_sizes[8] = {20, 24, 28, 36, 32, 40, 32, 40};
    uint8 *packet = game_frame.packet_cursor;
    uint32 *ordering = game_frame.ordering_table;
    uint32 visible = mesh->visible, first = 1;
    hd_begin_model(mesh);
    do
    {
        MODEL_RESOURCE *geometry = mesh->model;
        mesh->flags &= 1;
        models_transform_mesh(mesh);
        if (geometry && visible)
        {
            uint32 depth = mesh->proj.uz, radius = geometry->radius;
            if ((sint32)(depth + radius) >= 129)
            {
                if ((sint32)(depth - radius) < 20000)
                {
                    if (mesh->flags)
                    {
                        if (!((uint16)models_is_mesh_outside_view(mesh, radius)))
                        {
                            const GEOMETRY_VERTEX *vertices = geometry->surface.vertices;
                            uint32 format;
                            if (first)
                            {
                                lighting_apply_scene_light(0);
                                first = 0;
                            }
                            mesh->flags |= 2;
                            SetRotMatrix(&lighting.directions);
                            models_rotate_mesh_columns(&mesh->matrix, &geometry_workspace.matrix);
                            geometry_load_rot(8);
                            camera_load_view_rot();
                            if (!mesh->hidden)
                            {
                                models_rotate_mesh_columns(&mesh->matrix, &geometry_workspace.matrix);
                                geometry_load_rot(0);
                            }
                            hd_set_mesh(mesh, NULL);
                            for (format = 0; format < 8; ++format)
                            {
                                const FACE_GROUP *grp = &geometry->surface.groups[format];
                                for (uint32 n = 0; n < grp->count; ++n)
                                {
                                    display_check_packet_space(packet, 52);
                                    uint32 *words = (uint32 *)packet;
                                    const MODEL_FACE *face = &grp->faces[n];
                                    uint32 bucket;
                                    uint32 accepted = 1;
                                    uint32 *ot;
                                    uint32 j;
                                    for (j = 0; j < 3; ++j)
                                    {
                                        models_load_mesh_vertex(&vertices[face->vertex[j]], j);
                                    }
                                    xport_gte_execute(0x280030);
                                    if (format == 4 || format == 6)
                                        words[3] = face->tex[0].packed;
                                    if (format == 5 || format == 7)
                                        words[9] = words[9] & 0xFFFF0000 | face->tex[2].attribute;
                                    if (format < 6)
                                    {
                                        xport_gte_execute(0x1400006);
                                        accepted = hd_front_face(mesh, (sint32)xport_gte_read_data(24), face, vertices, 3 + (format & 1));
                                    }
                                    if (accepted)
                                    {
                                        xport_gte_execute(0x158002D);
                                        bucket = (sint32)xport_gte_read_data(7) >> 2;
                                        if (bucket - 16 < 0x9B4)
                                        {
                                            words[2] = xport_gte_read_data(12);
                                            words[format < 2 ? 3 : 4] = xport_gte_read_data(13);
                                            words[format < 2 ? 4 : 6] = xport_gte_read_data(14);
                                            if (format == 1 || format == 3 || format == 5 || format == 7)
                                            {
                                                models_load_mesh_vertex(&vertices[face->vertex[3]], 0);
                                                xport_gte_execute(0x180001);
                                                if (format == 5 || format == 7)
                                                {
                                                    words[3] = face->tex[0].packed;
                                                    words[5] = face->tex[1].packed;
                                                }
                                                words[format == 1 ? 5 : 8] = xport_gte_read_data(14);
                                            }
                                            models_load_mesh_vertex(&geometry->normals[face->n], 0);
                                            xport_gte_write_data(6, face->color[0].packed);
                                            xport_gte_execute(0xE80413);
                                            if (format == 2 || format == 3)
                                            {
                                                words[1] = xport_gte_read_data(22);
                                                xport_gte_write_data(6, face->color[1].packed);
                                                xport_gte_execute(0xE80413);
                                                words[3] = xport_gte_read_data(22);
                                                if (format == 3)
                                                {
                                                    xport_gte_write_data(6, face->color[2].packed);
                                                    xport_gte_execute(0xE80413);
                                                    words[5] = xport_gte_read_data(22);
                                                }
                                                xport_gte_write_data(6, face->color[format == 2 ? 2 : 3].packed);
                                                xport_gte_execute(0xE80413);
                                            }
                                            if (format == 4 || format == 6)
                                            {
                                                words[5] = face->tex[1].packed;
                                                words[7] = face->tex[2].packed;
                                            }
                                            if (format == 5 || format == 7)
                                            {
                                                words[7] = words[7] & 0xFFFF0000 | face->tex[2].uv;
                                            }
                                            ot = ordering + bucket;
                                            setlen(packet, packet_sizes[format] / 4 - 1);
                                            AddPrim(ot, packet);
                                            words[format == 2 ? 5 : (format == 3 ? 7 : 1)] = xport_gte_read_data(22);
                                            hd_record_face(packet, mesh, face, vertices, 3 + (format & 1), format < 6);
                                            hd_shade_face(packet, face, geometry->normals, format, 0, 0);
                                            packet += packet_sizes[format];
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        mesh = mesh->next;
    } while (mesh);
    game_frame.packet_cursor = packet;
    hd_end_model(HD_FACE_LIT, NULL);
}

void mesh_render_draw_flash(MESH *mesh, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8001A7A8, "SLES_007.30");
    uint8 *packet = game_frame.packet_cursor;
    uint32 *ot = game_frame.ordering_table;
    uint32 depth, radius, axis, kind, i, quad;
    hd_begin_model(mesh);
    do
    {
        MODEL_RESOURCE *model = mesh->model;
        mesh->flags &= 1;
        models_position_child_mesh(mesh);
        models_project_mesh_pos(mesh);
        models_build_mesh_rot(mesh);
        models_rotate_child_mesh(mesh);

        if (model)
        {
            depth = mesh->proj.uz;
            radius = model->radius;
            if ((sint32)(depth + radius) >= 64)
            {
                if ((sint32)(depth - radius) < 20000)
                {
                    if (mesh->flags)
                    {
                        if (!((uint16)models_is_mesh_outside_view(mesh, radius)))
                        {
                            mesh->flags |= 2;
                            camera_load_view_rot();
                            if (!mesh->hidden)
                            {
                                models_rotate_mesh_columns(&mesh->matrix, &geometry_workspace.matrix);
                                geometry_load_rot(0);
                            }
                            for (axis = 0; axis < 3; ++axis)
                            {
                                xport_gte_write_control(5 + axis, mesh->proj.axis[axis]);
                            }
                            hd_set_mesh(mesh, NULL);
                            const GEOMETRY_VERTEX *vertices = model->surface.vertices;
                            for (kind = 0; kind < 8; ++kind)
                            {
                                const FACE_GROUP *grp = &model->surface.groups[kind];
                                for (i = 0; i < grp->count; ++i)
                                {
                                    display_check_packet_space(packet, 52);
                                    uint32 *words = (uint32 *)packet;
                                    const MODEL_FACE *face = &grp->faces[i];
                                    quad = kind & 1;
                                    for (axis = 0; axis < 3; ++axis)
                                    {
                                        models_load_mesh_vertex(&vertices[face->vertex[axis]], axis);
                                    }
                                    xport_gte_execute(0x280030);
                                    if (quad)
                                        setPolyF4((POLY_F4 *)packet);
                                    else
                                        setPolyF3((POLY_F3 *)packet);
                                    setRGB0((POLY_F3 *)packet, r, g, b);
                                    xport_gte_execute(0x1400006);
                                    if (hd_front_face(mesh, (sint32)xport_gte_read_data(24), face, vertices, 3 + quad))
                                    {
                                        xport_gte_execute(0x158002D);
                                        depth = (sint32)xport_gte_read_data(7) >> 2;
                                        if (depth - 16 < 0x9B4)
                                        {
                                            for (axis = 0; axis < 3; ++axis)
                                            {
                                                words[2 + axis] = xport_gte_read_data(12 + axis);
                                            }
                                            if (quad)
                                            {
                                                models_load_mesh_vertex(&vertices[face->vertex[3]], 0);
                                                xport_gte_execute(0x180001);
                                            }
                                            AddPrim((ot + depth), packet);
                                            if (quad)
                                                words[5] = xport_gte_read_data(14);
                                            hd_record_face(packet, mesh, face, vertices, 3 + quad, 1);
                                            packet += quad ? 24 : 20u;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        mesh = mesh->next;
    } while (mesh);
    game_frame.packet_cursor = packet;
    hd_end_model(HD_FACE_LIT, (uint8[]){(uint8)r, (uint8)g, (uint8)b});
}

uint32 mesh_render_shade_triangle(RGBC *color, const GEOMETRY_VERTEX *first, const GEOMETRY_VERTEX *second, const GEOMETRY_VERTEX *third)
{
    FUNCTION_MARKER(0x8002BB88, "SLES_007.30");
    uint32 center[3], channels[3], axis, slot, delta, sq, distance, product, result;
    sint32 sum;
    for (axis = 0; axis < 3; ++axis)
    {
        sum = (sint16)first->axis[axis] + (sint16)second->axis[axis] + (sint16)third->axis[axis];
        center[axis] = sum / 3 + lighting.object_pos[axis];
        channels[axis] = ((uint8 *)color)[axis];
    }
    for (slot = 0; slot < 4; ++slot)
    {
        const POINT_LIGHT *entry = &lighting.points[slot];
        if (!entry->active)
            continue;
        sq = 0;
        for (axis = 0; axis < 3; ++axis)
        {
            delta = (sint32)(center[axis] - entry->pos.axis[axis]) >> 4;
            geometry_workspace.vector.axis[axis] = delta;
            sq += delta * delta;
        }
        distance = SquareRoot0(sq);
        if ((sint32)distance >= 256)
            continue;
        for (axis = 0; axis < 3; ++axis)
        {
            product = entry->color[axis] * (256 - distance);
            if ((sint32)product < 0)
                product += 255;
            channels[axis] += (sint32)product >> 8;
        }
    }
    result = (uint16)channels[2] < 256;
    for (axis = 0; axis < 3; ++axis)
    {
        ((uint8 *)color)[axis] = (uint16)channels[axis] >= 256 ? 255 : channels[axis];
    }
    return result;
}

void mesh_render_apply_boosted_light_colors(void)
{
    FUNCTION_MARKER(0x8001B69C, "SLES_007.30");
    uint32 column;
    sint32 r, g, b;
    for (column = 0; column < 3; ++column)
    {
        r = (sint16)(lighting.bias[0] + 160);
        g = (sint16)(lighting.bias[1] + 160);
        b = (sint16)(lighting.bias[2] + 160);
        if (r < 0)
            r = 0;
        if (g < 0)
            g = 0;
        if (b < 0)
            b = 0;
        if (r >= 256)
            r = 255;
        if (g >= 256)
            g = 255;
        if (b >= 256)
            b = 255;
        lighting.colors.m[0][column] = (sint16)(4 * r);
        lighting.colors.m[1][column] = (sint16)(4 * g);
        lighting.colors.m[2][column] = (sint16)(4 * b);
    }
    SetColorMatrix(&lighting.colors);
}

static void mesh_render_link_vertex_lit_packet(uint8 *packet, uint32 *tag, uint32 words)
{
    setlen(packet, words);
    AddPrim(tag, packet);
}

static void mesh_render_draw_vertex_lit_faces(const MESH *owner, const MODEL_RESOURCE *model, uint32 depth_bias)
{
    FUNCTION_MARKER(0x8005A7FC, "SLES_007.30");
    const GEOMETRY_VERTEX *vertices = model->surface.vertices, *normals = model->normals;
    uint8 *packet = game_frame.packet_cursor;
    uint32 *ordering = game_frame.ordering_table;
    hd_set_mesh(owner, NULL);
    for (uint32 category = 0; category < 6; ++category)
    {
        const FACE_GROUP *grp = &model->surface.groups[category];
        if (!grp->count)
            continue;
        if (category == 0)
            xport_gte_write_data(6, 0x30969696);
        if (category == 1)
            xport_gte_write_data(6, 0x38969696);
        if (category == 4)
            xport_gte_write_data(6, 0x34969696);
        if (category == 5)
            xport_gte_write_data(6, 0x3C969696);
        for (uint32 n = 0; n < grp->count; ++n)
        {
            display_check_packet_space(packet, 52);
            uint32 *words = (uint32 *)packet;
            const MODEL_FACE *face = &grp->faces[n];
            const uint16 *idx = face->vertex;
            uint32 n_words[4], xy[3], colors[3], i;
            uint32 *tag;
            uint32 uv2, uv3, uv4;
            uint32 fourth_xy, fourth_color, vertex0, vertex1, normal0, normal1, color;
            uint32 triangle = category == 0 || category == 2 || category == 4;
            sint64 depth_sum;
            for (i = 0; i < 3; ++i)
            {
                models_load_mesh_vertex(&vertices[idx[i]], i);
            }
            xport_gte_execute(0x280030);
            if (category < 4)
            {
                n_words[0] = normals[idx[0]].packed[0];
                n_words[1] = normals[idx[0]].packed[1];
                if (category < 2)
                {
                    n_words[2] = normals[idx[1]].packed[0];
                    n_words[3] = normals[idx[1]].packed[1];
                }
                else
                    color = face->color[0].packed;
            }
            else
            {
                uv2 = face->tex[1].packed;
                if (category == 4)
                    uv3 = (sint16)face->tex[2].uv;
                words[3] = face->tex[0].packed;
                words[6] = uv2;
            }
            xport_gte_execute(0x1400006);
            if (category == 4)
                words[9] = words[9] & 0xFFFF0000 | (uint16)uv3;
            if (category == 5)
                n_words[0] = normals[idx[0]].packed[0];
            if (!hd_front_face(owner, (sint32)xport_gte_read_data(24), face, vertices, 3 + (category & 1)))
                continue;
            xport_gte_execute(0x158002D);
            if (category == 5)
                n_words[1] = normals[idx[0]].packed[1];
            depth_sum = (sint64)(sint32)xport_gte_read_data(7) + (sint32)depth_bias;
            if (depth_sum < INT32_MIN || depth_sum > INT32_MAX)
                abort();
            if ((sint32)(uint32)depth_sum < 67 || (sint32)((uint32)depth_sum & ~3) >= 10000)
                continue;
            tag = ordering + ((uint32)depth_sum >> 2);
            if (category < 2 || category >= 4)
            {
                for (i = 0; i < 3; ++i)
                {
                    words[category < 2 ? 2 + 2 * i : 2 + 3 * i] = xport_gte_read_data(12 + i);
                }
                if (category == 4)
                {
                    for (i = 0; i < 4; ++i)
                    {
                        xport_gte_write_data(i, normals[idx[i / 2]].packed[i & 1]);
                    }
                }
                else
                {
                    xport_gte_write_data(0, n_words[0]);
                    xport_gte_write_data(1, n_words[1]);
                    if (category == 5)
                    {
                        xport_gte_write_data(2, normals[idx[1]].packed[0]);
                        xport_gte_write_data(3, normals[idx[1]].packed[1]);
                    }
                    else
                    {
                        xport_gte_write_data(2, n_words[2]);
                        xport_gte_write_data(3, n_words[3]);
                    }
                }
                xport_gte_write_data(4, normals[idx[2]].packed[0]);
                xport_gte_write_data(5, normals[idx[2]].packed[1]);
                xport_gte_execute(0xF80416);
                if (category == 0 || category == 4)
                {
                    mesh_render_link_vertex_lit_packet(packet, tag, category == 0 ? 6 : 9);
                    for (i = 0; i < 3; ++i)
                    {
                        words[category == 0 ? 1 + 2 * i : 1 + 3 * i] = xport_gte_read_data(20 + i);
                    }
                }
                else if (category == 1)
                {
                    for (i = 0; i < 3; ++i)
                    {
                        words[1 + 2 * i] = xport_gte_read_data(20 + i);
                    }
                    xport_gte_write_data(0, vertices[idx[3]].packed[0]);
                    xport_gte_write_data(1, vertices[idx[3]].packed[1]);
                    xport_gte_execute(0x180001);
                    words[8] = xport_gte_read_data(14);
                    xport_gte_write_data(0, normals[idx[3]].packed[0]);
                    xport_gte_write_data(1, normals[idx[3]].packed[1]);
                    xport_gte_execute(0xE80413);
                    mesh_render_link_vertex_lit_packet(packet, tag, 8);
                    words[7] = xport_gte_read_data(22);
                }
                else
                {
                    uv4 = face->tex[2].packed;
                    words[9] = words[9] & 0xFFFF0000 | (uint16)uv4;
                    words[12] = words[12] & 0xFFFF0000 | (uint16)(uv4 >> 16);
                    vertex1 = vertices[idx[3]].packed[1];
                    vertex0 = vertices[idx[3]].packed[0];
                    for (i = 0; i < 3; ++i)
                    {
                        colors[i] = xport_gte_read_data(20 + i);
                    }
                    xport_gte_write_data(0, vertex0);
                    xport_gte_write_data(1, vertex1);
                    xport_gte_execute(0x180001);
                    for (i = 0; i < 3; ++i)
                    {
                        words[1 + 3 * i] = colors[i];
                    }
                    normal1 = normals[idx[3]].packed[1];
                    normal0 = normals[idx[3]].packed[0];
                    fourth_xy = xport_gte_read_data(14);
                    xport_gte_write_data(0, normal0);
                    xport_gte_write_data(1, normal1);
                    xport_gte_execute(0xE80413);
                    words[11] = fourth_xy;
                    mesh_render_link_vertex_lit_packet(packet, tag, 12);
                    words[10] = xport_gte_read_data(22);
                }
            }
            else
            {
                for (i = 0; i < 3; ++i)
                {
                    xy[i] = xport_gte_read_data(12 + i);
                }
                xport_gte_write_data(0, n_words[0]);
                xport_gte_write_data(1, n_words[1]);
                xport_gte_write_data(6, color);
                xport_gte_execute(0xE80413);
                for (i = 0; i < 3; ++i)
                {
                    words[2 + 2 * i] = xy[i];
                }
                for (i = 1; i < 3; ++i)
                {
                    normal0 = normals[idx[i]].packed[0];
                    normal1 = normals[idx[i]].packed[1];
                    color = face->color[i].packed;
                    fourth_color = xport_gte_read_data(22);
                    xport_gte_write_data(0, normal0);
                    xport_gte_write_data(1, normal1);
                    xport_gte_write_data(6, color);
                    xport_gte_execute(0xE80413);
                    words[1 + 2 * (i - 1)] = fourth_color;
                }
                if (category == 2)
                {
                    mesh_render_link_vertex_lit_packet(packet, tag, 6);
                    words[5] = xport_gte_read_data(22);
                }
                else
                {
                    vertex0 = vertices[idx[3]].packed[0];
                    vertex1 = vertices[idx[3]].packed[1];
                    fourth_color = xport_gte_read_data(22);
                    xport_gte_write_data(0, vertex0);
                    xport_gte_write_data(1, vertex1);
                    xport_gte_execute(0x180001);
                    words[5] = fourth_color;
                    normal1 = normals[idx[3]].packed[1];
                    normal0 = normals[idx[3]].packed[0];
                    color = face->color[3].packed;
                    fourth_xy = xport_gte_read_data(14);
                    xport_gte_write_data(0, normal0);
                    xport_gte_write_data(1, normal1);
                    xport_gte_write_data(6, color);
                    xport_gte_execute(0xE80413);
                    words[8] = fourth_xy;
                    mesh_render_link_vertex_lit_packet(packet, tag, 8);
                    words[7] = xport_gte_read_data(22);
                }
            }
            hd_record_face(packet, owner, face, vertices, triangle ? 3 : 4, 1);
            hd_shade_face(packet, face, normals, category, 1, 0);
            packet += category >= 4 ? 52 : triangle ? 28 : 36;
        }
    }
    game_frame.packet_cursor = packet;
}

void mesh_render_draw_vertex_lit(MESH *object)
{
    FUNCTION_MARKER(0x8001DEB0, "SLES_007.30");
    uint32 once = 1, visible = object->visible, radius;
    hd_begin_model(object);
    do
    {
        MODEL_RESOURCE *geometry = object->model;
        object->flags &= 1;
        models_transform_mesh(object);
        if (geometry && visible)
        {
            radius = geometry->radius;
            uint32 result = object->proj.uz - radius;
            if ((sint32)(object->proj.uz + radius) >= 129)
            {
                result = (sint32)result < 20000;
                if (result)
                {
                    result = object->flags;
                    if (result)
                    {
                        uint32 clip = models_is_mesh_outside_view(object, radius) & 0xFFFF;
                        result = once;
                        if (!clip)
                        {
                            if (once)
                            {
                                lighting_apply_scene_light(0);
                                once = 0;
                            }
                            object->flags |= 2;
                            SetRotMatrix(&lighting.directions);
                            models_rotate_mesh_columns(&object->matrix, &geometry_workspace.matrix);
                            geometry_load_rot(8);
                            camera_load_view_rot();
                            if (!object->hidden)
                            {
                                models_rotate_mesh_columns(&object->matrix, &geometry_workspace.matrix);
                                geometry_load_rot(0);
                            }
                            mesh_render_draw_vertex_lit_faces(object, geometry, object->depth_bias);
                        }
                    }
                }
            }
        }
        object = object->next;
    } while (object);
    hd_end_model(HD_VERTEX_LIT, NULL);
}

void mesh_render_draw_scaled_blend(MESH *mesh, uint32 blend, uint32 xscale, uint32 yscale, uint32 zscale, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8001D684, "SLES_007.30");
    uint8 *packet = game_frame.packet_cursor;
    uint32 *ordering = game_frame.ordering_table;
    uint32 page = game_frame.blend_pages[(uint16)blend], visible = mesh->visible;
    uint32 i;
    sint32 result;
    uint32 radius;
    uint32 slot;
    uint32 link;
    do
    {
        MODEL_RESOURCE *model = mesh->model;
        mesh->flags &= 1;
        models_transform_mesh(mesh);
        if (model && visible)
        {
            radius = model->radius;
            result = mesh->proj.uz - radius;
            if ((sint32)(mesh->proj.uz + radius) >= 129)
            {
                if (result < 20000)
                {
                    if (mesh->flags)
                    {
                        if (!((uint16)models_is_mesh_outside_view(mesh, radius)))
                        {
                            mesh->flags |= 2;
                            camera_load_view_rot();
                            if (!mesh->hidden)
                            {
                                models_rotate_mesh_columns(&mesh->matrix, &geometry_workspace.matrix);
                                geometry_workspace.vector.axis[0] = xscale;
                                geometry_workspace.vector.axis[1] = yscale;
                                geometry_workspace.vector.axis[2] = zscale;
                                ScaleMatrix(&geometry_workspace.matrix, &geometry_workspace.vector.val);
                                geometry_load_rot(0);
                            }
                            hd_set_mesh(mesh, (uint32[]){xscale, yscale, zscale});
                            const MODEL_SURFACE *surface = &model->surface;
                            if (!surface->groups[0].count && !surface->groups[1].count && !surface->groups[2].count && !surface->groups[3].count)
                            {
                                for (uint32 n = 0; n < surface->groups[4].count; ++n)
                                {
                                    display_check_packet_space(packet, 52);
                                    uint32 *words = (uint32 *)packet;
                                    const MODEL_FACE *face = &surface->groups[4].faces[n];
                                    models_project_face_triangle(surface, face);
                                    words[3] = face->tex[0].packed;
                                    xport_gte_execute(0x1400006);
                                    if (hd_front_face(mesh, (sint32)xport_gte_read_data(24), face, surface->vertices, 3))
                                    {
                                        xport_gte_execute(0x158002D);
                                        slot = (sint32)xport_gte_read_data(7) >> 2;
                                        if (slot - 16 < 0x9B4)
                                        {
                                            for (i = 0; i < 3; ++i)
                                            {
                                                words[2 + 2 * i] = xport_gte_read_data(12 + i);
                                            }
                                            words[1] = face->color[0].packed;
                                            words[5] = face->tex[1].packed;
                                            link = face->tex[2].packed;
                                            packet[4] = r;
                                            packet[5] = g;
                                            packet[6] = b;
                                            packet[7] |= 2;
                                            words[7] = link;
                                            words[5] = words[5] & 0xFFFF | (page | words[5] >> 16) << 16;

                                            setlen(packet, 7);
                                            hd_record_face(packet, mesh, face, surface->vertices, 3, 1);
                                            AddPrim(ordering + slot, packet);
                                            packet += 32;
                                        }
                                    }
                                }
                                for (uint32 n = 0; n < surface->groups[5].count; ++n)
                                {
                                    display_check_packet_space(packet, 52);
                                    uint32 *words = (uint32 *)packet;
                                    const MODEL_FACE *face = &surface->groups[5].faces[n];
                                    models_project_face_triangle(surface, face);
                                    words[9] = words[9] & 0xFFFF0000 | face->tex[2].attribute;
                                    xport_gte_execute(0x1400006);
                                    if (hd_front_face(mesh, (sint32)xport_gte_read_data(24), face, surface->vertices, 4))
                                    {
                                        xport_gte_execute(0x158002D);
                                        slot = (sint32)xport_gte_read_data(7) >> 2;
                                        if (slot - 16 < 0x9B4)
                                        {
                                            for (i = 0; i < 3; ++i)
                                            {
                                                words[2 + 2 * i] = xport_gte_read_data(12 + i);
                                            }
                                            models_load_mesh_vertex(&surface->vertices[face->vertex[3]], 0);
                                            xport_gte_execute(0x180001);
                                            words[1] = face->color[0].packed;
                                            words[3] = face->tex[0].packed;
                                            words[5] = face->tex[1].packed;
                                            words[8] = xport_gte_read_data(14);
                                            packet[4] = r;
                                            packet[5] = g;
                                            packet[6] = b;
                                            words[7] = words[7] & 0xFFFF0000 | face->tex[2].uv;
                                            words[5] = words[5] & 0xFFFF | (page | words[5] >> 16) << 16;
                                            packet[7] |= 2;

                                            setlen(packet, 9);
                                            hd_record_face(packet, mesh, face, surface->vertices, 4, 1);
                                            AddPrim(ordering + slot, packet);
                                            packet += 40;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        mesh = mesh->next;
    } while (mesh);
    game_frame.packet_cursor = packet;
}

static void mesh_render_apply_offset_light(uint32 color)
{
    xport_gte_write_data(6, color);
    xport_gte_execute(0xE80413);
}

static void mesh_render_link_offset(uint8 *packet, uint32 *slot, uint32 size)
{
    setlen(packet, size / 4 - 1);
    AddPrim(slot, packet);
}

static void mesh_render_draw_offset_polygon_groups(const MESH *owner, const MODEL_RESOURCE *model, uint8 **packet_cursor, uint32 *ordering, sint32 limit, uint32 lit)
{
    static const uint32 packet_sizes[6] = {20, 24, 28, 36, 32, 40};
    const GEOMETRY_VERTEX *vertices = model->surface.vertices;
    uint8 *packet = *packet_cursor;
    uint32 kind, i, stride, color_count;
    sint32 depth;
    hd_set_mesh(owner, NULL);
    for (kind = 0; kind < 6; ++kind)
    {
        const FACE_GROUP *grp = &model->surface.groups[kind];
        for (uint32 n = 0; n < grp->count; ++n)
        {
            display_check_packet_space(packet, 52);
            uint32 *words = (uint32 *)packet;
            const MODEL_FACE *face = &grp->faces[n];
            for (i = 0; i < 3; ++i)
            {
                models_load_mesh_vertex(&vertices[face->vertex[i]], i);
            }
            xport_gte_execute(0x280030);
            if (!lit && kind < 4)
                words[1] = face->color[0].packed;
            if (kind == 4)
                words[3] = kind < 4 ? face->color[1].packed : face->tex[0].packed;
            if (kind == 5)
                words[9] = words[9] & 0xFFFF0000 | face->tex[2].attribute;
            xport_gte_execute(0x1400006);
            if (hd_front_face(owner, (sint32)xport_gte_read_data(24), face, vertices, 3 + (kind & 1)))
            {
                xport_gte_execute(0x158002D);
                depth = (sint32)xport_gte_read_data(7) >> 2;
                if (depth >= 16 && depth < limit)
                {
                    stride = kind < 2 ? 4 : 8;
                    words[2] = xport_gte_read_data(12);
                    words[(8 + stride) / 4] = xport_gte_read_data(13);
                    words[(8 + 2 * stride) / 4] = xport_gte_read_data(14);
                    if (kind == 1 || kind == 3 || kind == 5)
                    {
                        models_load_mesh_vertex(&vertices[face->vertex[3]], 0);
                        xport_gte_execute(0x180001);
                        if (!lit && kind == 3)
                            words[3] = kind < 4 ? face->color[1].packed : face->tex[0].packed;
                        if (kind == 5)
                        {
                            if (!lit)
                                words[1] = face->color[0].packed;
                            words[3] = kind < 4 ? face->color[1].packed : face->tex[0].packed;
                            words[5] = kind < 4 ? face->color[2].packed : face->tex[1].packed;
                            if (!lit)
                                words[7] = words[7] & 0xFFFF0000 | face->tex[2].uv;
                        }
                        words[(8 + 3 * stride) / 4] = xport_gte_read_data(14);
                    }
                    if (lit)
                    {
                        models_load_mesh_vertex(&model->normals[face->n], 0);
                        mesh_render_apply_offset_light(face->color[0].packed);
                        if (kind == 2 || kind == 3)
                        {
                            color_count = kind == 2 ? 3 : 4;
                            for (i = 1; i < color_count; ++i)
                            {
                                words[1 + 2 * (i - 1)] = xport_gte_read_data(22);
                                mesh_render_apply_offset_light(face->color[i].packed);
                            }
                        }
                        if (kind == 4)
                        {
                            words[5] = kind < 4 ? face->color[2].packed : face->tex[1].packed;
                            words[7] = kind < 4 ? face->color[3].packed : face->tex[2].packed;
                        }
                        if (kind == 5)
                            words[7] = words[7] & 0xFFFF0000 | face->tex[2].uv;
                    }
                    else
                    {
                        if (kind == 2)
                        {
                            words[3] = kind < 4 ? face->color[1].packed : face->tex[0].packed;
                            words[5] = kind < 4 ? face->color[2].packed : face->tex[1].packed;
                        }
                        if (kind == 3)
                        {
                            words[5] = kind < 4 ? face->color[2].packed : face->tex[1].packed;
                            words[7] = kind < 4 ? face->color[3].packed : face->tex[2].packed;
                        }
                        if (kind == 4)
                        {
                            words[1] = face->color[0].packed;
                            words[5] = kind < 4 ? face->color[2].packed : face->tex[1].packed;
                            words[7] = kind < 4 ? face->color[3].packed : face->tex[2].packed;
                        }
                    }
                    mesh_render_link_offset(packet, ordering + (uint32)depth, packet_sizes[kind]);
                    if (lit)
                        words[kind == 2 ? 5 : kind == 3 ? 7 : 1] = xport_gte_read_data(22);
                    hd_record_face(packet, owner, face, vertices, 3 + (kind & 1), 1);
                    if (lit)
                        hd_shade_face(packet, face, model->normals, kind, 0, 0);
                    packet += packet_sizes[kind];
                }
            }
        }
    }
    *packet_cursor = packet;
}

static void mesh_render_draw_offset_meshes(MESH *mesh, uint32 offset, uint32 lit)
{
    uint32 visible = mesh->visible;
    uint32 *ordering = game_frame.ordering_table + offset;
    uint8 *packet = game_frame.packet_cursor;
    uint32 first_light = 1, radius, result, clip;
    hd_begin_model(mesh);
    do
    {
        MODEL_RESOURCE *model = mesh->model;
        mesh->flags &= 1;
        models_transform_mesh(mesh);
        if (model && visible)
        {
            radius = model->radius;
            result = lit ? mesh->proj.uz - radius : (sint32)(mesh->proj.uz + radius) < 129;
            if ((sint32)(mesh->proj.uz + radius) >= 129)
            {
                result = lit ? (sint32)(mesh->proj.uz - radius) < 20000 : (sint32)(mesh->proj.uz - radius) > 39999;
                if (lit ? result : !result)
                {
                    if (mesh->flags)
                    {
                        clip = models_is_mesh_outside_view(mesh, radius);
                        result = lit ? first_light : clip;
                        if (!clip)
                        {
                            if (lit && first_light)
                            {
                                lighting_apply_scene_light(0);
                                first_light = 0;
                            }
                            mesh->flags |= 2;
                            if (lit)
                            {
                                SetRotMatrix(&lighting.directions);
                                models_rotate_mesh_columns(&mesh->matrix, &geometry_workspace.matrix);
                                geometry_load_rot(8);
                            }
                            camera_load_view_rot();
                            if (!mesh->hidden)
                            {
                                models_rotate_mesh_columns(&mesh->matrix, &geometry_workspace.matrix);
                                geometry_load_rot(0);
                            }
                            mesh_render_draw_offset_polygon_groups(mesh, model, &packet, ordering, 2500 - offset, lit);
                        }
                    }
                }
            }
        }
        mesh = mesh->next;
    } while (mesh);
    game_frame.packet_cursor = packet;
    hd_end_model(lit ? HD_OFFSET_LIT : HD_UNLIT, NULL);
}

void mesh_render_draw_lit_offset(MESH *mesh, uint32 offset)
{
    FUNCTION_MARKER(0x8002D4F4, "SLES_007.30");
    mesh_render_draw_offset_meshes(mesh, offset, 1);
}

void mesh_render_draw_flat_offset(MESH *mesh, uint32 offset)
{
    FUNCTION_MARKER(0x8002E410, "SLES_007.30");
    mesh_render_draw_offset_meshes(mesh, offset, 0);
}
