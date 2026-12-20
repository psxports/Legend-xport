#include "ground.h"
#include "archive.h"
#include "billboards.h"
#include "display.h"
#include "geometry.h"
#include "stage_script.h"

#include <stdlib.h>
#include <string.h>

static uint32 ground_compute_region_heading(uint32 region);
static uint32 ground_draw_region_boundary(const PATH_POINT *start_point, const PATH_POINT *end_point, uint32 height_scale);
static uint32 ground_get_tile_height(const GROUND_TILE *tile, uint32 x, uint32 z);
static uint32 ground_retreat_from_last_region(EDGE_POSITION *pos);
static uint32 ground_pass_first_region(EDGE_POSITION *pos);

GROUND_MAP ground;

const GROUND_TILE *ground_get_tile(uint32 idx)
{
    if (idx >= ground.tile_count)
        abort();
    return &ground.tiles[idx];
}

uint16 ground_get_region_heading(uint32 idx)
{
    if (idx >= ground.region_count)
        abort();
    return ground.headings[idx];
}

void ground_release(void)
{
    FUNCTION_MARKER(0x80045700, "SLES_007.30");
    free(ground.cells);
    free(ground.tiles);
    free(ground.candidates);
    free(ground.vertices);
    free(ground.left);
    free(ground.right);
    free(ground.headings);
    memset(&ground, 0, sizeof(ground));
}

uint32 ground_load(uint32 res, uint32 reverse, uint32 rot)
{
    FUNCTION_MARKER(0x8004591C, "SLES_007.30");
    sint32 shift = (sint16)rot;
    sint32 result = archive_select_res((uint16)res);
    if (result < 0)
        return result;
    reverse = (uint16)reverse;
    archive_read_res(&ground.min_x, 4);
    archive_read_res(&ground.max_x, 4);
    archive_read_res(&ground.min_z, 4);
    archive_read_res(&ground.max_z, 4);
    archive_read_res(&ground.columns, 4);
    archive_read_res(&ground.rows, 4);
    archive_read_res(&ground.width, 4);
    archive_read_res(&ground.depth, 4);
    uint64 cells = (uint64)ground.columns * ground.rows;
    if (!cells || cells > archive_get_res_size((uint16)res) / 4)
        abort();
    archive_read_res(&ground.vertex_count, 2);
    ground.vertices = calloc(ground.vertex_count, sizeof(GROUND_VERTEX));
    if (!ground.vertices)
        abort();
    for (uint32 i = 0; i < ground.vertex_count; ++i)
    {
        GROUND_VERTEX *v = &ground.vertices[i];
        archive_read_res(&v->x, 4);
        archive_read_res(&v->y, 4);
        archive_read_res(&v->z, 4);
    }
    archive_read_res(&ground.tile_count, 2);
    ground.tiles = calloc(ground.tile_count, sizeof(GROUND_TILE));
    if (!ground.tiles)
        abort();
    for (uint32 i = 0; i < ground.tile_count; ++i)
    {
        GROUND_TILE *tile = &ground.tiles[i];
        archive_read_res(tile->corners, 8);
        for (uint32 j = 0; j < 4; ++j)
        {
            if (tile->corners[j] >= ground.vertex_count)
                abort();
        }
        archive_read_res(&tile->type, 1);
        archive_read_res(&tile->region, 1);
        archive_read_res(&tile->color, 2);
        archive_read_res(&tile->angle, 2);
    }
    ground.cells = calloc((uint32)cells, sizeof(uint32));
    if (!ground.cells)
        abort();
    archive_read_res(ground.cells, 4 * (uint32)cells);
    archive_read_res(&ground.candidate_count, 4);
    if (ground.candidate_count > archive_get_res_size((uint16)res) / 2)
        abort();
    ground.candidates = calloc(ground.candidate_count, sizeof(uint16));
    if (!ground.candidates)
        abort();
    archive_read_res(ground.candidates, ground.candidate_count * 2);
    archive_read_res(&ground.region_count, 2);
    uint32 count = ground.region_count;
    if (count < 5)
        abort();
    ground.left = calloc(count, sizeof(PATH_POINT));
    ground.right = calloc(count, sizeof(PATH_POINT));
    PATH_POINT *left = calloc(count, sizeof(PATH_POINT));
    PATH_POINT *right = calloc(count, sizeof(PATH_POINT));
    if (!left || !right || !ground.left || !ground.right)
        abort();
    for (uint32 side = 0; side < 2; ++side)
    {
        PATH_POINT *points = side ? right : left;
        for (uint32 i = 0; i < count; ++i)
        {
            PATH_POINT *p = &points[reverse ? count - 1 - i : i];
            archive_read_res(&p->x, 4);
            archive_read_res(&p->z, 4);
        }
    }
    archive_finish_res_read();
    if (reverse)
    {
        for (uint32 i = 0; i < ground.tile_count; ++i)
        {
            ground.tiles[i].region = (uint8)(count - (ground.tiles[i].region + 1));
        }
    }
    for (uint32 i = 0; i < ground.tile_count; ++i)
    {
        sint32 region = ground.tiles[i].region - shift;
        if (region >= (sint32)count)
            region -= (sint32)count;
        if (region < 0)
            region += (sint32)count;
        ground.tiles[i].region = (uint8)region;
    }
    for (uint32 i = 0; i < count; ++i)
    {
        sint32 src = (sint32)i + shift;
        if (src >= (sint32)count)
            src -= (sint32)count;
        if (src < 0)
            src += (sint32)count;
        if ((uint32)src >= count)
            abort();
        ground.left[i] = left[src];
        ground.right[i] = right[src];
    }
    free(left);
    free(right);
    ground.headings = calloc(count, sizeof(uint16));
    if (!ground.headings)
        abort();
    for (uint32 i = 0; i < count; ++i)
    {
        ground.headings[i] = (uint16)ground_compute_region_heading(i);
    }
    for (uint32 i = 0; i < ground.tile_count; ++i)
    {
        GROUND_TILE *tile = &ground.tiles[i];
        if ((uint32)tile->type - 1 >= 2)
        {
            if (!tile->region)
            {
                tile->type = 2;
                tile->angle = ground.headings[0];
            }
            if (tile->region == count - 1)
            {
                tile->type = 2;
                tile->angle = ground.headings[count - 2] + 2048 & 4095;
            }
        }
    }
    return 0;
}

uint32 ground_get_height(uint32 world_x, uint32 world_z, uint16 *idx)
{
    FUNCTION_MARKER(0x80046324, "SLES_007.30");
    uint32 region = *idx, height, x = world_x, z = world_z;
    uint32 minimum_z, maximum, delta_x, delta_z;
    uint32 divisor, column, cell, candidates;
    if (region != 0xFFFF)
    {
        height = ground_get_tile_height(ground_get_tile(region), world_x, world_z);
        if (height != (uint32)-1000000)
            return 0 - height;
    }
    if ((sint32)x < (sint32)ground.min_x)
        x = ground.min_x;
    maximum = ground.max_x;
    if ((sint32)maximum < (sint32)x)
        x = maximum;
    minimum_z = ground.min_z;
    if ((sint32)z < (sint32)minimum_z)
        z = minimum_z;
    maximum = ground.max_z;
    delta_x = x - ground.min_x;
    if ((sint32)maximum < (sint32)z)
        z = maximum;
    divisor = ground.width;
    /* Preserve the original BREAK 7 and BREAK 6 paths */
    if (!divisor || divisor == 0xFFFFFFFF && delta_x == 0x80000000)
        abort();
    column = (sint32)delta_x / (sint32)divisor;
    divisor = ground.depth;
    delta_z = z - minimum_z;
    if (!divisor || divisor == 0xFFFFFFFF && delta_z == 0x80000000)
        abort();
    cell = (sint32)delta_z / (sint32)divisor * ground.columns + column;
    if (cell >= ground.columns * ground.rows)
        abort();
    cell = ground.cells[cell];
    if (cell != 0xFFFFFFFF)
    {
        candidates = cell;
        if (candidates >= ground.candidate_count)
            abort();
        region = ground.candidates[candidates++];
        while (region != 0xFFFF)
        {
            height = ground_get_tile_height(ground_get_tile(region), world_x, world_z);
            if (height != (uint32)-1000000)
            {
                *idx = (uint16)region;
                return 0 - height;
            }
            if (candidates >= ground.candidate_count)
                abort();
            region = ground.candidates[candidates++];
        }
    }
    *idx = 0xFFFF;
    return (uint32)-3000;
}

uint32 ground_leave_blocked_tile(EDGE_POSITION *pos)
{
    FUNCTION_MARKER(0x800468F0, "SLES_007.30");
    uint32 region, angle, delta[4], result, z;
    do
    {
        region = pos->idx;
        geometry_workspace.vertex.axis[0] = (uint16)0;
        angle = ground_get_tile(region)->angle;
        pos->angle = (uint16)angle;
        geometry_workspace.vertex.axis[1] = (uint16)angle;
        geometry_workspace.vertex.axis[2] = (uint16)0;
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
        geometry_load_rot(0);
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)0;
        geometry_workspace.vertex.axis[2] = (uint16)32;
        geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, delta);
        z = pos->z;
        pos->x += delta[0];
        z += delta[2];
        pos->z = z;
        ground_get_height(pos->x, z, &pos->idx);
        region = pos->idx;
        result = (uint32)(ground_get_tile(region)->type - 1) < 2;
    } while (result);
    return result;
}

uint32 ground_constrain_to_path(uint32 tile, uint32 *point)
{
    FUNCTION_MARKER(0x80046A28, "SLES_007.30");

    EDGE_POSITION pos;
    const GROUND_TILE *desc = ground_get_tile(tile);
    uint32 changed = 0;
    if ((uint32)(desc->type - 1) < 2)
    {
        pos.x = point[0];
        pos.z = point[2];
        pos.idx = (uint16)tile;
        ground_leave_blocked_tile(&pos);
        point[0] = pos.x;
        point[2] = pos.z;
        changed = 1;
        desc = ground_get_tile(pos.idx);
    }
    if ((sint16)stage_events.first_region >= desc->region)
    {
        pos.x = point[0];
        pos.z = point[2];
        pos.idx = (uint16)tile;
        ground_pass_first_region(&pos);
        point[0] = pos.x;
        point[2] = pos.z;
        changed = 1;
    }
    if (desc->region >= (sint16)stage_events.last_region)
    {
        pos.x = point[0];
        pos.z = point[2];
        pos.idx = (uint16)tile;
        ground_retreat_from_last_region(&pos);
        point[0] = pos.x;
        point[2] = pos.z;
    }
    return changed;
}

uint32 ground_interpolate_path(uint32 region, uint32 fraction, uint32 *pos)
{
    FUNCTION_MARKER(0x8005135C, "SLES_007.30");
    uint32 idx = (uint16)region;
    if (idx >= ground.region_count)
        abort();
    uint32 x = ground.left[idx].x, end_x = ground.right[idx].x, y = ground.left[idx].z, end_y = ground.right[idx].z;
    uint32 factor = (sint16)fraction;
    uint32 dy = (sint32)((end_y - y) * factor) >> 7;
    pos[0] = x + ((sint32)((end_x - x) * factor) >> 7);
    pos[2] = y + dy;
    return dy;
}

uint32 ground_draw_region_boundaries(void)
{
    FUNCTION_MARKER(0x80030D84, "SLES_007.30");
    uint32 idx = stage_events.first_region;
    sint32 amount;
    uint32 result;
    if (idx >= ground.region_count)
        abort();
    ground_draw_region_boundary(&ground.right[idx], &ground.left[idx], 2000);
    amount = (sint16)stage_events.boundary_size;
    if (stage_events.active_targets)
    {
        result = amount + 100u;
        if (amount < 2000)
            stage_events.boundary_size = (uint16)result;
    }
    else
    {
        if (!amount)
            return 0;
        result = amount - 100u;
        stage_events.boundary_size = (uint16)result;
    }
    amount = (sint16)stage_events.boundary_size;
    if (amount)
    {
        idx = stage_events.last_region;
        if (idx >= ground.region_count)
            abort();
        return ground_draw_region_boundary(&ground.right[idx], &ground.left[idx], amount);
    }
    return result;
}

static uint32 ground_compute_region_heading(uint32 region)
{
    FUNCTION_MARKER(0x80045788, "SLES_007.30");
    uint32 count = ground.region_count, idx = (uint16)region;
    uint32 x0;
    uint32 y0;
    uint32 dx, dy, len;
    if ((sint32)(count - 5) < (sint32)idx)
        idx = (uint16)(count - 5);
    x0 = (sint32)(ground.left[idx].x + ground.right[idx].x) >> 1;
    y0 = (sint32)(ground.left[idx].z + ground.right[idx].z) >> 1;
    idx = (uint16)(idx + 4);
    if (idx >= count)
        idx = (uint16)(count - 1);
    dx = ((sint32)(ground.left[idx].x + ground.right[idx].x) >> 1) - x0;
    dy = ((sint32)(ground.left[idx].z + ground.right[idx].z) >> 1) - y0;
    len = geometry_get_vector_len_xz(dx, dy);
    return geometry_get_heading_from_delta(dx, dy, len) & 0xFFF;
}

uint32 ground_place_on(uint32 region, uint32 fraction, uint32 *pos)
{
    FUNCTION_MARKER(0x8005129C, "SLES_007.30");
    sint16 local[4];
    uint32 idx = (uint16)region;
    if (idx >= ground.region_count)
        abort();
    uint32 first = ground.left[idx].x, end_first = ground.right[idx].x;
    uint32 second = ground.left[idx].z, end_second = ground.right[idx].z;
    first += (sint32)((end_first - first) * (sint16)fraction) >> 7;
    local[0] = -1;
    pos[0] = first;
    second += (sint32)((end_second - second) * (sint16)fraction) >> 7;
    pos[2] = second;
    pos[1] = ground_get_height(first, second, (uint16 *)local);
    return (sint16)ground_get_region_heading(idx);
}

static uint32 ground_draw_region_boundary(const PATH_POINT *start_point, const PATH_POINT *end_point, uint32 height_scale)
{
    FUNCTION_MARKER(0x80030C38, "SLES_007.30");
    uint32 pos[4] = {0}, difference_x, difference_z, i, tex;
    sint16 local[4] = {-1, 0, 0, 0};
    pos[0] = (sint32)(start_point->x + end_point->x) >> 1;
    pos[2] = (sint32)(start_point->z + end_point->z) >> 1;
    pos[1] = ground_get_height(pos[0], pos[2], (uint16 *)local);
    difference_x = end_point->x - start_point->x;
    difference_z = end_point->z - start_point->z;
    for (i = 1; i <= 4; ++i)
    {
        tex = (game_frame.number & 7) + 234;
        pos[0] = (sint32)(i * difference_x) / 5 + start_point->x;
        pos[2] = (sint32)(i * difference_z) / 5 + start_point->z;
        billboards_draw_scaled(pos, tex, 0x4000, height_scale << 5, 0, 128);
    }
    return 0;
}

static uint32 ground_get_tile_height(const GROUND_TILE *tile, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80045EF4, "SLES_007.30");
    const GROUND_VERTEX *point = &ground.vertices[tile->corners[0]], *next;
    uint32 remaining = point->z - z, other_remaining = remaining;
    uint32 left_x, right_x, left_y, right_y, left_z = point->z, right_z = point->z;
    uint32 idx, next_z, span, product, divisor, step_x, step_y;
    if ((sint32)remaining < 0)
        return (uint32)-1000000;
    left_x = point->x;
    left_y = point->y;
    right_x = left_x;
    right_y = left_y;
    idx = 3;
    while (remaining)
    {
        next = &ground.vertices[tile->corners[idx]];
        next_z = next->z;
        span = left_z - next_z;
        if ((sint32)span < 0)
            return (uint32)-1000000;
        if ((sint32)span >= (sint32)remaining)
        {
            /* Span is positive here because it is at least the nonzero remainder */
            step_x = (sint32)((next->x - left_x) * remaining) / (sint32)span;
            step_y = (sint32)((next->y - left_y) * remaining) / (sint32)span;
            remaining = 0;
            left_x += step_x;
            left_y += step_y;
        }
        else
        {
            remaining -= span;
            left_x = next->x;
            left_y = next->y;
            left_z = next_z;
            if (!idx)
                return (uint32)-1000000;
            --idx;
        }
    }
    idx = 1;
    while (other_remaining)
    {
        next = &ground.vertices[tile->corners[idx]];
        next_z = next->z;
        span = right_z - next_z;
        if ((sint32)span < 0)
            return (uint32)-1000000;
        if ((sint32)span >= (sint32)other_remaining)
        {
            /* Span is positive here because it is at least the nonzero remainder */
            step_x = (sint32)((next->x - right_x) * other_remaining) / (sint32)span;
            step_y = (sint32)((next->y - right_y) * other_remaining) / (sint32)span;
            other_remaining = 0;
            right_x += step_x;
            right_y += step_y;
        }
        else
        {
            other_remaining -= span;
            right_x = next->x;
            right_y = next->y;
            right_z = next_z;
            if (idx == 3)
                return (uint32)-1000000;
            ++idx;
        }
    }
    if ((sint32)left_x < (sint32)right_x)
    {
        if ((sint32)x < (sint32)left_x || (sint32)x > (sint32)right_x)
            return (uint32)-1000000;
        divisor = right_x - left_x;
        if (!divisor)
            return left_y;
        product = (right_y - left_y) * (x - left_x);
        if (divisor == 0xFFFFFFFF && product == 0x80000000)
            abort(); /* Original BREAK 6 */
        return left_y + (sint32)product / (sint32)divisor;
    }
    if ((sint32)x > (sint32)left_x || (sint32)x < (sint32)right_x)
        return (uint32)-1000000;
    divisor = left_x - right_x;
    if (!divisor)
        return left_y;
    product = (left_y - right_y) * (x - right_x);
    if (divisor == 0xFFFFFFFF && product == 0x80000000)
        abort(); /* Original BREAK 6 */
    return right_y + (sint32)product / (sint32)divisor;
}

static uint32 ground_retreat_from_last_region(EDGE_POSITION *pos)
{
    FUNCTION_MARKER(0x800467A0, "SLES_007.30");
    uint32 t[4];
    const GROUND_TILE *desc;
    uint32 region, heading, z;
    do
    {
        region = pos->idx;
        geometry_workspace.vertex.axis[0] = (uint16)0;
        desc = ground_get_tile(region);
        heading = ground_get_region_heading(desc->region);
        geometry_workspace.vertex.axis[2] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)(heading + 2048 & 4095);
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
        geometry_load_rot(0);
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)0;
        geometry_workspace.vertex.axis[2] = (uint16)32;
        geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, t);
        z = pos->z;
        pos->x += t[0];
        z += t[2];
        pos->z = z;
        ground_get_height(pos->x, z, &pos->idx);
        desc = ground_get_tile(pos->idx);
    } while (desc->region >= (sint16)stage_events.last_region);
    return 1;
}

static uint32 ground_pass_first_region(EDGE_POSITION *pos)
{
    FUNCTION_MARKER(0x80046658, "SLES_007.30");
    uint32 vector[4];
    uint32 region, dir, heading, result, z;
    do
    {
        region = pos->idx;
        geometry_workspace.vertex.axis[0] = (uint16)0;
        dir = ground_get_tile(region)->region;
        heading = ground_get_region_heading(dir);
        geometry_workspace.vertex.axis[2] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)heading;
        RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
        geometry_load_rot(0);
        geometry_workspace.vertex.axis[0] = (uint16)0;
        geometry_workspace.vertex.axis[1] = (uint16)0;
        geometry_workspace.vertex.axis[2] = (uint16)32;
        geometry_rotate_clamped_vector(&geometry_workspace.vertex.val, vector);
        z = pos->z;
        pos->x += vector[0];
        z += vector[2];
        pos->z = z;
        ground_get_height(pos->x, z, &pos->idx);
        dir = ground_get_tile(pos->idx)->region;
        result = (sint16)stage_events.first_region < (sint32)dir;
    } while (!result);
    return result;
}
