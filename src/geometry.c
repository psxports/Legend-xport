#include "geometry.h"
#include "archive.h"

#include <stdlib.h>
#include <string.h>

GEOMETRY_WORKSPACE geometry_workspace;

void geometry_load_rot(uint32 first)
{
    uint32 words[5];
    memcpy(words, &geometry_workspace.matrix, sizeof(words));
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(first + i, words[i]);
    }
}

uint32 *geometry_rotate_long_vector(MATRIX *matrix, const uint32 *input, uint32 *output)
{
    VECTOR src, result;
    memcpy(&src, input, 3 * sizeof(uint32));
    src.pad = 0;
    ApplyMatrixLV(matrix, &src, &result);
    memcpy(output, &result, 3 * sizeof(uint32));
    return output;
}

uint32 *geometry_rotate_clamped_vector(const void *input, uint32 *output)
{
    uint32 vector[2];
    memcpy(vector, input, sizeof(vector));
    xport_gte_write_data(0, vector[0]);
    xport_gte_write_data(1, vector[1]);
    xport_gte_execute(0x486012);
    for (uint32 i = 0; i < 3; ++i)
    {
        output[i] = xport_gte_read_data(9 + i);
    }
    return output;
}

uint32 *geometry_rotate_short_vector(const MATRIX *matrix, const void *input, uint32 *output)
{
    uint32 vector[2];
    uint32 controls[5];
    memcpy(controls, matrix, sizeof(controls));
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(i, controls[i]);
    }
    memcpy(vector, input, sizeof(vector));
    xport_gte_write_data(0, vector[0]);
    xport_gte_write_data(1, vector[1]);
    xport_gte_execute(0x486012);
    for (uint32 i = 0; i < 3; ++i)
    {
        output[i] = xport_gte_read_data(25 + i);
    }
    return output;
}

static sint32 geometry_multiply_fixed12(sint32 a, sint32 b)
{
    return (sint32)(a * (uint32)b) >> 12;
}

MATRIX *geometry_rotate_xzy(const SVECTOR *angles, MATRIX *matrix)
{
    sint32 sx, cx, sy, cy, sz, cz, t;
    sz = rsin(angles->vz);
    cz = rcos(angles->vz);
    sy = rsin(angles->vy);
    cy = rcos(angles->vy);
    matrix->m[0][1] = (sint16)-sz;
    matrix->m[0][0] = (sint16)geometry_multiply_fixed12(cz, cy);
    matrix->m[0][2] = (sint16)geometry_multiply_fixed12(cz, sy);
    sx = rsin(angles->vx);
    cx = rcos(angles->vx);
    matrix->m[1][1] = (sint16)geometry_multiply_fixed12(cx, cz);
    matrix->m[2][1] = (sint16)geometry_multiply_fixed12(sx, cz);
    t = geometry_multiply_fixed12(sz, sy);
    matrix->m[2][2] = (sint16)(geometry_multiply_fixed12(t, sx) + geometry_multiply_fixed12(cx, cy));
    matrix->m[1][2] = (sint16)(geometry_multiply_fixed12(t, cx) - geometry_multiply_fixed12(sx, cy));
    t = geometry_multiply_fixed12(sz, cy);
    matrix->m[2][0] = (sint16)(geometry_multiply_fixed12(t, sx) - geometry_multiply_fixed12(cx, sy));
    matrix->m[1][0] = (sint16)(geometry_multiply_fixed12(t, cx) + geometry_multiply_fixed12(sx, sy));
    return matrix;
}

static uint16 s_angles[1024], c_angles[1024];

uint16 geometry_lookup_axis_angle(uint32 use_s, sint32 ratio)
{
    if ((uint32)ratio >= 1024)
        abort();
    return use_s ? s_angles[ratio] : c_angles[ratio];
}

uint32 geometry_load_angle_tables(void)
{
    FUNCTION_MARKER(0x80014328, "SLES_007.30");
    uint32 result = archive_select_res(1);
    if ((sint32)result >= 0)
    {
        archive_read_res(s_angles, sizeof(s_angles));
        result = archive_read_res(c_angles, sizeof(c_angles));
        archive_finish_res_read();
        /* The empty close helper preserves the preceding read result */
    }
    return result;
}

uint32 geometry_get_elevation_between(const uint32 *origin, const uint32 *target)
{
    FUNCTION_MARKER(0x8001FCE8, "SLES_007.30");
    uint32 dx = target[0] - origin[0];
    uint32 dy = target[1] - origin[1];
    uint32 dz = target[2] - origin[2];
    sint32 len = SquareRoot0(dx * dx + dy * dy + dz * dz);
    uint32 val;
    sint32 scaled, ratio;
    if (!len)
        return 0;
    scaled = ((sint32)dy < 0 ? 0 - dy : dy) << 10;
    if (len == -1 && scaled == -2147483647 - 1)
        abort();
    ratio = scaled / len;
    if (ratio >= 1024)
        ratio = 1023;
    val = geometry_lookup_axis_angle(1, ratio);
    if ((sint32)dy >= 0)
        val = 0 - val;
    return ((sint16)val);
}

uint32 geometry_get_heading_from_delta(uint32 dx, uint32 dz, uint32 distance)
{
    FUNCTION_MARKER(0x80046B84, "SLES_007.30");
    uint32 ax = (sint32)dx < 0 ? 0 - dx : dx, az = (sint32)dz < 0 ? 0 - dz : dz;
    sint32 ratio, numerator;
    uint32 angle;
    if (!distance)
        return 0;
    numerator = ((sint32)ax < (sint32)az ? ax : az) << 10;
    if (distance == 0xFFFFFFFF && numerator == -2147483647 - 1)
        abort(); /* Original BREAK 6 */
    ratio = numerator / (sint32)distance;
    if (ratio >= 1024)
        ratio = 1023;
    angle = geometry_lookup_axis_angle((sint32)ax < (sint32)az, ratio);
    if ((sint32)dx < 0)
    {
        if ((sint32)dz <= 0)
            angle += 2048;
        else
            angle = 4095 - angle;
    }
    else if ((sint32)dz <= 0)
        angle = 2048 - angle;
    return (sint16)angle;
}

uint32 geometry_exceeds_planar_distance(const uint32 *first, const uint32 *second, sint32 threshold)
{
    FUNCTION_MARKER(0x80030F8C, "SLES_007.30");
    return threshold < ((sint32)geometry_get_vector_len_xz(second[0] - first[0], second[2] - first[2]));
}

uint32 geometry_get_vector_len_xz(uint32 dx, uint32 dz)
{
    FUNCTION_MARKER(0x8001F8A8, "SLES_007.30");
    return SquareRoot0(dx * dx + dz * dz);
}

uint32 geometry_approach_angle(uint32 cur, uint32 target, uint32 shift)
{
    FUNCTION_MARKER(0x8001F8E0, "SLES_007.30");
    sint16 delta = (sint16)geometry_get_signed_angle(((sint16)(target - cur)));
    sint32 step = delta >> (shift & 31);
    if (step == 0 && delta != 0)
        step = delta < 0 ? -1 : 1;
    return cur + (uint16)step & 0xFFF;
}

uint32 geometry_get_signed_angle(uint32 input)
{
    FUNCTION_MARKER(0x80046D0C, "SLES_007.30");
    uint32 angle = input & 0xFFF;
    if (angle >= 2049)
        angle |= 0xF000;
    return ((sint16)angle);
}

uint32 geometry_level_ground_angle(uint32 cur, uint32 target)
{
    FUNCTION_MARKER(0x80051EB8, "SLES_007.30");
    sint32 delta = (sint16)geometry_get_signed_angle((sint16)(target - cur));
    sint32 step = delta >> 2;
    if (step == 0 && delta != 0)
        step = delta < 0 ? -1 : 1;
    return cur + step & 0xFFF;
}

uint32 geometry_get_planar_distance(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80046570, "SLES_007.30");
    if ((sint32)((sint32)x < 0 ? 0 - x : x) >= 12001)
        x = 12000;
    if ((sint32)((sint32)z < 0 ? 0 - z : z) >= 12001)
        z = 12000;
    if ((sint32)x < 12000 || (sint32)z < 12000)
        return SquareRoot0(x * x + z * z);
    return 24000;
}

uint32 geometry_approach_pos(uint32 *pos, const uint32 *target, uint32 speed, uint32 threshold)
{
    FUNCTION_MARKER(0x80030E5C, "SLES_007.30");
    sint32 dx = target[0] - pos[0], dz = target[2] - pos[2];
    sint32 distance = 0;
    uint32 z;
    sint32 step = speed;
    if (threshold)
        distance = geometry_get_vector_len_xz(dx, dz);
    if (dx)
    {
        if (dz)
            step -= (uint32)(step >> 4);
        if (dx > 0 && step < dx)
            dx = step;
        if (dx < 0 && step < (sint32)(0u - dx))
            dx = 0u - step;
    }
    if (dz > 0 && step < dz)
        dz = step;
    if (dz < 0 && step < (sint32)(0u - dz))
        dz = 0u - step;
    z = pos[2];
    pos[0] += dx;
    pos[2] = z + dz;
    return threshold ? (sint32)threshold < distance : 1;
}

uint32 geometry_move_along_yaw(uint32 *pos, uint32 speed, uint16 yaw)
{
    FUNCTION_MARKER(0x80051550, "SLES_007.30");
    uint32 result;
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)0;
    geometry_workspace.vertex.axis[1] = yaw;
    RotMatrix(&geometry_workspace.vertex.val, &geometry_workspace.matrix);
    geometry_workspace.vertex.axis[0] = (uint16)0;
    geometry_workspace.vertex.axis[1] = (uint16)0;
    geometry_workspace.vertex.axis[2] = (uint16)speed;
    geometry_rotate_short_vector(&geometry_workspace.matrix, &geometry_workspace.vertex.val, geometry_workspace.vector.axis);
    pos[0] += geometry_workspace.vector.axis[0];
    result = pos[2] + geometry_workspace.vector.axis[2];
    pos[2] = result;
    return result;
}
