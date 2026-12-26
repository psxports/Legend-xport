#ifndef MODELS_H
#define MODELS_H

#include "psx.h"
#include "geometry.h"

typedef union FACE_COLOR
{
    uint32 packed;

    struct
    {
        uint8 r, g, b, code;
    };
} FACE_COLOR;

typedef union FACE_UV
{
    uint32 packed;

    struct
    {
        uint16 uv, attribute;
    };
} FACE_UV;

typedef struct MODEL_FACE
{
    FACE_COLOR color[4];
    FACE_UV tex[3];
    uint16 vertex[4], n, extra;
} MODEL_FACE;

typedef struct FACE_GROUP
{
    uint32 count;
    MODEL_FACE *faces;
} FACE_GROUP;

typedef struct MODEL_SURFACE
{
    uint32 vertex_count;
    GEOMETRY_VERTEX *vertices;
    FACE_GROUP groups[8];
} MODEL_SURFACE;

typedef struct MODEL_RESOURCE
{
    MODEL_SURFACE surface;
    GEOMETRY_VERTEX *normals;
    uint32 n_count, radius;
    GEOMETRY_VERTEX centers[4];
    uint16 center_count, col_radius;
    uint8 loaded;
    float (*render_vertices)[3];
} MODEL_RESOURCE;

typedef struct FRAME_EVENT
{
    uint16 frame;
    uint8 type, payload[9];
} FRAME_EVENT;

typedef struct ANIMATION_CLIP
{
    uint16 duration, keys, bit_bytes, literal_bytes, output_bytes;
    uint8 pal[4];
    const uint8 *bits, *literals;
} ANIMATION_CLIP;

typedef struct ANIMATION_BANK
{
    uint32 count;
    uint16 bone_count, first_model, max_keys, mode;
    uint32 (*offsets)[3];
    uint16 *parents;
    ANIMATION_CLIP *clips;
    uint8 *compressed;
    uint16 event_lists;
    uint8 *counts;
    uint16 *starts;
    FRAME_EVENT *events;
} ANIMATION_BANK;

typedef struct MESH
{
    GEOMETRY_VERTEX offset;
    GEOMETRY_VECTOR pos;
    GEOMETRY_VERTEX rot;
    MATRIX matrix;
    GEOMETRY_VECTOR proj;
    MODEL_RESOURCE *model;
    uint16 hidden, rot_order, flags, visible;
    struct MESH *next, *parent;
    struct SKELETON *skeleton;
    uint32 centers[4][4], depth_bias;
    float render_rot[3], render_offset[3];
} MESH;

typedef struct ANIMATION_TRACK
{
    uint16 duration, count;
    uint32 capacity;
    uint16 samples[];
} ANIMATION_TRACK;

typedef struct SKELETON
{
    MESH *root;
    uint32 references;
    sint32 retired;
    ANIMATION_TRACK *track;
    uint16 count;
} SKELETON;

typedef struct ANIMATION_STATE
{
    uint16 bank, clip;
    ANIMATION_TRACK *track;
    uint16 x, z, delta_x, delta_z, frame, duration;
    uint8 finished, extract_motion;
    uint16 trail, trail_shape, trail_bone, loop_frame;
    uint8 hit[4];
    uint16 damage, hit_flags, hit_angle, impulse;
    uint16 launch, origin, variant, dir, lifetime, projectile_damage, projectile_flags;
    uint16 effect, hit_started;
} ANIMATION_STATE;

extern sint16 bone_scales[64][3];

MODEL_RESOURCE *models_get_res(uint32 slot);
void models_release(uint32 slot);
uint32 models_release_all(void);
uint32 models_release_morphs(void);
uint32 models_init(void);
void models_load(uint32 image, uint32 slot, uint32 xscale, uint32 yscale, uint32 zscale, uint32 mode);
uint32 models_load_morph(uint32 image, uint32 slot, uint32 src, uint32 xscale, uint32 yscale, uint32 zscale);
uint32 models_apply_morph(uint32 slot, uint32 dst, uint32 scale);
uint32 models_build_col_spheres(uint32 res_idx, uint32 x_scale, uint32 y_scale, uint32 z_scale);
void models_attach_mesh(MESH *parent, MESH *child, uint16 x, uint16 y, uint16 z);
void models_bind_mesh_model(uint16 slot, MESH *mesh);
MESH *models_create_mesh(void);
void models_release_mesh(MESH *mesh);
void models_release_skeleton(SKELETON *skeleton);
MESH *models_retain_origin(MESH *mesh);
void models_release_origin(MESH *mesh);
SKELETON *models_create_skeleton(uint16 slot);
MESH *models_get_skeleton_bone(SKELETON *skeleton, uint32 idx);
void models_set_mesh_rot_order(MESH *mesh, uint16 order);
void models_project_mesh_pos(MESH *mesh);
void models_build_mesh_rot(MESH *mesh);
void models_position_child_mesh(MESH *mesh);
void models_rotate_mesh_columns(const MATRIX *src, MATRIX *output);
void models_rotate_child_mesh(MESH *mesh);
void models_load_mesh_vertex(const GEOMETRY_VERTEX *vertex, uint32 slot);
void models_transform_mesh(MESH *mesh);
uint32 models_is_mesh_outside_view(const MESH *mesh, uint32 radius_val);
void models_project_face_triangle(const MODEL_SURFACE *surface, const MODEL_FACE *face);
ANIMATION_BANK *models_get_anim_bank(uint16 slot);
void models_initialize_animations(void);
void models_release_anim_bank(uint16 slot);
void models_release_animations(void);
void models_reset_bone_scales(void);
uint32 models_load_skeletal(uint16 res, uint16 models, uint16 events, uint16 first, uint32 x, uint32 y, uint32 z, uint16 slot, uint16 mode);
uint32 models_start_anim(ANIMATION_STATE *state, uint16 idx);
uint32 models_advance_anim(ANIMATION_STATE *state);
void models_pose_skeleton(ANIMATION_STATE *state, SKELETON *skeleton);
uint32 models_apply_anim_motion(uint32 *pos, const ANIMATION_STATE *anim, uint32 yaw);

#endif
