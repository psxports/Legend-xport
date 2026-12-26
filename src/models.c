#include "models.h"
#include "hd.h"
#include "archive.h"
#include "audio.h"
#include "camera.h"
#include "collision.h"
#include "display.h"
#include "geometry.h"
#include "scenery.h"
#include "startup.h"
#include "textures.h"

#include <stdlib.h>
#include <string.h>

typedef struct NORMAL_SUM
{
    uint32 val[3], count;
} NORMAL_SUM;

typedef struct MORPH_TARGET
{
    uint16 count;
    GEOMETRY_VERTEX *offsets, *base;
    float (*render)[6];
} MORPH_TARGET;

static MODEL_RESOURCE models[512];
static MORPH_TARGET morphs[2];

MODEL_RESOURCE *models_get_res(uint32 slot)
{
    if (slot >= 512)
        abort();
    return &models[slot];
}

void models_release(uint32 slot)
{
    FUNCTION_MARKER(0x80018CFC, "SLES_007.30");
    MODEL_RESOURCE *model = models_get_res((uint16)slot);
    free(model->render_vertices);
    model->render_vertices = NULL;
    free(model->surface.vertices);
    model->surface.vertices = NULL;
    free(model->normals);
    model->normals = NULL;
    model->n_count = 0;
    for (uint32 i = 0; i < 8; ++i)
    {
        free(model->surface.groups[i].faces);
        model->surface.groups[i].faces = NULL;
        model->surface.groups[i].count = 0;
    }
    model->loaded = 0;
}

uint32 models_release_all(void)
{
    FUNCTION_MARKER(0x80018DAC, "SLES_007.30");
    for (uint32 i = 0; i < 512; ++i)
    {
        models_release(i);
    }
    return 0;
}

uint32 models_release_morphs(void)
{
    FUNCTION_MARKER(0x80018DEC, "SLES_007.30");
    for (uint32 i = 0; i < 2; ++i)
    {
        free(morphs[i].offsets);
        free(morphs[i].base);
        free(morphs[i].render);
    }
    memset(morphs, 0, sizeof(morphs));
    return 2;
}

uint32 models_init(void)
{
    FUNCTION_MARKER(0x80018C78, "SLES_007.30");
    memset(models, 0, sizeof(models));
    memset(morphs, 0, sizeof(morphs));
    return 0;
}

static void models_accumulate_normal(NORMAL_SUM *sum, const GEOMETRY_VERTEX *n)
{
    FUNCTION_MARKER(0x80018FA0, "SLES_007.30");
    for (uint32 i = 0; i < 3; ++i)
    {
        sum->val[i] += ((sint16)n->axis[i]);
    }
    ++sum->count;
}

static void models_generate_vertex_normals(MODEL_RESOURCE *model)
{
    FUNCTION_MARKER(0x80019000, "SLES_007.30");
    uint32 count = model->surface.vertex_count;
    NORMAL_SUM *sums = calloc(count, sizeof(NORMAL_SUM));
    if (!sums)
        abort();
    for (uint32 type = 0; type < 8; ++type)
    {
        FACE_GROUP *grp = &model->surface.groups[type];
        for (uint32 i = 0; i < grp->count; ++i)
        {
            MODEL_FACE *face = &grp->faces[i];
            if (face->n >= model->n_count)
                abort();
            for (uint32 j = 0; j < 3 + (type & 1); ++j)
            {
                models_accumulate_normal(&sums[face->vertex[j]], &model->normals[face->n]);
            }
            if (type < 2)
                face->color[0].code = type ? 56 : 48;
            if (type >= 4)
            {
                face->color[0].code = (type & 1) ? 60 : 52;
                face->color[0].r = face->color[0].g = face->color[0].b = 150;
            }
        }
    }
    for (uint32 i = 0; i < count; ++i)
    {
        if (sums[i].count)
        {
            for (uint32 j = 0; j < 3; ++j)
            {
                sums[i].val[j] = (sint32)sums[i].val[j] / (sint32)sums[i].count;
            }
        }
    }
    free(model->normals);
    model->n_count = count;
    model->normals = calloc(count, sizeof(GEOMETRY_VERTEX));
    if (!model->normals)
        abort();
    for (uint32 i = 0; i < count; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            model->normals[i].axis[j] = (uint16)sums[i].val[j];
        }
    }
    free(sums);
}

void models_load(uint32 image, uint32 slot, uint32 xscale, uint32 yscale, uint32 zscale, uint32 mode)
{
    FUNCTION_MARKER(0x80019BD4, "SLES_007.30");
    uint16 texs[64], tex_count, unexpected, vertex_count, n_count, ignored;
    uint32 scales[3] = {xscale, yscale, zscale}, bytes, radius = 0;
    MODEL_RESOURCE *model = models_get_res((uint16)slot);
    MODEL_SURFACE *surface = &model->surface;
    mode = (uint16)mode;
    if (model->loaded || (sint32)archive_select_res((uint16)image) < 0)
        return;
    archive_read_res(&tex_count, 2);
    if (tex_count > 64)
        abort();
    if (tex_count)
        archive_read_res(texs, 2 * tex_count);
    archive_read_res(&unexpected, 2);
    if (unexpected)
    {
        archive_finish_res_read();
        return;
    }
    for (uint32 i = 0; i < tex_count; ++i)
    {
        texs[i] = (uint16)textures_register_tex(texs[i], 0xFFFF);
    }
    archive_read_res(&vertex_count, 2);
    surface->vertices = calloc(vertex_count, sizeof(GEOMETRY_VERTEX));
    if (!surface->vertices)
    {
        archive_finish_res_read();
        return;
    }
    geometry_workspace.vertex.axis[0] = 0;
    geometry_workspace.vertex.axis[1] = 0;
    geometry_workspace.vertex.axis[2] = 2048;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    SetRotMatrix(&geometry_workspace.matrix);
    model->render_vertices = calloc(vertex_count, sizeof(*model->render_vertices));
    if (vertex_count && !model->render_vertices)
        abort();
    archive_read_res(surface->vertices, 8 * vertex_count);
    for (uint32 i = 0; i < vertex_count; ++i)
    {
        GEOMETRY_VERTEX *vertex = &surface->vertices[i];
        sint32 products[3];
        geometry_rotate_clamped_vector(vertex, geometry_workspace.vector.axis);
        for (uint32 j = 0; j < 3; ++j)
        {
            products[j] = scales[j] * geometry_workspace.vector.axis[j];
            model->render_vertices[i][j] = (j == 0 ? -1.0f : 1.0f) * products[j] / 128.0f;
        }
        for (uint32 j = 0; j < 3; ++j)
        {
            geometry_workspace.vector.axis[j] = products[j];
        }
        for (uint32 j = 0; j < 3; ++j)
        {
            geometry_workspace.vector.axis[j] = products[j] / 128;
        }
        vertex->axis[0] = (uint16)(0 - geometry_workspace.vector.axis[0]);
        vertex->axis[1] = (uint16)geometry_workspace.vector.axis[1];
        vertex->axis[2] = (uint16)geometry_workspace.vector.axis[2];
        for (uint32 j = 0; j < 3; ++j)
        {
            sint32 component = (sint16)vertex->axis[j];
            uint32 mag = (component < 0 ? -component : component);
            if (radius < mag)
                radius = mag;
        }
    }
    archive_read_res(&n_count, 2);
    if (mode)
    {
        model->n_count = n_count;
        model->normals = calloc(n_count, sizeof(GEOMETRY_VERTEX));
        if (!model->normals)
            abort();
        archive_read_res(model->normals, 8 * n_count);
        for (uint32 i = 0; i < n_count; ++i)
        {
            GEOMETRY_VERTEX *n = &model->normals[i];
            geometry_rotate_clamped_vector(n, geometry_workspace.vector.axis);
            n->axis[0] = (uint16)(0 - 4 * geometry_workspace.vector.axis[0]);
            n->axis[1] = (uint16)(4 * geometry_workspace.vector.axis[1]);
            n->axis[2] = (uint16)(4 * geometry_workspace.vector.axis[2]);
        }
    }
    else if ((uint16)(8 * n_count))
        archive_skip_res_bytes((uint16)(8 * n_count));
    archive_read_res(&ignored, 2);
    archive_read_res(&bytes, 4);
    if (bytes > archive_get_res_size((uint16)image))
        abort();
    uint8 *data = malloc(bytes);
    if (!data)
        abort();
    archive_read_res(data, bytes);
    archive_finish_res_read();
    model->radius = radius;
    model->center_count = 0;
    surface->vertex_count = vertex_count;
    scenery_decode_faces(surface, data, bytes, texs, tex_count, 0);
    free(data);
    model->loaded = 1;
    if (mode == 2)
        models_generate_vertex_normals(model);
}

uint32 models_load_morph(uint32 image, uint32 slot, uint32 src, uint32 xscale, uint32 yscale, uint32 zscale)
{
    FUNCTION_MARKER(0x8001F44C, "SLES_007.30");
    if ((uint16)slot >= 2)
        abort();
    MORPH_TARGET *morph = &morphs[(uint16)slot];
    archive_select_res((uint16)image);
    archive_read_res(&morph->count, 2);
    if (morph->count > 8191)
        abort();
    free(morph->render);
    morph->render = calloc(morph->count, sizeof(*morph->render));
    if (morph->count && !morph->render)
        abort();
    free(morph->offsets);
    free(morph->base);
    morph->offsets = calloc(morph->count, sizeof(GEOMETRY_VERTEX));
    morph->base = calloc(morph->count, sizeof(GEOMETRY_VERTEX));
    if (!morph->offsets || !morph->base)
        abort();
    MODEL_SURFACE *surface = &models_get_res((uint16)src)->surface;
    if (morph->count)
        archive_read_res(morph->offsets, 8 * morph->count);
    archive_finish_res_read();
    geometry_workspace.vertex.axis[0] = 0;
    geometry_workspace.vertex.axis[1] = 0;
    geometry_workspace.vertex.axis[2] = 2048;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    SetRotMatrix(&geometry_workspace.matrix);
    for (uint32 i = 0; i < morph->count; ++i)
    {
        uint16 *entry = morph->offsets[i].axis;
        if (entry[0] >= surface->vertex_count)
            abort();
        morph->base[i] = surface->vertices[entry[0]];
        geometry_workspace.vertex.axis[0] = entry[1];
        geometry_workspace.vertex.axis[1] = entry[2];
        geometry_workspace.vertex.axis[2] = entry[3];
        geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, geometry_workspace.vector.axis);
        uint32 *v = geometry_workspace.vector.axis;
        v[0] *= xscale;
        v[1] *= yscale;
        v[2] *= zscale;
        for (uint32 j = 0; j < 3; ++j)
        {
            morph->render[i][j] = models_get_res((uint16)src)->render_vertices[entry[0]][j];
            morph->render[i][3 + j] = (j == 0 ? -1.0f : 1.0f) * (sint32)v[j] / 128.0f;
            v[j] = (sint32)v[j] / 128;
        }
        entry[1] = (uint16)(0 - v[0]);
        entry[2] = (uint16)v[1];
        entry[3] = (uint16)v[2];
    }
    return 0;
}

uint32 models_apply_morph(uint32 slot, uint32 dst, uint32 scale)
{
    FUNCTION_MARKER(0x8001F700, "SLES_007.30");
    if ((uint16)slot >= 2)
        abort();
    const MORPH_TARGET *morph = &morphs[(uint16)slot];
    MODEL_SURFACE *surface = &models_get_res((uint16)dst)->surface;
    uint32 result = 56 * (uint16)dst;
    for (uint32 i = 0; i < morph->count; ++i)
    {
        const uint16 *entry = morph->offsets[i].axis;
        if (entry[0] >= surface->vertex_count)
            abort();
        for (uint32 j = 0; j < 3; ++j)
        {
            result = morph->base[i].axis[j] + ((sint32)(((sint16)entry[j + 1]) * scale) >> 7);
            surface->vertices[entry[0]].axis[j] = (uint16)result;
            models_get_res((uint16)dst)->render_vertices[entry[0]][j] = morph->render[i][j] + morph->render[i][3 + j] * (sint32)scale / 128.0f;
        }
    }
    return result;
}

static void models_compute_bounds(const MODEL_RESOURCE *res, uint32 *bounds, uint32 x_scale, uint32 y_scale, uint32 z_scale)
{
    FUNCTION_MARKER(0x80019498, "SLES_007.30");
    sint32 minimum[3] = {100000, 100000, 100000}, maximum[3] = {-100000, -100000, -100000};
    const GEOMETRY_VERTEX *vertices = res->surface.vertices;
    uint32 count = res->surface.vertex_count, i, axis;
    uint32 scales[3] = {x_scale, y_scale, z_scale};
    static const uint8 corners[8][3] = {
        {0, 0, 0},
        {0, 0, 1},
        {1, 0, 1},
        {1, 0, 0},
        {0, 1, 0},
        {0, 1, 1},
        {1, 1, 1},
        {1, 1, 0},
    };
    for (i = 0; i < count; ++i)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            sint32 coord = (sint32)(((sint16)vertices[i].axis[axis]) * scales[axis]) / 100;
            if (coord < minimum[axis])
                minimum[axis] = coord;
            if (maximum[axis] < coord)
                maximum[axis] = coord;
        }
    }
    for (i = 0; i < 8; ++i)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            bounds[4 * i + axis] = (corners[i][axis] ? maximum[axis] : minimum[axis]);
        }
    }
}

uint32 models_build_col_spheres(uint32 res_idx, uint32 x_scale, uint32 y_scale, uint32 z_scale)
{
    FUNCTION_MARKER(0x80019648, "SLES_007.30");
    MODEL_RESOURCE *res = models_get_res((uint16)res_idx);
    uint32 bounds[32];
    sint32 minimum[3], maximum[3], span[3], major, transverse, count, diameter, step;
    models_compute_bounds(res, bounds, x_scale, y_scale, z_scale);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        minimum[axis] = bounds[axis];
        maximum[axis] = bounds[24 + axis];
        span[axis] = abs(maximum[axis] - minimum[axis]);
    }
    /* ties favor z, then y */
    major = span[1] >= span[0] ? 1 : 0;
    if (span[2] >= span[major])
        major = 2;
    transverse = span[(major + 1) % 3];
    if (span[(major + 2) % 3] > transverse)
        transverse = span[(major + 2) % 3];
    if (!transverse)
        transverse = 1;
    count = span[major] / transverse;
    if (span[major] % transverse > transverse / 2)
        ++count;
    if (count > 4)
        count = 4;
    diameter = (sint32)(90 * (uint32)transverse) / 100;
    res->center_count = (uint16)count;
    res->col_radius = (uint16)((diameter ? diameter : 1) / 2);
    if (!count)
        abort();
    step = span[major] / count;
    for (sint32 i = 0; i < count; ++i)
    {
        GEOMETRY_VERTEX *center = &res->centers[i];
        for (sint32 axis = 0; axis < 3; ++axis)
        {
            sint32 coord = axis == major ? minimum[axis] + i * step + step / 2 : (minimum[axis] + maximum[axis]) / 2;
            center->axis[axis] = (uint16)coord;
        }
    }
    return 0;
}

void models_attach_mesh(MESH *parent, MESH *child, uint16 x, uint16 y, uint16 z)
{
    FUNCTION_MARKER(0x8001A2BC, "SLES_007.30");
    child->parent = parent;
    while (parent->next)
    {
        parent = parent->next;
    }
    child->offset.axis[0] = x;
    child->offset.axis[1] = y;
    child->offset.axis[2] = z;
    parent->next = child;
}

void models_bind_mesh_model(uint16 slot, MESH *mesh)
{
    FUNCTION_MARKER(0x8001A2FC, "SLES_007.30");
    mesh->model = models_get_res(slot);
}

static void models_init_mesh(MESH *mesh)
{
    FUNCTION_MARKER(0x8001A348, "SLES_007.30");
    hd_forget_owner(mesh);
    memset(mesh, 0, sizeof(*mesh));
    mesh->flags = 1;
    mesh->visible = 1;
}

MESH *models_create_mesh(void)
{
    FUNCTION_MARKER(0x8001A3BC, "SLES_007.30");
    MESH *mesh = malloc(sizeof(*mesh));
    if (!mesh)
        abort();
    models_init_mesh(mesh);
    return mesh;
}

void models_release_mesh(MESH *mesh)
{
    FUNCTION_MARKER(0x8001A3F4, "SLES_007.30");
    collision_release_contact_storage(mesh);
}

static SKELETON *models_allocate_skeleton(uint16 bones)
{
    FUNCTION_MARKER(0x8001ED84, "SLES_007.30");
    SKELETON *skeleton = malloc(sizeof(*skeleton));
    if (!skeleton)
        abort();
    skeleton->references = 1;
    skeleton->retired = 0;
    skeleton->count = bones + 1;
    skeleton->root = malloc(skeleton->count * sizeof(MESH));
    if (!skeleton->root)
        abort();
    for (uint32 i = 0; i < skeleton->count; ++i)
    {
        models_init_mesh(&skeleton->root[i]);
        skeleton->root[i].skeleton = skeleton;
        skeleton->root[i].rot_order = 1;
    }
    return skeleton;
}

void models_release_skeleton(SKELETON *skeleton)
{
    FUNCTION_MARKER(0x8001EE58, "SLES_007.30");
    skeleton->retired = 1;
    models_release_origin(skeleton->root);
}

MESH *models_retain_origin(MESH *mesh)
{
    ++mesh->skeleton->references;
    return mesh;
}

void models_release_origin(MESH *mesh)
{
    if (!mesh)
        return;
    SKELETON *skeleton = mesh->skeleton;
    if (--skeleton->references)
        return;
    collision_release_contact_storage(skeleton->root);
    free(skeleton->track);
    free(skeleton);
}

SKELETON *models_create_skeleton(uint16 slot)
{
    FUNCTION_MARKER(0x8001F150, "SLES_007.30");
    ANIMATION_BANK *bank = models_get_anim_bank(slot);
    if (!bank->count)
        abort();
    SKELETON *skeleton = models_allocate_skeleton(bank->bone_count);
    MESH *bones = skeleton->root + 1;
    for (uint32 i = 0; i < bank->bone_count; ++i)
    {
        models_bind_mesh_model(bank->first_model + i, &bones[i]);
    }
    for (uint32 i = 0; i < bank->bone_count; ++i)
    {
        uint16 parent = bank->parents[i];
        const uint32 *offset = bank->offsets[i];
        if (parent != i)
            models_attach_mesh(&bones[parent], &bones[i], offset[0], 0 - offset[1], offset[2]);
    }
    models_attach_mesh(skeleton->root, bones, 0, 0, 0);
    skeleton->track = malloc(sizeof(ANIMATION_TRACK) + bank->max_keys * (6 * skeleton->count + 2));
    if (!skeleton->track)
        abort();
    skeleton->track->capacity = bank->max_keys * (6 * skeleton->count + 2);
    return skeleton;
}

MESH *models_get_skeleton_bone(SKELETON *skeleton, uint32 idx)
{
    if (idx >= skeleton->count)
        abort();
    return &skeleton->root[idx];
}

void models_set_mesh_rot_order(MESH *mesh, uint16 order)
{
    FUNCTION_MARKER(0x8001A320, "SLES_007.30");
    mesh->rot_order = order;
}

void models_project_mesh_pos(MESH *mesh)
{
    FUNCTION_MARKER(0x8001A414, "SLES_007.30");
    for (uint32 i = 0; i < 3; ++i)
    {
        geometry_workspace.vector.axis[i] = mesh->pos.axis[i] - game_camera.pos.axis[i];
    }
    geometry_rotate_long_vector(&game_camera.view, geometry_workspace.vector.axis, mesh->proj.axis);
}

void models_build_mesh_rot(MESH *mesh)
{
    FUNCTION_MARKER(0x8001A494, "SLES_007.30");
    switch (mesh->rot_order)
    {
        case 0:
            RotMatrix(&mesh->rot.val, &mesh->matrix);
            break;
        case 1:
            RotMatrixYXZ(&mesh->rot.val, &mesh->matrix);
            break;
        case 2:
            geometry_rotate_xzy(&mesh->rot.val, &mesh->matrix);
            break;
    }
}

void models_position_child_mesh(MESH *mesh)
{
    FUNCTION_MARKER(0x8001A518, "SLES_007.30");
    MESH *parent = mesh->parent;
    if (parent)
    {
        geometry_rotate_short_vector(&parent->matrix, &mesh->offset, mesh->pos.axis);
        for (uint32 i = 0; i < 3; ++i)
        {
            mesh->pos.axis[i] += parent->pos.axis[i];
        }
    }
}

void models_rotate_mesh_columns(const MATRIX *src, MATRIX *output)
{
    for (uint32 column = 0; column < 3; ++column)
    {
        for (uint32 row = 0; row < 3; ++row)
        {
            xport_gte_write_data(9 + row, (uint16)src->m[row][column]);
        }
        xport_gte_execute(0x49E012);
        for (uint32 row = 0; row < 3; ++row)
        {
            output->m[row][column] = (sint16)xport_gte_read_data(9 + row);
        }
    }
}

void models_rotate_child_mesh(MESH *mesh)
{
    FUNCTION_MARKER(0x8001A59C, "SLES_007.30");
    if (mesh->parent)
    {
        SetRotMatrix(&mesh->parent->matrix);
        models_rotate_mesh_columns(&mesh->matrix, &mesh->matrix);
    }
}

void models_load_mesh_vertex(const GEOMETRY_VERTEX *vertex, uint32 slot)
{
    xport_gte_write_data(2 * slot, vertex->packed[0]);
    xport_gte_write_data(2 * slot + 1, vertex->packed[1]);
}

void models_transform_mesh(MESH *mesh)
{
    models_build_mesh_rot(mesh);
    MESH *parent = mesh->parent;
    if (parent)
    {
        SetRotMatrix(&parent->matrix);
        for (uint32 i = 0; i < 3; ++i)
        {
            xport_gte_write_control(5 + i, parent->pos.axis[i]);
        }
        models_load_mesh_vertex(&mesh->offset, 0);
        xport_gte_execute(0x480012);
        for (uint32 i = 0; i < 3; ++i)
        {
            mesh->pos.axis[i] = xport_gte_read_data(25 + i);
        }
        models_rotate_mesh_columns(&mesh->matrix, &mesh->matrix);
    }
    models_project_mesh_pos(mesh);
}

uint32 models_is_mesh_outside_view(const MESH *mesh, uint32 radius_val)
{
    FUNCTION_MARKER(0x8001A694, "SLES_007.30");
    uint32 x = mesh->proj.ux, z = mesh->proj.uz, proj;
    uint16 radius = (uint16)radius_val, negative = (uint16)(0 - radius_val);
    if ((sint32)x < 0)
        x = 0 - x;
    if ((sint32)z < 0)
        z = 0 - z;
    if ((sint32)(x + z) > 60000)
        return 1;
    xport_gte_write_control(1, 0);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(0, 4096);
    xport_gte_write_control(2, 4096);
    xport_gte_write_control(4, 4096);
    xport_gte_write_control(5, mesh->proj.ux);
    xport_gte_write_control(6, mesh->proj.uy);
    xport_gte_write_control(7, mesh->proj.uz);
    xport_gte_write_data(0, negative | (uint32)negative << 16);
    /* VZ0 consumes only the initialized low halfword */
    xport_gte_write_data(1, radius);
    xport_gte_execute(0x180001);
    proj = xport_gte_read_data(14);
    if (hd_enabled())
        return !hd_mesh_visible(mesh, radius);
    if ((sint16)proj >= 384 + hd_margin() || (sint16)(proj >> 16) >= 252)
        return 1;
    xport_gte_write_data(0, radius | (uint32)radius << 16);
    xport_gte_execute(0x180001);
    proj = xport_gte_read_data(14);
    return (sint16)proj < -hd_margin() || (sint16)(proj >> 16) < 0;
}

void models_project_face_triangle(const MODEL_SURFACE *surface, const MODEL_FACE *face)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        models_load_mesh_vertex(&surface->vertices[face->vertex[i]], i);
    }
    xport_gte_execute(0x280030);
}

static ANIMATION_BANK banks[32];
sint16 bone_scales[64][3];

ANIMATION_BANK *models_get_anim_bank(uint16 slot)
{
    if (slot >= 32)
        abort();
    return &banks[slot];
}

void models_initialize_animations(void)
{
    FUNCTION_MARKER(0x800573B0, "SLES_007.30");
    for (uint32 i = 0; i < 32; ++i)
    {
        banks[i].count = 0;
    }
}

void models_release_anim_bank(uint16 slot)
{
    FUNCTION_MARKER(0x800573EC, "SLES_007.30");
    ANIMATION_BANK *bank = models_get_anim_bank(slot);
    if (!bank->count)
        return;
    free(bank->compressed);
    free(bank->clips);
    free(bank->offsets);
    free(bank->parents);
    free(bank->counts);
    free(bank->starts);
    free(bank->events);
    memset(bank, 0, sizeof(*bank));
}

void models_release_animations(void)
{
    FUNCTION_MARKER(0x800574D4, "SLES_007.30");
    for (uint32 i = 0; i < 32; ++i)
    {
        models_release_anim_bank(i);
    }
}

void models_reset_bone_scales(void)
{
    FUNCTION_MARKER(0x8001EE9C, "SLES_007.30");
    for (uint32 i = 0; i < 64; ++i)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            bone_scales[i][axis] = 100;
        }
    }
}

static void models_load_frame_events(uint16 res, ANIMATION_BANK *bank)
{
    FUNCTION_MARKER(0x8005764C, "SLES_007.30");
    uint32 total = 0;
    archive_select_res(res);
    archive_read_res(&bank->event_lists, 2);
    if (!bank->event_lists || bank->event_lists > 263)
        abort();
    bank->counts = malloc(bank->event_lists);
    bank->starts = malloc(sizeof(*bank->starts) * bank->event_lists);
    if (!bank->counts || !bank->starts)
        abort();
    archive_read_res(bank->counts, bank->event_lists);
    for (uint32 i = 0; i < bank->event_lists; ++i)
    {
        bank->starts[i] = total;
        total += bank->counts[i];
        if (total > 65535)
            abort();
    }
    bank->events = malloc(sizeof(*bank->events) * (total ? total : 1));
    if (!bank->events || sizeof(FRAME_EVENT) != 12)
        abort();
    for (uint32 i = 0; i < bank->event_lists; ++i)
    {
        if (bank->counts[i])
            archive_read_res(&bank->events[bank->starts[i]], 12 * bank->counts[i]);
    }
    archive_finish_res_read();
}

static void models_load_anim_clips(ANIMATION_BANK *bank)
{
    FUNCTION_MARKER(0x80057514, "SLES_007.30");
    uint32 size, offset = 0;
    archive_read_res(&bank->count, 4);
    archive_read_res(&size, 4);
    archive_read_res(&bank->max_keys, 2);
    if (!bank->count || bank->count > bank->event_lists || !bank->max_keys || bank->max_keys > 183)
        abort();
    bank->compressed = malloc(size);
    bank->clips = malloc(bank->count * sizeof(*bank->clips));
    if (!bank->compressed || !bank->clips)
        abort();
    archive_read_res(bank->compressed, size);
    for (uint32 i = 0; i < bank->count; ++i)
    {
        ANIMATION_CLIP *clip = &bank->clips[i];
        uint16 header[5];
        if (size - offset < 14)
            abort();
        memcpy(header, bank->compressed + offset, 10);
        clip->duration = header[0];
        clip->keys = header[1];
        clip->bit_bytes = header[2];
        clip->literal_bytes = header[3];
        clip->output_bytes = header[4];
        memcpy(clip->pal, bank->compressed + offset + 10, 4);
        offset += 14;
        if (!clip->keys || clip->keys > bank->max_keys || clip->output_bytes != clip->keys * (8 + 6 * bank->bone_count) || (uint32)clip->bit_bytes + clip->literal_bytes > size - offset)
            abort();
        clip->bits = bank->compressed + offset;
        clip->literals = clip->bits + clip->bit_bytes;
        offset += clip->bit_bytes + clip->literal_bytes;
    }
}

uint32 models_load_skeletal(uint16 res, uint16 models, uint16 events, uint16 first, uint32 x, uint32 y, uint32 z, uint16 slot, uint16 mode)
{
    FUNCTION_MARKER(0x8001EEE8, "SLES_007.30");
    ANIMATION_BANK *bank = models_get_anim_bank(slot);
    uint32 scale[] = {x, y, z};
    free(bank->counts);
    free(bank->starts);
    free(bank->events);
    free(bank->offsets);
    free(bank->parents);
    models_load_frame_events(events, bank);
    archive_select_res(res);
    archive_read_res(&bank->bone_count, 2);
    if (!bank->bone_count || bank->bone_count > 24)
        abort();
    bank->offsets = malloc(sizeof(*bank->offsets) * bank->bone_count);
    bank->parents = malloc(sizeof(*bank->parents) * bank->bone_count);
    if (!bank->offsets || !bank->parents)
        abort();
    archive_read_res(bank->offsets, 12 * bank->bone_count);
    archive_read_res(bank->parents, 2 * bank->bone_count);
    if (!bank->count)
        models_load_anim_clips(bank);
    archive_finish_res_read();
    for (uint32 i = 0; i < bank->bone_count; ++i)
    {
        const sint16 *bounds = bone_scales[i + 1];
        if (bank->parents[i] >= bank->bone_count)
            abort();
        for (uint32 j = 0; j < 3; ++j)
        {
            bank->offsets[i][j] = (sint32)(bank->offsets[i][j] * scale[j]) / 128;
        }
        models_load(models + i, first + i, x, y, z, mode);
        models_build_col_spheres(first + i, bounds[0], bounds[1], bounds[2]);
    }
    bank->first_model = first;
    bank->mode = mode;
    return 40 * slot;
}

static uint32 models_get_clip_bit(const ANIMATION_CLIP *clip, uint32 bit)
{
    if (bit >= 8u * clip->bit_bytes)
        abort();
    return clip->bits[bit / 8] >> (bit % 8) & 1;
}

static void models_decode_anim(const ANIMATION_CLIP *clip, ANIMATION_TRACK *track)
{
    FUNCTION_MARKER(0x800577EC, "SLES_007.30");
    uint32 bit = 0, literal = 0;
    track->duration = clip->duration;
    track->count = clip->keys;
    if (clip->output_bytes > track->capacity)
        abort();
    for (uint32 i = 0; i < clip->output_bytes; ++i)
    {
        uint8 val;
        if (models_get_clip_bit(clip, bit++))
        {
            if (literal >= clip->literal_bytes)
                abort();
            val = clip->literals[literal++];
        }
        else
        {
            uint32 idx = 0;
            while (idx < 3 && models_get_clip_bit(clip, bit++))
            {
                ++idx;
            }
            val = clip->pal[idx];
        }
        ((uint8 *)track->samples)[i] = val;
    }
}

static void models_accumulate_rotations(ANIMATION_TRACK *track, uint16 bones)
{
    FUNCTION_MARKER(0x80057954, "SLES_007.30");
    uint32 stride = 4 + 3 * bones;
    for (uint32 i = 1; i < track->count; ++i)
    {
        uint16 *prev = &track->samples[(i - 1) * stride + 4];
        for (uint32 j = 0; j < 3u * bones; ++j)
        {
            prev[stride + j] += prev[j];
        }
    }
}

uint32 models_start_anim(ANIMATION_STATE *state, uint16 idx)
{
    FUNCTION_MARKER(0x80057A14, "SLES_007.30");
    ANIMATION_BANK *bank = models_get_anim_bank(state->bank);
    if (idx >= bank->count)
        abort();
    const ANIMATION_CLIP *clip = &bank->clips[idx];
    if (state->trail != 0xFFFF)
    {
        display_finish_trail(state->trail);
        state->trail = 0xFFFF;
    }
    state->clip = idx;
    state->frame = 0;
    state->trail = 0xFFFF;
    state->finished = 0;
    state->trail_bone = 0;
    state->trail_shape = 0;
    state->extract_motion = 0;
    state->loop_frame = 4096;
    state->damage = 0;
    state->impulse = 0;
    state->launch = 0;
    state->x = 0;
    state->z = 0;
    state->effect = 0;
    state->hit_started = 0;
    state->duration = clip->duration;
    models_decode_anim(clip, state->track);
    models_accumulate_rotations(state->track, bank->bone_count);
    return 0;
}

static const uint16 *models_get_prev_key(const ANIMATION_TRACK *track, sint16 frame, uint32 stride)
{
    FUNCTION_MARKER(0x80057B0C, "SLES_007.30");
    for (uint32 i = track->count; i > 0; --i)
    {
        const uint16 *key = &track->samples[(i - 1) * stride];
        if (frame >= (sint16)*key)
            return key;
    }
    abort();
}

static const uint16 *models_get_next_key(const ANIMATION_TRACK *track, sint16 frame, uint32 stride)
{
    FUNCTION_MARKER(0x80057B74, "SLES_007.30");
    for (uint32 i = 0; i < track->count; ++i)
    {
        const uint16 *key = &track->samples[i * stride];
        if ((sint16)*key >= frame)
            return key;
    }
    abort();
}

static void models_process_frame_events(ANIMATION_STATE *state)
{
    FUNCTION_MARKER(0x80058100, "SLES_007.30");
    ANIMATION_BANK *bank = models_get_anim_bank(state->bank);
    uint32 anim, count;
    const FRAME_EVENT *event;
    const uint8 *payload;
    uint32 val, trail, sound, base, span, volume, pitch, channel;

    anim = state->clip;
    if (anim >= bank->event_lists)
        abort();
    count = bank->counts[anim];
    event = bank->events + (uint32)bank->starts[anim];
    if (!count)
        return;
    do
    {
        payload = event->payload;
        if ((uint32)event->frame == (uint32)state->frame)
        {
            switch (event->type)
            {
                case 0:
                    state->hit[0] = payload[0];
                    state->hit[1] = payload[1];
                    state->hit[2] = payload[2];
                    state->hit[3] = payload[3];
                    val = payload[4];
                    state->damage = val;
                    if (payload[5] & 1)
                        state->damage = val | 0x8000;
                    state->hit_flags = payload[6] & 3;
                    state->hit_angle = payload[7];
                    state->hit_started = 1;
                    break;
                case 1:
                    state->damage = 0;
                    break;
                case 2:
                    state->impulse = payload[0];
                    break;
                case 3:
                    if (payload[2] < 9)
                    {
                        trail = state->trail;
                        if (trail != 0xFFFF)
                        {
                            display_finish_trail(trail);
                            state->trail = 0xFFFF;
                        }
                        state->trail = display_create_trail(payload[0], payload[1]);
                        state->trail_shape = payload[2];
                        state->trail_bone = payload[3];
                    }
                    break;
                case 4:
                    display_finish_trail(state->trail);
                    state->trail = 0xFFFF;
                    break;
                case 5:
                    state->extract_motion = 1;
                    break;
                case 6:
                    state->loop_frame = state->frame;
                    break;
                case 7:
                    state->launch = 1;
                    state->origin = payload[0];
                    state->variant = payload[1];
                    state->dir = payload[2];
                    state->dir <<= 4;
                    state->lifetime = payload[3] + 0xFFFF;
                    val = payload[4];
                    state->projectile_damage = val;
                    if (payload[5] & 1)
                        state->projectile_damage = val | 0x8000;
                    state->projectile_flags = payload[6] & 3;
                    break;
                case 8:;
                    if ((uint32)payload[0] >= 16)
                        break;
                    sound = actor_sounds[state->bank][payload[0]].sample;
                    if (sound == 0xFFFF)
                        break;
                    base = payload[2] << 4;
                    span = (payload[3] << 4) - base;
                    volume = payload[1] << 8;
                    pitch = base + ((span * ((uint8)startup_next_random())) >> 8);
                    channel = (uint16)audio_find_sound_voice();
                    volume = (uint16)audio_attenuate_volume(volume);
                    audio_queue_sound(1, channel, sound, (uint16)pitch, volume, ((uint16)sound_pan));
                    break;
                case 9:
                    val = payload[0];
                    state->effect = val;
                    state->effect = val | payload[1] << 4;
                    break;
                default:
                    break;
            }
        }
        --count;
        ++event;
    } while (count);
}

static void models_interpolate_rot(const uint16 *before, const uint16 *after, uint32 divisor, uint32 fraction, MESH *output)
{
    FUNCTION_MARKER(0x80057BC0, "SLES_007.30");
    sint32 delta[3], product[3], quotient[3], denominator = divisor;
    uint32 i, after_val, before_val;

    for (i = 0; i < 3; ++i)
    {
        after_val = after[i];
        before_val = before[i];
        delta[i] = (sint16)geometry_get_signed_angle((sint16)(after_val - before_val));
        if (i < 2)
            geometry_workspace.vector.axis[i] = delta[i];
    }
    product[0] = fraction * geometry_workspace.vector.axis[0];
    product[1] = fraction * geometry_workspace.vector.axis[1];
    product[2] = fraction * delta[2];
    for (i = 0; i < 3; ++i)
    {
        /* Preserve the original DIV exception guards */
        if (!denominator || (denominator == -1 && product[i] == INT32_MIN))
            abort();
        quotient[i] = product[i] / denominator;
    }
    geometry_workspace.vector.axis[2] = delta[2];
    for (i = 0; i < 3; ++i)
    {
        geometry_workspace.vector.axis[i] = product[i];
    }
    for (i = 0; i < 3; ++i)
    {
        geometry_workspace.vector.axis[i] = quotient[i];
    }
    for (i = 0; i < 3; ++i)
    {
        float step = (float)fraction * delta[i] / denominator;
        output->render_rot[i] = (i == 1 ? 1.0f : -1.0f) * (step - quotient[i]);
    }
    output->rot.axis[0] = -(before[0] + ((uint16)geometry_workspace.vector.axis[0])) & 0xFFF;
    output->rot.axis[1] = before[1] + ((uint16)geometry_workspace.vector.axis[1]) - 4096 & 0xFFF;
    output->rot.axis[2] = -(before[2] + ((uint16)geometry_workspace.vector.axis[2])) & 0xFFF;
}

uint32 models_advance_anim(ANIMATION_STATE *state)
{
    FUNCTION_MARKER(0x800585D8, "SLES_007.30");
    uint32 count = state->frame, limit = state->duration, result;
    state->frame = count + 1;
    count = state->frame;
    result = count < limit;
    if (count >= limit)
    {
        uint32 item = state->trail;
        if (item != 0xFFFF)
        {
            display_finish_trail(item);
            state->trail = 0xFFFF;
        }
        if (state->loop_frame == 4096)
        {
            result = state->duration + 0xFFFF;
            state->finished = 1;
        }
        else
        {
            result = state->loop_frame;
            state->z = 0;
            state->x = 0;
        }
        state->frame = result;
    }
    return result;
}

static void models_interpolate_translation(const uint16 *before, const uint16 *after, uint32 divisor, uint32 fraction, uint16 *vector, ANIMATION_STATE *state)
{
    FUNCTION_MARKER(0x80057F3C, "SLES_007.30");
    uint32 old_x, old_z, new_x, new_z;
    sint32 product, denominator = divisor;

    product = fraction * (((sint16)after[1]) - ((sint16)before[1]));
    if (!denominator || (denominator == -1 && product == INT32_MIN))
        abort();
    geometry_workspace.vector.axis[1] = product / denominator;
    vector[1] = -(before[1] + ((uint16)geometry_workspace.vector.axis[1]));

    product = fraction * (((sint16)after[0]) - ((sint16)before[0]));
    if (!denominator || (denominator == -1 && product == INT32_MIN))
        abort();
    geometry_workspace.vector.axis[0] = product / denominator;
    product = fraction * (((sint16)after[2]) - ((sint16)before[2]));
    if (!denominator || (denominator == -1 && product == INT32_MIN))
        abort();
    geometry_workspace.vector.axis[2] = product / denominator;

    old_x = state->x;
    new_x = ((uint16)geometry_workspace.vector.axis[0]) + before[0];
    state->x = new_x;
    state->delta_x = new_x;
    old_z = state->z;
    new_z = ((uint16)geometry_workspace.vector.axis[2]) + before[2];
    state->z = new_z;
    state->delta_z = new_z;
    state->delta_x -= old_x;
    state->delta_z -= old_z;
    if (state->extract_motion)
    {
        vector[0] = 0;
        vector[2] = 0;
    }
    else
    {
        vector[0] = ((uint16)geometry_workspace.vector.axis[0]) + before[0];
        vector[2] = ((uint16)geometry_workspace.vector.axis[2]) + before[2];
        state->delta_x = 0;
        state->delta_z = 0;
    }
}

void models_pose_skeleton(ANIMATION_STATE *state, SKELETON *skeleton)
{
    FUNCTION_MARKER(0x80058484, "SLES_007.30");
    models_process_frame_events(state);
    uint32 stride = 3 * skeleton->count + 1;
    sint16 frame = state->frame;
    ANIMATION_TRACK *track = state->track;
    if (track->count * stride * 2 > track->capacity)
        abort();
    const uint16 *before = models_get_prev_key(track, frame, stride);
    const uint16 *after = models_get_next_key(track, frame, stride);
    sint32 high = (sint16)*after;
    if (frame >= high)
        before = after;
    sint32 low = (sint16)*before;
    sint32 divisor = high - low, fraction = frame - low;
    if (!divisor)
        divisor = 1;
    models_interpolate_translation(before + 1, after + 1, divisor, fraction, skeleton->root[1].offset.axis, state);
    for (uint32 i = 0; i < 3; ++i)
    {
        sint32 delta = (sint16)after[1 + i] - (sint16)before[1 + i];
        float step = (float)fraction * delta / divisor;
        skeleton->root[1].render_offset[i] = i == 1 ? (sint32)step - step : state->extract_motion ? 0 : step - (sint32)step;
    }
    for (uint32 i = 1; i < skeleton->count; ++i)
    {
        uint32 offset = 1 + 3 * i;
        models_interpolate_rot(before + offset, after + offset, divisor, fraction, &skeleton->root[i]);
    }
}

uint32 models_apply_anim_motion(uint32 *pos, const ANIMATION_STATE *anim, uint32 yaw)
{
    FUNCTION_MARKER(0x80051614, "SLES_007.30");
    uint32 z;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)yaw;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = anim->delta_x;
    z = anim->delta_z;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)z;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
    pos[0] += geometry_workspace.vector.axis[0];
    pos[2] += geometry_workspace.vector.axis[2];
    return anim->delta_x || anim->delta_z;
}
