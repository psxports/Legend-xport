#ifndef HD_H
#define HD_H

#include "models.h"

enum
{
    HD_CENTER,
    HD_LEFT,
    HD_RIGHT,
    HD_FILL,
    HD_TIMER,
    HD_SCANOUT_RIGHT,
    HD_PLAYER_RIGHT
};

sint32 hd_enabled(void);
void hd_set_menu(void);
sint32 hd_scanout_width(void);
void hd_filter_packet(const void *packet);

typedef enum
{
    HD_FACE_LIT,
    HD_VERTEX_LIT,
    HD_OFFSET_LIT,
    HD_UNLIT
} HD_SHADING;

void hd_begin_model(const MESH *root);
void hd_end_model(HD_SHADING shading, const uint8 *flash);
void hd_set_aim(void);
void hd_set_view(void);
void hd_set_world(const uint32 *origin);
void hd_set_mesh(const MESH *mesh, const uint32 *scale);
void hd_set_billboard(const uint32 *pos, const SVECTOR *rotation);
sint32 hd_front_face(const void *owner, sint32 area, const MODEL_FACE *face, const GEOMETRY_VERTEX *vertices, uint32 count);
void hd_prepare_polygon(uint32 *packet);
void hd_shade_face(const void *packet, const MODEL_FACE *face, const GEOMETRY_VERTEX *normals, uint32 group, uint32 vertex_lit, uint32 points);
void hd_record_panel(const void *packet, const void *owner, const SVECTOR *angles, float depth, const GEOMETRY_VERTEX *points);
void hd_record_flip(const void *packet, const void *owner, uint32 x, uint32 y, uint32 angle, uint32 width, uint32 height);
void hd_record_shadow(const void *packet, const void *owner, const GEOMETRY_VERTEX *points);
void hd_scale_billboard(float x, float y);
void hd_anchor(uint32 anchor);
void hd_record_quad(const void *packet, const void *owner, uint32 slot, const GEOMETRY_VERTEX *points);
void hd_record_trail(const void *packet, const void *sample, const uint32 *origin, const float points[4][3]);
void hd_record_water(const void *packet, const void *owner, const uint32 *center, const GEOMETRY_VERTEX *corners, uint32 row, uint32 column, const uint16 *height);
sint32 hd_face_visible(const GEOMETRY_VERTEX *vertices, const MODEL_FACE *face, uint32 count);
sint32 hd_mesh_visible(const MESH *mesh, float radius);
void hd_forget_owner(const void *owner);
sint32 hd_latch(void);
void hd_reset_history(void);
void hd_begin(void);
void hd_begin_submission(void);
void hd_record_face(const void *packet, const void *owner, const MODEL_FACE *face, const GEOMETRY_VERTEX *vertices, uint32 count, uint32 cull);
void hd_select_face(uint32 offset);
void hd_end(void);
void hd_show_image(const DISPENV *disp);
void hd_present(float phase);
sint32 hd_margin(void);

#endif
