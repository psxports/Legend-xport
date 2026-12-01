extern void nullsub_2(void);
#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdint.h>
#include <stdlib.h>

/* Unverified draft; integration deferred */
/* TODO: Missing SDK and external adapters require fail-fast during integration */

extern void sub_800449A0(uint32 channel);
extern uint32 sub_8005D658(uint32 rotation, uint32 matrix);

uint32 sub_80019648(uint32 resource_index, uint32 x_scale, uint32 y_scale, uint32 z_scale)
{
    FUNCTION_MARKER(0x80019648u, "SLES_007.30");
    /* Preserve original BREAK paths as native aborts */
    uint32 resource;
    sint32 span_x;
    sint32 span_y;
    sint32 span_z;
    uint16 y_major;
    sint32 major_axis;
    sint32 result;
    uint8 v11;
    sint32 v12;
    sint32 v13;
    sint32 v14;
    sint32 v15;
    sint32 v16;
    sint32 v17;
    sint32 v18;
    sint32 v19;
    sint32 v20;
    uint32 x_centers;
    sint32 v22;
    sint32 v23;
    sint32 v24;
    sint32 v25;
    sint32 v26;
    sint32 v27;
    sint32 v28;
    sint32 v29;
    sint32 v30;
    sint32 v31;
    sint32 v32;
    uint32 y_centers;
    sint32 v34;
    sint32 v35;
    sint32 v36;
    sint32 v37;
    sint32 v38;
    sint32 v39;
    sint32 v40;
    sint32 v41;
    sint32 v42;
    sint32 v43;
    uint32 z_centers;
    sint32 v45;
    sint32 v46;
    sint32 v47;
    uint32 bounds[32];

    sint32 min_x;
    sint32 min_y;
    sint32 min_z;
    sint32 max_z;
    sint32 extent_max_x;
    sint32 max_x;
    sint32 max_y;

    resource = 0x800B0120 + 56 * (uint16)resource_index;
    sub_80019498(resource, draft_local_address(bounds, sizeof(bounds)), x_scale, y_scale, z_scale);
    min_x = bounds[0];
    min_y = bounds[1];
    min_z = bounds[2];
    max_z = bounds[6];
    extent_max_x = bounds[8];
    max_x = bounds[12];
    max_y = bounds[17];
    span_x = extent_max_x - min_x;
    if (extent_max_x - min_x < 0)
        span_x = min_x - extent_max_x;
    span_y = max_y - min_y;
    if (max_y - min_y < 0)
        span_y = min_y - max_y;
    span_z = max_z - min_z;
    if (max_z - min_z < 0)
        span_z = min_z - max_z;
    y_major = 0;
    if (span_y >= span_x)
        y_major = span_y >= span_z;
    major_axis = y_major;
    if (span_z >= span_x && span_z >= span_y)
        major_axis = 2;
    result = major_axis < 2;
    if (major_axis == 1)
    {
        v25 = span_z;
        if (span_x >= span_z)
            v25 = span_x;
        if (!v25)
            v25 = 1;
        if (v25 == -1 && span_y == 0x80000000)
            abort();
        v27 = span_y / v25;
        v26 = span_y / v25;
        v28 = span_y / v25 < 5;
        if (v25 / 2 < span_y % v25)
        {
            v27 = v26 + 1;
            v28 = v26 + 1 < 5;
        }
        if (!v28)
            v27 = 4;
        v29 = (sint32)(90 * (uint32)v25) / 100;
        w_u16(resource + 52, v27);
        if (!v29)
            v29 = 1;
        w_u16(resource + 54, v29 / 2);
        result = max_y - min_y;
        if (max_y - min_y < 0)
            result = min_y - max_y;
        if (!v27)
            abort();
        if (v27 == -1 && result == 0x80000000)
            abort();
        v30 = result / v27;
        v31 = 0;
        if (v27 > 0)
        {
            v32 = min_y;
            y_centers = resource;
            do
            {
                v34 = v32 + v30 / 2;
                v32 += v30;
                w_u16(y_centers + 20, (min_x + max_x) / 2);
                v35 = min_z;
                v36 = max_z;
                ++v31;
                w_u16(y_centers + 22, v34);
                w_u16(y_centers + 24, (v35 + v36) / 2);
                result = v31 < v27;
                y_centers += 8;
            } while (v31 < v27);
        }
    }
    else if (major_axis >= 2)
    {
        result = 2;
        v11 = major_axis == 2;
        v13 = span_y;
        if (v11)
        {
            if (span_x >= span_y)
                v13 = span_x;
            if (!v13)
                v13 = 1;
            if (v13 == -1 && span_z == 0x80000000)
                abort();
            v37 = span_z / v13;
            v38 = span_z / v13;
            v39 = v37 < 5;
            if (v13 / 2 < span_z % v13)
            {
                v38 = v37 + 1;
                v39 = v37 + 1 < 5;
            }
            if (!v39)
                v38 = 4;
            v40 = (sint32)(90 * (uint32)v13) / 100;
            w_u16(resource + 52, v38);
            if (!v40)
                v40 = 1;
            w_u16(resource + 54, v40 / 2);
            result = max_z - min_z;
            if (max_z - min_z < 0)
                result = min_z - max_z;
            if (!v38)
                abort();
            if (v38 == -1 && result == 0x80000000)
                abort();
            v41 = result / v38;
            v42 = 0;
            if (v38 > 0)
            {
                v43 = min_z;
                z_centers = resource;
                do
                {
                    v45 = v43 + v41 / 2;
                    v43 += v41;
                    w_u16(z_centers + 20, (min_x + max_x) / 2);
                    v46 = min_y;
                    v47 = max_y;
                    ++v42;
                    w_u16(z_centers + 24, v45);
                    w_u16(z_centers + 22, (v46 + v47) / 2);
                    result = v42 < v38;
                    z_centers += 8;
                } while (v42 < v38);
            }
        }
    }
    else
    {
        v11 = major_axis == 0;
        v12 = span_z;
        if (v11)
        {
            if (span_y >= span_z)
                v12 = span_y;
            if (!v12)
                v12 = 1;
            if (v12 == -1 && span_x == 0x80000000)
                abort();
            v15 = span_x / v12;
            v14 = span_x / v12;
            v16 = span_x / v12 < 5;
            if (v12 / 2 < span_x % v12)
            {
                v15 = v14 + 1;
                v16 = v14 + 1 < 5;
            }
            if (!v16)
                v15 = 4;
            v17 = (sint32)(90 * (uint32)v12) / 100;
            w_u16(resource + 52, v15);
            if (!v17)
                v17 = 1;
            w_u16(resource + 54, v17 / 2);
            result = max_x - min_x;
            if (max_x - min_x < 0)
                result = min_x - max_x;
            if (!v15)
                abort();
            if (v15 == -1 && result == 0x80000000)
                abort();
            v18 = result / v15;
            v19 = 0;
            if (v15 > 0)
            {
                v20 = min_x;
                x_centers = resource;
                do
                {
                    v22 = v20 + v18 / 2;
                    v20 += v18;
                    w_u16(x_centers + 22, (min_y + max_y) / 2);
                    v23 = min_z;
                    v24 = max_z;
                    ++v19;
                    w_u16(x_centers + 20, v22);
                    w_u16(x_centers + 24, (v23 + v24) / 2);
                    result = v19 < v15;
                    x_centers += 8;
                } while (v19 < v15);
            }
        }
    }
    return result;
}

uint32 sub_80019000(uint32 resource_index)
{
    FUNCTION_MARKER(0x80019000, "SLES_007.30");
    uint32 resource = 0x800B0120 + 56 * (uint16)resource_index;
    uint32 normals = r_u32(resource + 4);
    uint32 vertex_count = r_u32(resource + 8);
    uint32 primitives = r_u32(resource + 12);
    uint32 sums = sub_80011A98(16 * vertex_count);
    uint32 i, record, header, remaining, kind, primitive, packed, result;
    uint16 vertex, normal;
    sint32 count, x, y, z;

    for (i = 0; i < vertex_count; ++i)
    {
        record = sums + 16 * i;
        w_u32(record, 0);
        w_u32(record + 4, 0);
        w_u32(record + 8, 0);
        w_u32(record + 12, 0);
    }
    while (r_u32(primitives) != 8)
    {
        header = r_u32(primitives);
        primitives += 4;
        kind = header & 7;
        remaining = header >> 16;
        primitive = primitives + 2;
        while (remaining)
        {
            switch (kind)
            {
                case 0:
                    primitives += 12;
                    sub_80018FA0(r_u16(primitive + 2), r_u16(primitive + 8), sums, normals);
                    sub_80018FA0(r_u16(primitive + 4), r_u16(primitive + 8), sums, normals);
                    sub_80018FA0(r_u16(primitive + 6), r_u16(primitive + 8), sums, normals);
                    w_u8(primitive + 1, 48);
                    primitive += 12;
                    break;
                case 1:
                    primitives += 16;
                    sub_80018FA0(r_u16(primitive + 2), r_u16(primitive + 10), sums, normals);
                    sub_80018FA0(r_u16(primitive + 4), r_u16(primitive + 10), sums, normals);
                    sub_80018FA0(r_u16(primitive + 6), r_u16(primitive + 10), sums, normals);
                    sub_80018FA0(r_u16(primitive + 8), r_u16(primitive + 10), sums, normals);
                    w_u8(primitive + 1, 56);
                    primitive += 16;
                    break;
                case 2:
                    primitives += 20;
                    sub_80018FA0(r_u16(primitive + 10), r_u16(primitive + 16), sums, normals);
                    sub_80018FA0(r_u16(primitive + 12), r_u16(primitive + 16), sums, normals);
                    vertex = r_u16(primitive + 14);
                    normal = r_u16(primitive + 16);
                    primitive += 20;
                    sub_80018FA0(vertex, normal, sums, normals);
                    break;
                case 3:
                    primitives += 28;
                    sub_80018FA0(r_u16(primitive + 14), r_u16(primitive + 22), sums, normals);
                    sub_80018FA0(r_u16(primitive + 16), r_u16(primitive + 22), sums, normals);
                    sub_80018FA0(r_u16(primitive + 18), r_u16(primitive + 22), sums, normals);
                    vertex = r_u16(primitive + 20);
                    normal = r_u16(primitive + 22);
                    primitive += 28;
                    sub_80018FA0(vertex, normal, sums, normals);
                    break;
                case 4:
                case 6:
                    sub_80018FA0(r_u16(primitive + 14), r_u16(primitive + 20), sums, normals);
                    sub_80018FA0(r_u16(primitive + 16), r_u16(primitive + 20), sums, normals);
                    sub_80018FA0(r_u16(primitive + 18), r_u16(primitive + 20), sums, normals);
                    w_u8(primitive + 1, 52);
                    w_u8(primitives, 150);
                    w_u8(primitive - 1, 150);
                    w_u8(primitive, 150);
                    primitive += 24;
                    primitives += 24;
                    break;
                case 5:
                case 7:
                    sub_80018FA0(r_u16(primitive + 14), r_u16(primitive + 22), sums, normals);
                    sub_80018FA0(r_u16(primitive + 16), r_u16(primitive + 22), sums, normals);
                    sub_80018FA0(r_u16(primitive + 18), r_u16(primitive + 22), sums, normals);
                    sub_80018FA0(r_u16(primitive + 20), r_u16(primitive + 22), sums, normals);
                    w_u8(primitive + 1, 60);
                    w_u8(primitives, 150);
                    w_u8(primitive - 1, 150);
                    w_u8(primitive, 150);
                    primitive += 28;
                    primitives += 28;
                    break;
            }
            --remaining;
        }
    }
    for (i = 0; i < vertex_count; ++i)
    {
        record = sums + 16 * i;
        count = r_s32(record + 12);
        if (count)
        {
            /* Preserve the original division BREAK paths as native aborts */
            x = r_s32(record);
            if (count == -1 && x == (sint32)0x80000000)
                abort();
            x /= count;
            y = r_s32(record + 4);
            count = r_s32(record + 12);
            if (!count || (count == -1 && y == (sint32)0x80000000))
                abort();
            y /= count;
            z = r_s32(record + 8);
            count = r_s32(record + 12);
            if (count == -1 && z == (sint32)0x80000000)
                abort();
            z /= count;
            w_u32(record, x);
            w_u32(record + 4, y);
            w_u32(record + 8, z);
        }
    }
    sub_80011AF8(normals);
    packed = sub_80011A98(8 * vertex_count);
    for (i = 0; i < vertex_count; ++i)
    {
        w_u16(packed + 8 * i, r_u16(sums + 16 * i));
        w_u16(packed + 8 * i + 2, r_u16(sums + 16 * i + 4));
        w_u16(packed + 8 * i + 4, r_u16(sums + 16 * i + 8));
    }
    result = sub_80011AF8(sums);
    w_u32(resource + 4, packed);
    return result;
}

uint32 sub_80016738(uint32 position, uint32 texture, uint32 x_scale, uint32 y_scale, uint32 blend, uint32 shade)
{
    FUNCTION_MARKER(0x80016738u, "SLES_007.30");
    uint32 vertex, transform_x, transform_y, transform_z;

    sint32 result;
    uint32 descriptor;
    sint32 offset_x;
    uint32 packet;
    sint8 opcode;
    uint16 clut;
    uint32 ordering;

    blend = (uint16)blend;
    shade = (uint16)shade;
    w_u32(0x1F800030u, r_u32(position + 8u) - r_u32(0x800BBFCCu));
    w_u32(0x1F800028u, r_u32(position) - r_u32(0x800BBFC4u));
    w_u32(0x1F80002Cu, r_u32(position + 4u) - r_u32(0x800BBFC8u));
    sub_8005CC48(0x800BBFDCu, 0x1F800028u, 0x1F800028u);
    result = 0;
    if (r_u32(0x1F800030u) <= 0x9C3Fu)
    {
        result = 0;
        if ((r_u32(0x1F800028u) + 20000u) <= 0x9C40)
        {
            result = 0;
            if ((r_u32(0x1F80002Cu) + 20000u) <= 0x9C40)
            {
                if (r_u32(0x1F800030u) < 32)
                    w_u32(0x1F800030u, 32);
                descriptor = 0x800C0564u + 16u * (uint16)texture;
                draft_gte_control(1u, 0u);
                draft_gte_control(3u, 0u);
                draft_gte_control(0u, 4096u);
                draft_gte_control(2u, 4096u);
                draft_gte_control(4u, 4096u);
                transform_x = r_u32(0x1F800028u);
                transform_y = r_u32(0x1F80002Cu);
                transform_z = r_u32(0x1F800030u);

                draft_gte_control(5u, transform_x);
                draft_gte_control(6u, transform_y);
                draft_gte_control(7u, transform_z);
                offset_x = (sint32)((0u - (uint32)r_s16(descriptor + 12u)) * x_scale);
                packet = r_u32(0x80071680u);
                w_u32(0x80071680u, r_u32(0x80071680u) + (40));
                w_u16(0x1F800020u, offset_x / 2048);
                vertex = 0x1F800020u;
                w_u16(0x1F800022u, (sint32)((0u - (uint32)r_s16(descriptor + 14u)) * y_scale) / 2048);
                w_u16(0x1F800024u, 0);

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                w_u8(packet + 3u, 9);
                opcode = 44;
                w_u8(packet + 7u, 44);
                if (blend)
                    opcode = 46;
                w_u8(packet + 7u, opcode);
                w_u8(packet + 4u, shade);
                w_u8(packet + 5u, shade);
                w_u8(packet + 6u, shade);

                w_u32(packet + 8u, draft_gte_read(14u));
                vertex = 0x1F800020u;
                w_u16(0x1F800020u, r_u16(0x1F800020u) + ((sint32)((uint32)r_s16(descriptor + 8u) * x_scale) / 2048));

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                clut = r_u16(descriptor);
                w_u16(packet + 22u, r_u16(descriptor));
                if (blend)
                    w_u16(packet + 22u, clut | r_u16(0x8007177Eu + 2u * blend));

                w_u32(packet + 16u, draft_gte_read(14u));
                vertex = 0x1F800020u;
                w_u16(0x1F800022u, r_u16(0x1F800022u) + ((sint32)((uint32)r_s16(descriptor + 10u) * y_scale) / 2048));

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                w_u16(packet + 14u, r_u16(descriptor + 2u));

                w_u32(packet + 32u, draft_gte_read(14u));
                vertex = 0x1F800020u;
                w_u16(0x1F800020u, r_u16(0x1F800020u) - ((sint32)((uint32)r_s16(descriptor + 8u) * x_scale) / 2048));

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                w_u8(packet + 12u, r_u8(descriptor + 4u));
                w_u8(packet + 13u, r_u8(descriptor + 6u));
                w_u8(packet + 20u, r_u8(descriptor + 4u) + r_u8(descriptor + 8u) - 1);
                w_u8(packet + 21u, r_u8(descriptor + 6u));
                w_u8(packet + 28u, r_u8(descriptor + 4u));
                w_u8(packet + 29u, r_u8(descriptor + 6u) + r_u8(descriptor + 10u) - 1);
                w_u8(packet + 36u, r_u8(descriptor + 4u) + r_u8(descriptor + 8u) - 1);
                w_u8(packet + 37u, r_u8(descriptor + 6u) + r_u8(descriptor + 10u) - 1);

                w_u32(packet + 24u, draft_gte_read(14u));
                if (((uint32)(r_s32(0x1F800030u) >> 4) - 1u) < 0x9C3)
                {
                    ordering = 4u * (uint32)(r_s32(0x1F800030u) >> 4) + r_u32(0x8007184Cu);
                    w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(ordering) & 0xFFFFFFu));
                    w_u32(ordering, (r_u32(ordering) & 0xFF000000u) | (packet & 0xFFFFFFu));
                }
                return 1;
            }
        }
    }
    return result;
}

uint32 sub_80016358(uint32 position, uint32 texture, uint32 x_shift, uint32 y_shift, uint32 blend, uint32 shade)
{
    FUNCTION_MARKER(0x80016358u, "SLES_007.30");
    uint32 vertex, transform_x, transform_y, transform_z;
    uint32 shift_x = x_shift & 31u, shift_y = y_shift & 31u;

    sint32 result;
    uint32 descriptor;
    sint32 offset_y;
    uint32 packet;
    sint8 opcode;
    uint16 clut;
    uint32 ordering;

    blend = (uint16)blend;
    w_u32(0x1F800030u, r_u32(position + 8u) - r_u32(0x800BBFCCu));
    w_u32(0x1F800028u, r_u32(position) - r_u32(0x800BBFC4u));
    w_u32(0x1F80002Cu, r_u32(position + 4u) - r_u32(0x800BBFC8u));
    sub_8005CC48(0x800BBFDCu, 0x1F800028u, 0x1F800028u);
    result = 0;
    if (r_u32(0x1F800030u) <= 0x9C3Fu)
    {
        result = 0;
        if ((r_u32(0x1F800028u) + 20000u) <= 0x9C40)
        {
            result = 0;
            if ((r_u32(0x1F80002Cu) + 20000u) <= 0x9C40)
            {
                if (r_u32(0x1F800030u) < 32)
                    w_u32(0x1F800030u, 32);
                descriptor = 0x800C0564u + 16u * (uint16)texture;
                draft_gte_control(1u, 0u);
                draft_gte_control(3u, 0u);
                draft_gte_control(0u, 4096u);
                draft_gte_control(2u, 4096u);
                draft_gte_control(4u, 4096u);
                transform_x = r_u32(0x1F800028u);
                transform_y = r_u32(0x1F80002Cu);
                transform_z = r_u32(0x1F800030u);

                draft_gte_control(5u, transform_x);
                draft_gte_control(6u, transform_y);
                draft_gte_control(7u, transform_z);
                vertex = 0x1F800020u;
                w_u16(0x1F800020u, (0u - (uint32)r_s16(descriptor + 12u)) << shift_x);
                offset_y = r_s16(descriptor + 14u);
                packet = r_u32(0x80071680u);
                w_u32(0x80071680u, r_u32(0x80071680u) + (40));
                w_u16(0x1F800024u, 0);
                w_u16(0x1F800022u, (0u - (uint32)offset_y) << shift_y);

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                w_u8(packet + 3u, 9);
                opcode = 44;
                w_u8(packet + 7u, 44);
                if (blend)
                    opcode = 46;
                w_u8(packet + 7u, opcode);
                w_u8(packet + 4u, shade);
                w_u8(packet + 5u, shade);
                w_u8(packet + 6u, shade);

                w_u32(packet + 8u, draft_gte_read(14u));
                vertex = 0x1F800020u;
                w_u16(0x1F800020u, r_u16(0x1F800020u) + ((uint32)r_s16(descriptor + 8u) << shift_x));

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                clut = r_u16(descriptor);
                w_u16(packet + 22u, r_u16(descriptor));
                if (blend)
                    w_u16(packet + 22u, clut | r_u16(0x8007177Eu + 2u * blend));

                w_u32(packet + 16u, draft_gte_read(14u));
                vertex = 0x1F800020u;
                w_u16(0x1F800022u, r_u16(0x1F800022u) + ((uint32)r_s16(descriptor + 10u) << shift_y));

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                w_u16(packet + 14u, r_u16(descriptor + 2u));

                w_u32(packet + 32u, draft_gte_read(14u));
                w_u16(0x1F800020u, r_u16(0x1F800020u) - ((uint32)r_s16(descriptor + 8u) << shift_x));

                draft_gte_data(0u, r_u32(vertex));
                draft_gte_data(1u, r_u32(vertex + 4u));
                draft_gte_command(0x180001u);
                w_u8(packet + 12u, r_u8(descriptor + 4u));
                w_u8(packet + 13u, r_u8(descriptor + 6u));
                w_u8(packet + 20u, r_u8(descriptor + 4u) + r_u8(descriptor + 8u) - 1);
                w_u8(packet + 21u, r_u8(descriptor + 6u));
                w_u8(packet + 28u, r_u8(descriptor + 4u));
                w_u8(packet + 29u, r_u8(descriptor + 6u) + r_u8(descriptor + 10u) - 1);
                w_u8(packet + 36u, r_u8(descriptor + 4u) + r_u8(descriptor + 8u) - 1);
                w_u8(packet + 37u, r_u8(descriptor + 6u) + r_u8(descriptor + 10u) - 1);

                w_u32(packet + 24u, draft_gte_read(14u));
                if (((uint32)(r_s32(0x1F800030u) >> 4) - 1u) < 0x9C3)
                {
                    ordering = 4u * (uint32)(r_s32(0x1F800030u) >> 4) + r_u32(0x8007184Cu);
                    w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(ordering) & 0xFFFFFFu));
                    w_u32(ordering, (r_u32(ordering) & 0xFF000000u) | (packet & 0xFFFFFFu));
                }
                return 1;
            }
        }
    }
    return result;
}

uint32 sub_80058100(uint32 a1)
{
    FUNCTION_MARKER(0x80058100, "SLES_007.30");
    uint32 metadata, animation, counts, events, offsets, offset, count, result, payload;
    uint32 event_frame, frame, value, parameter, trail, first, second, sound, base, span, volume, pitch, channel;

    metadata = 0x800BFD08 + 40 * r_u16(a1);
    animation = r_u16(a1 + 2);
    counts = r_u32(metadata + 24);
    events = r_u32(metadata + 32);
    offsets = r_u32(metadata + 28);
    offset = r_u16(offsets + 2 * animation);
    count = r_u8(counts + animation);
    result = 12 * offset;
    events += result;
    if (!count)
        return result;
    payload = events + 4;
    do
    {
        event_frame = r_u16(events);
        frame = r_u16(a1 + 16);
        if (event_frame == frame)
        {
            switch (r_u8(payload - 2))
            {
                case 0:
                    w_u8(a1 + 30, r_u8(payload - 1));
                    w_u8(a1 + 31, r_u8(payload));
                    w_u8(a1 + 32, r_u8(payload + 1));
                    w_u8(a1 + 33, r_u8(payload + 2));
                    value = r_u8(payload + 3);
                    w_u16(a1 + 34, value);
                    if (r_u8(payload + 4) & 1)
                        w_u16(a1 + 34, value | 0x8000);
                    w_u16(a1 + 36, r_u8(payload + 5) & 3);
                    value = r_u8(payload + 6);
                    w_u16(a1 + 58, 1);
                    w_u16(a1 + 38, value);
                    break;
                case 1:
                    w_u16(a1 + 34, 0);
                    break;
                case 2:
                    w_u16(a1 + 40, r_u8(payload - 1));
                    break;
                case 3:
                    if (r_u8(payload + 1) < 9)
                    {
                        trail = r_u16(a1 + 22);
                        if (trail != 0xFFFF)
                        {
                            sub_80031308(trail);
                            w_u16(a1 + 22, 0xFFFF);
                        }
                        first = r_u8(payload - 1);
                        second = r_u8(payload);
                        w_u16(a1 + 22, sub_80031224(first, second));
                        w_u16(a1 + 24, r_u8(payload + 1));
                        w_u16(a1 + 26, r_u8(payload + 2));
                    }
                    break;
                case 4:
                    sub_80031308(r_u16(a1 + 22));
                    w_u16(a1 + 22, 0xFFFF);
                    break;
                case 5:
                    w_u8(a1 + 21, 1);
                    break;
                case 6:
                    w_u16(a1 + 28, r_u16(a1 + 16));
                    break;
                case 7:
                    w_u16(a1 + 42, 1);
                    w_u16(a1 + 44, r_u8(payload - 1));
                    w_u16(a1 + 46, r_u8(payload));
                    w_u16(a1 + 48, r_u8(payload + 1));
                    w_u16(a1 + 48, r_u16(a1 + 48) << 4);
                    w_u16(a1 + 50, r_u8(payload + 2) + 0xFFFF);
                    value = r_u8(payload + 3);
                    w_u16(a1 + 52, value);
                    if (r_u8(payload + 4) & 1)
                        w_u16(a1 + 52, value | 0x8000);
                    w_u16(a1 + 54, r_u8(payload + 5) & 3);
                    break;
                case 8:
                    parameter = r_u8(payload - 1);
                    if (parameter >= 16)
                        break;
                    sound = r_u16(0x800AEA6C + 32 * r_u16(a1) + 2 * parameter);
                    if (sound == 0xFFFF)
                        break;
                    base = r_u8(payload + 1) << 4;
                    span = (r_u8(payload + 2) << 4) - base;
                    volume = r_u8(payload) << 8;
                    value = (uint8)sub_80011B8C();
                    pitch = base + ((span * value) >> 8);
                    channel = (uint16)sub_800448F4();
                    volume = (uint16)sub_80044F58(volume);
                    value = r_u16(0x80071A20);
                    sub_8004486C(1, channel, sound, (uint16)pitch, volume, value);
                    break;
                case 9:
                    value = r_u8(payload - 1);
                    w_u16(a1 + 56, value);
                    w_u16(a1 + 56, value | (r_u8(payload) << 4));
                    break;
                default:
                    break;
            }
        }
        payload += 12;
        --count;
        events += 12;
    } while (count);
    return 0;
}

uint32 sub_80021288(uint32 x, uint32 z, uint32 y, uint32 focus_y, uint32 flags)
{
    FUNCTION_MARKER(0x80021288u, "SLES_007.30");

    uint32 result;

    if (!r_u32(0x80071A08u))
    {
        w_u32(0x800BF7E0u, 0);
        w_u32(0x800BF7E4u, 0);
        w_u32(0x800BF7E8u, 0);
        w_u32(0x800AF01Cu, 0);
        w_u32(0x80071550u, 1000000);
        w_u32(0x80071A40u, 1000000);
        w_u32(0x800716B0u, -1000000);
        w_u32(0x80071554u, -1000000);
        w_u16(0x800715A8u, 0);
        w_u32(0x80071738u, 0);
    }
    w_u32(0x800BF7E0u, r_u32(0x800BF7E0u) + x);
    w_u32(0x800BF7E4u, r_u32(0x800BF7E4u) + y);
    w_u32(0x800BF7E8u, r_u32(0x800BF7E8u) + z);
    w_u32(0x800AF01Cu, r_u32(0x800AF01Cu) + focus_y);
    w_u32(0x80071A08u, r_u32(0x80071A08u) + 1u);
    w_u32(0x80071738u, r_u32(0x80071738u) + 1u);
    w_u32(0x1F800028u, x - r_u32(0x800BBFC4u));
    w_u32(0x1F800030u, z - r_u32(0x800BBFCCu));
    w_u32(0x1F80002Cu, y - r_u32(0x800BBFC8u));
    sub_8005CC48(0x800AFE80u, 0x1F800028u, 0x1F800028u);
    if ((flags & 2) == 0)
        w_u16(0x800715A8u, r_u16(0x800715A8u) + 1u);
    if ((sint32)r_u32(0x1F800028u) < (sint32)r_u32(0x80071A40u))
    {
        w_u32(0x800AF674u, r_u32(0x1F800028u));
        w_u32(0x800AF678u, r_u32(0x1F80002Cu));
        w_u32(0x800AF67Cu, r_u32(0x1F800030u));
        w_u32(0x800AF680u, r_u32(0x1F800034u));
        w_u32(0x80071A40u, r_u32(0x1F800028u));
        if ((flags & 2) == 0)
        {
            w_u32(0x800C9E40u, x);
            w_u32(0x800C9E44u, y);
            w_u32(0x800C9E48u, z);
        }
    }
    if ((sint32)r_u32(0x80071554u) < (sint32)r_u32(0x1F800028u))
    {
        w_u32(0x800AF6E0u, r_u32(0x1F800028u));
        w_u32(0x800AF6E4u, r_u32(0x1F80002Cu));
        w_u32(0x800AF6E8u, r_u32(0x1F800030u));
        w_u32(0x800AF6ECu, r_u32(0x1F800034u));
        w_u32(0x80071554u, r_u32(0x1F800028u));
        if ((flags & 2) == 0)
        {
            w_u32(0x800AEEA0u, x);
            w_u32(0x800AEEA4u, y);
            w_u32(0x800AEEA8u, z);
        }
    }
    if ((sint32)r_u32(0x1F800030u) < (sint32)r_u32(0x80071550u))
    {
        w_u32(0x800AF6B0u, r_u32(0x1F800028u));
        w_u32(0x800AF6B4u, r_u32(0x1F80002Cu));
        w_u32(0x800AF6B8u, r_u32(0x1F800030u));
        w_u32(0x800AF6BCu, r_u32(0x1F800034u));
        w_u32(0x80071550u, r_u32(0x1F800030u));
    }
    result = (sint32)r_u32(0x800716B0u) < (sint32)r_u32(0x1F800030u);
    if ((sint32)r_u32(0x800716B0u) < (sint32)r_u32(0x1F800030u))
    {
        result = r_u32(0x1F800030u);
        w_u32(0x800BD1D8u, r_u32(0x1F800028u));
        w_u32(0x800BD1DCu, r_u32(0x1F80002Cu));
        w_u32(0x800BD1E0u, r_u32(0x1F800030u));
        w_u32(0x800BD1E4u, r_u32(0x1F800034u));
        w_u32(0x800716B0u, r_u32(0x1F800030u));
    }
    return result;
}

uint32 sub_80015364(uint32 x, uint32 y, uint32 bucket, uint32 sprite, uint32 angle, uint32 direction)
{
    FUNCTION_MARKER(0x80015364u, "SLES_007.30");

    uint32 v13;
    uint32 v14;
    sint32 v15;
    sint32 v16;
    uint8 v17;
    sint32 v18;
    sint32 result;
    uint32 v20;
    uint32 v21;
    uint32 v22;
    uint16 v23;
    uint32 v24;
    sint16 v25[4] = {0};
    sint32 transformed[3];
    sint32 v26;
    sint32 v27;

    v13 = r_u32((uint32)(0x80071680u));
    v14 = 0x800C0564u + 16u * sprite;
    v15 = r_u16((uint32)((v14 + 8)));
    v16 = r_u16((uint32)((v14 + 10)));
    w_u16((uint32)(0x1F800020u), 0);
    w_u16((uint32)(0x1F800024u), 0);
    v25[1] = 0;
    v25[2] = 0;
    w_u32((uint32)(0x80071680u), r_u32((uint32)(0x80071680u)) + (80));
    v17 = v15 - 1;
    v18 = v16 - 1;
    w_u16((uint32)(0x1F800022u), angle);
    v25[0] = (sint16)((uint32)(v15 - 1) << 4);
    sub_8005D138(528482336, 528482304);
    sub_8005CDD8(528482304, draft_local_address(v25, sizeof(v25)), draft_local_address(transformed, sizeof(transformed)));
    v26 = transformed[0];
    v27 = transformed[2];
    v26 /= 32;
    v27 /= 32;
    result = (sint32)((uint32)(sint32)(sint16)direction * (uint32)v26);
    v20 = y - (uint32)v18;
    if (result >= 0)
    {
        w_u16((uint32)((v13 + 8)), x - v26);
        w_u16((uint32)((v13 + 10)), v20 + (v27 >> 3));
        w_u16((uint32)((v13 + 20)), x + v26);
        w_u16((uint32)((v13 + 22)), v20 - (v27 >> 3));
        w_u16((uint32)((v13 + 32)), x - v26);
        w_u16((uint32)((v13 + 34)), y - (v27 >> 3));
        w_u16((uint32)((v13 + 44)), x + v26);
        w_u16((uint32)((v13 + 46)), y + (v27 >> 3));
        w_u8((uint32)((v13 + 12)), r_u8((uint32)((v14 + 4))));
        w_u8((uint32)((v13 + 13)), r_u8((uint32)((v14 + 6))));
        w_u8((uint32)((v13 + 24)), r_u8((uint32)((v14 + 4))) + v17);
        w_u8((uint32)((v13 + 25)), r_u8((uint32)((v14 + 6))));
        w_u8((uint32)((v13 + 36)), r_u8((uint32)((v14 + 4))));
        w_u8((uint32)((v13 + 37)), r_u8((uint32)((v14 + 6))) + v18);
        w_u8((uint32)((v13 + 48)), r_u8((uint32)((v14 + 4))) + v17);
        w_u8((uint32)((v13 + 49)), r_u8((uint32)((v14 + 6))) + v18);
        v21 = 128u - 4u * (uint16)v27;
        if ((v21 & 0x8000u) != 0)
            v21 = 0;
        w_u8((uint32)((v13 + 4)), v21);
        w_u8((uint32)((v13 + 5)), v21);
        w_u8((uint32)((v13 + 6)), v21);
        w_u8((uint32)((v13 + 28)), v21);
        w_u8((uint32)((v13 + 29)), v21);
        w_u8((uint32)((v13 + 30)), v21);
        v22 = 4u * (uint16)v27 + 128u;
        if ((sint16)v22 >= 256)
            v22 = 255u;
        w_u8((uint32)((v13 + 3)), 12);
        w_u8((uint32)((v13 + 16)), v22);
        w_u8((uint32)((v13 + 17)), v22);
        w_u8((uint32)((v13 + 18)), v22);
        w_u8((uint32)((v13 + 40)), v22);
        w_u8((uint32)((v13 + 41)), v22);
        w_u8((uint32)((v13 + 42)), v22);
        w_u8((uint32)((v13 + 7)), 60);
        w_u16((uint32)((v13 + 26)), r_u16((uint32)(v14)));
        v23 = r_u16((uint32)((v14 + 2)));
        w_u8((uint32)((v13 + 7)), r_u8((uint32)((v13 + 7))) & (0xFCu));
        w_u16((uint32)((v13 + 14)), v23);
        if ((sint32)bucket >= 2500)
            bucket = 2499;
        v24 = (uint32)(4u * bucket + r_u32((uint32)(0x8007184Cu)));
        w_u32((uint32)(v13), r_u32((uint32)(v13)) & 0xFF000000 | r_u32((uint32)(v24)) & 0xFFFFFF);
        result = r_u32((uint32)(v24)) & 0xFF000000 | v13 & 0xFFFFFF;
        w_u32((uint32)(v24), result);
    }
    return result;
}

uint32 sub_80032A20(uint32 corners)
{
    FUNCTION_MARKER(0x80032A20, "SLES_007.30");
    SVECTOR vertices[4] = {0};
    uint32 i, x, absolute, z, packed_xy[4], packet, depth, entry, result;
    uint32 extent, origin, code, page, mode, tag, link, cursor;
    for (i = 0; i < 4; ++i)
    {
        x = r_u32(corners) - r_u32(0x800BBFC4);
        absolute = (sint32)x < 0 ? 0 - x : x;
        if ((sint32)absolute >= 16001)
            return i;
        vertices[i].vx = (sint16)x;
        vertices[i].vy = (sint16)(r_u16(corners + 4) - r_u16(0x800BBFC8));
        z = r_u32(corners + 8) - r_u32(0x800BBFCC);
        if ((sint32)z < 128)
            return 1;
        absolute = (sint32)z < 0 ? 0 - z : z;
        if ((sint32)absolute >= 16001)
            return 0;
        vertices[i].vz = (sint16)z;
        corners += 16;
    }
    for (i = 0; i < 5; ++i)
        draft_gte_control(i, r_u32(0x800BBFDC + 4 * i));
    draft_gte_control(5, 0);
    draft_gte_control(6, 0);
    draft_gte_control(7, 0);
    draft_gte_data(0, (uint16)vertices[0].vx | ((uint32)(uint16)vertices[0].vy << 16));
    draft_gte_data(1, (uint16)vertices[0].vz);
    draft_gte_data(2, (uint16)vertices[1].vx | ((uint32)(uint16)vertices[1].vy << 16));
    draft_gte_data(3, (uint16)vertices[1].vz);
    draft_gte_data(4, (uint16)vertices[3].vx | ((uint32)(uint16)vertices[3].vy << 16));
    draft_gte_data(5, (uint16)vertices[3].vz);
    draft_gte_command(0x280030);
    packet = r_u32(0x80071680);
    w_u8(packet + 3, 9);
    w_u8(packet + 7, 44);
    w_u8(packet + 12, r_u8(0x800C0F08));
    w_u8(packet + 13, r_u8(0x800C0F0A));
    extent = r_u8(0x800C0F0C);
    w_u8(packet + 20, r_u8(0x800C0F08) + extent - 1);
    w_u8(packet + 21, r_u8(0x800C0F0A));
    w_u8(packet + 28, r_u8(0x800C0F08));
    extent = r_u8(0x800C0F0E);
    w_u8(packet + 29, r_u8(0x800C0F0A) + extent - 1);
    extent = r_u8(0x800C0F0C);
    origin = r_u8(0x800C0F08);
    code = r_u8(packet + 7) | 2;
    w_u8(packet + 36, origin + extent - 1);
    extent = r_u8(0x800C0F0E);
    origin = r_u8(0x800C0F0A);
    w_u8(packet + 7, code & 0xFE);
    w_u8(packet + 37, origin + extent - 1);
    draft_gte_command(0x158002D);
    depth = (uint32)((sint32)draft_gte_read(7) >> 2);
    if (depth - 16 >= 0x9B4)
        return 0;
    packed_xy[0] = draft_gte_read(12);
    packed_xy[1] = draft_gte_read(13);
    packed_xy[3] = draft_gte_read(14);
    w_u32(packet + 8, packed_xy[0]);
    w_u32(packet + 16, packed_xy[1]);
    w_u32(packet + 24, packed_xy[3]);
    draft_gte_data(0, (uint16)vertices[2].vx | ((uint32)(uint16)vertices[2].vy << 16));
    draft_gte_data(1, (uint16)vertices[2].vz);
    draft_gte_command(0x180001);
    w_u16(packet + 14, r_u16(0x800C0F06));
    page = r_u16(0x800C0F04);
    mode = r_u16(0x80071784);
    w_u8(packet + 4, 64);
    w_u8(packet + 5, 64);
    w_u8(packet + 6, 64);
    w_u16(packet + 22, page | mode);
    w_u32(packet + 32, draft_gte_read(14));
    entry = r_u32(0x8007184C) + 4 * depth;
    tag = r_u32(packet);
    link = r_u32(entry);
    cursor = r_u32(0x80071680);
    w_u32(packet, (tag & 0xFF000000) | (link & 0xFFFFFF));
    link = r_u32(entry);
    result = cursor + 40;
    w_u32(0x80071680, result);
    w_u32(entry, (link & 0xFF000000) | (packet & 0xFFFFFF));
    return result;
}

uint32 sub_800184C0(uint32 x, uint32 y, uint32 depth, uint32 texture)
{
    FUNCTION_MARKER(0x800184C0, "SLES_007.30");
    uint32 texture_offset = 2 * texture;
    uint32 ordering_offset = 4 * depth;
    uint32 left, left_state, right, right_state, descriptor, ordering, ordering_base, tag, result;
    uint16 page, palette_id, palette;
    uint8 palette_slot;

    left = r_u32(0x80071680);
    w_u32(0x80071680, left + 40);
    w_u8(left + 3, 4);
    w_u8(left + 7, 101);
    descriptor = 0x800C0510 + texture_offset;
    w_u16(left + 8, x);
    w_u16(left + 10, y);
    w_u8(left + 12, 0);
    w_u8(left + 13, 0);
    w_u16(left + 16, 256);
    w_u16(left + 18, 256);
    palette_id = r_u16(descriptor);
    ordering_base = r_u32(0x8007184C);
    left_state = r_u32(0x80071680);
    palette_slot = r_u8(0x800AF768 + 40 * palette_id);
    tag = r_u32(left);
    palette = r_u16(0x800C0224 + 2 * palette_slot);
    ordering = ordering_offset + ordering_base;
    w_u16(left + 14, palette);
    w_u32(left, (tag & 0xFF000000) | (r_u32(ordering) & 0xFFFFFF));
    w_u32(ordering, (r_u32(ordering) & 0xFF000000) | (left & 0xFFFFFF));
    page = r_u16(0x800AEE74 + 2 * r_u16(descriptor));
    w_u32(0x80071680, left_state + 40);
    sub_8005EEB8(left_state, 1, 1, page, 0);
    x += 256;
    ordering = ordering_offset + r_u32(0x8007184C);
    tag = r_u32(left_state);
    right = r_u32(0x80071680);
    w_u32(left_state, (tag & 0xFF000000) | (r_u32(ordering) & 0xFFFFFF));
    tag = r_u32(ordering);
    w_u32(0x80071680, right + 40);
    w_u32(ordering, (tag & 0xFF000000) | (left_state & 0xFFFFFF));
    w_u8(right + 3, 4);
    w_u8(right + 7, 101);
    w_u16(right + 8, x);
    w_u16(right + 10, y);
    w_u8(right + 12, 0);
    w_u8(right + 13, 0);
    w_u16(right + 16, 64);
    w_u16(right + 18, 256);
    palette_id = r_u16(descriptor);
    ordering_base = r_u32(0x8007184C);
    right_state = r_u32(0x80071680);
    palette_slot = r_u8(0x800AF768 + 40 * palette_id);
    tag = r_u32(right);
    palette = r_u16(0x800C0224 + 2 * palette_slot);
    ordering = ordering_offset + ordering_base;
    w_u16(right + 14, palette);
    w_u32(right, (tag & 0xFF000000) | (r_u32(ordering) & 0xFFFFFF));
    w_u32(ordering, (r_u32(ordering) & 0xFF000000) | (right & 0xFFFFFF));
    page = r_u16(0x800AEE74 + 2 * r_u16(0x800C0530 + texture_offset));
    w_u32(0x80071680, right_state + 40);
    sub_8005EEB8(right_state, 1, 1, page, 0);
    ordering = ordering_offset + r_u32(0x8007184C);
    w_u32(right_state, (r_u32(right_state) & 0xFF000000) | (r_u32(ordering) & 0xFFFFFF));
    result = (r_u32(ordering) & 0xFF000000) | (right_state & 0xFFFFFF);
    w_u32(ordering, result);
    return result;
}

uint32 sub_80048EB8(void)
{
    FUNCTION_MARKER(0x80048EB8, "SLES_007.30");
    uint32 index, offset, result, first_word, second_word, mask;
    sint32 current, target, sum = 0, strength;
    for (index = 0; index < 3; ++index)
    {
        offset = 8 * index;
        result = sub_8001F8E0(r_s16(0x800C5D4E + offset), r_s16(0x800BEFBA + offset), r_u16(0x800717F0));
        current = r_s16(0x800C5D4C + offset);
        target = r_s16(0x800BEFB8 + offset);
        mask = r_u16(0x800717F0);
        w_u16(0x800C5D4E + offset, result & 0xFFF);
        result = sub_8001F8E0(current, target, mask);
        current = r_s16(0x800C5CFC + offset);
        target = r_s16(0x800BEE70 + offset);
        mask = r_u16(0x800719C4);
        w_u16(0x800C5D4C + offset, result & 0xFFF);
        result = sub_8001F950(current, target, mask);
        current = r_s16(0x800C5CFE + offset);
        target = r_s16(0x800BEE72 + offset);
        mask = r_u16(0x800719C4);
        w_u16(0x800C5CFC + offset, result);
        result = sub_8001F950(current, target, mask);
        current = r_s16(0x800C5D00 + offset);
        target = r_s16(0x800BEE74 + offset);
        mask = r_u16(0x800719C4);
        w_u16(0x800C5CFE + offset, result);
        result = sub_8001F950(current, target, mask);
        w_u16(0x800C5D00 + offset, result);
        first_word = r_u32(0x800C5CFC + offset);
        second_word = r_u32(0x800C5D00 + offset);
        w_u32(0x800BF8E0 + offset, first_word);
        w_u32(0x800BF8E4 + offset, second_word);
        sum += r_s16(0x800C5CFC + offset) + r_s16(0x800C5CFE + offset) + (sint16)result;
    }
    if (r_u16(0x800C0550) != 0xFFFF)
        sub_80048BA8(0x800C0550);
    w_u32(0x800718F4, sub_8001F950(r_u32(0x800718F4), r_u32(0x800717D8), r_u16(0x800719C4)));
    sub_8001F338();
    strength = sum / 9 / 3;
    w_u32(0x800719B0, 128);
    w_u32(0x80071988, 128);
    w_u32(0x80071980, 128);
    if (strength < 24)
        strength = 24;
    result = strength / 3;
    draft_gte_control(13, strength << 4);
    draft_gte_control(14, (strength / 2) << 4);
    draft_gte_control(15, result << 4);
    return result;
}

uint32 sub_80059C50(uint32 descriptor)
{
    extern sint32 legend_skip_movies(void);
    extern sint32 legend_data_init(void);
    extern void legend_timer_reseed(void);
    char path[260] = "DATA/";
    uint32 name = r_u32(descriptor), length = 5;
    sint32 result;
    if (legend_skip_movies())
        return 1u;
    FUNCTION_MARKER(0x80059C50u, "SLES_007.30");
    while (r_u8(name) == '\\' || r_u8(name) == '/')
        ++name;
    while (r_u8(name) && r_u8(name) != ';')
    {
        if (length + 1 >= sizeof(path))
            return 3;
        path[length++] = (char)r_u8(name++);
    }
    path[length] = 0;
    result = xport_fmv_play(path);
    legend_timer_reseed();
    /* Native STR playback temporarily owns the shared CD source */
    if (!legend_data_init())
        return 3;
    sub_80013894();
    /* Legend enables its display once at startup and keeps it enabled */
    SetDispMask(1);
    w_u32(0x800718C8u, 0);
    w_u16(0x800716D8u, 0);
    return result < 0 ? 3u : 1u;
}

uint32 sub_8002F0F8(void)
{
    FUNCTION_MARKER(0x8002F0F8u, "SLES_007.30");
    static const uint32 channels[3] = {0x8007158Cu, 0x8007156Cu, 0x8007155Cu};
    uint32 i, value, step, result, green, packet, mode_packet, ordering, tag, link, direct;
    for (i = 0; i < 3; ++i)
    {
        value = r_u16(channels[i]);
        step = r_u16(0x80071A50u);
        w_u16(channels[i], step < value ? value - step : 0);
    }
    result = r_u16(channels[0]) | r_u16(channels[2]);
    green = r_u16(channels[1]);
    if (!(green | result))
        return result;
    packet = r_u32(0x80071680u);
    w_u32(0x80071680u, packet + 40u);
    w_u8(packet + 3u, 3);
    w_u8(packet + 7u, 98);
    direct = r_u16(0x800719D0u);
    w_u16(packet + 12u, 384);
    w_u16(packet + 8u, 0);
    w_u16(packet + 10u, 0);
    w_u16(packet + 14u, 251);
    for (i = 0; i < 3; ++i)
    {
        if (direct)
            value = r_u8(channels[i]);
        else
        {
            step = r_u16(channels[i]) >> 3;
            value = r_u8(channels[i]) - step;
        }
        w_u8(packet + 4u + i, value);
    }
    ordering = r_u32(0x8007184Cu);
    tag = r_u32(packet);
    mode_packet = r_u32(0x80071680u);
    link = r_u32(ordering);
    w_u32(packet, (tag & 0xFF000000u) | (link & 0xFFFFFFu));
    w_u32(0x80071680u, mode_packet + 40u);
    w_u32(ordering, (r_u32(ordering) & 0xFF000000u) | (packet & 0xFFFFFFu));
    sub_8005EEB8(mode_packet, 1, 1, r_u16(0x80071782u), 0u);
    ordering = r_u32(0x8007184Cu);
    tag = r_u32(mode_packet);
    link = r_u32(ordering);
    w_u32(mode_packet, (tag & 0xFF000000u) | (link & 0xFFFFFFu));
    result = (r_u32(ordering) & 0xFF000000u) | (mode_packet & 0xFFFFFFu);
    w_u32(ordering, result);
    return result;
}

uint32 sub_80046324(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80046324, "SLES_007.30");
    uint32 region = r_u16(a3), height, x = a1, z = a2;
    uint32 minimum_x, minimum_z, maximum, delta_x, delta_z;
    uint32 divisor, column, row, cell, candidates;
    if (region != 0xFFFF)
    {
        height = sub_80045EF4(r_u32(0x80071704) + 14 * region, a1, a2);
        if (height != (uint32)-1000000)
            return 0 - height;
    }
    minimum_x = r_u32(0x80071874);
    if ((sint32)x < (sint32)minimum_x)
        x = minimum_x;
    maximum = r_u32(0x8007187C);
    if ((sint32)maximum < (sint32)x)
        x = maximum;
    minimum_z = r_u32(0x80071878);
    if ((sint32)z < (sint32)minimum_z)
        z = minimum_z;
    maximum = r_u32(0x80071880);
    delta_x = x - minimum_x;
    if ((sint32)maximum < (sint32)z)
        z = maximum;
    divisor = r_u32(0x80071864);
    /* Preserve the original BREAK 7 and BREAK 6 paths */
    if (!divisor || (divisor == 0xFFFFFFFF && delta_x == 0x80000000))
        abort();
    column = (sint32)delta_x / (sint32)divisor;
    divisor = r_u32(0x80071884);
    delta_z = z - minimum_z;
    if (!divisor || (divisor == 0xFFFFFFFF && delta_z == 0x80000000))
        abort();
    row = (sint32)delta_z / (sint32)divisor;
    cell = row * r_u32(0x80071598) + column;
    cell = r_u32(r_u32(0x800718D0) + 4 * cell);
    if (cell != 0xFFFFFFFF)
    {
        candidates = r_u32(0x80071714) + 2 * cell;
        region = r_u16(candidates);
        candidates += 2;
        while (region != 0xFFFF)
        {
            height = sub_80045EF4(r_u32(0x80071704) + 14 * region, a1, a2);
            if (height != (uint32)-1000000)
            {
                w_u16(a3, region);
                return 0 - height;
            }
            region = r_u16(candidates);
            candidates += 2;
        }
    }
    w_u16(a3, 0xFFFF);
    return (uint32)-3000;
}

uint32 sub_80057BC0(uint32 before, uint32 after, uint32 divisor, uint32 fraction, uint32 output)
{
    FUNCTION_MARKER(0x80057BC0, "SLES_007.30");
    sint32 delta[3], product[3], quotient[3], denominator = (sint32)divisor;
    uint32 i, result, after_value, before_value, increment;

    for (i = 0; i < 3; ++i)
    {
        after_value = r_u16(after + 2 * i);
        before_value = r_u16(before + 2 * i);
        delta[i] = (sint16)sub_80046D0C((sint16)(after_value - before_value));
        if (i < 2)
            w_u32(0x1F800028 + 4 * i, delta[i]);
    }
    product[0] = (sint32)(fraction * r_u32(0x1F800028));
    product[1] = (sint32)(fraction * r_u32(0x1F80002C));
    product[2] = (sint32)(fraction * (uint32)delta[2]);
    for (i = 0; i < 3; ++i)
    {
        /* Preserve the original DIV exception guards */
        if (!denominator || (denominator == -1 && product[i] == INT32_MIN))
            abort();
        quotient[i] = product[i] / denominator;
    }
    w_u32(0x1F800030, delta[2]);
    for (i = 0; i < 3; ++i)
        w_u32(0x1F800028 + 4 * i, product[i]);
    for (i = 0; i < 3; ++i)
        w_u32(0x1F800028 + 4 * i, quotient[i]);
    before_value = r_u16(before);
    increment = r_u16(0x1F800028);
    w_u16(output + 24, (0 - (before_value + increment)) & 0xFFF);
    before_value = r_u16(before + 2);
    increment = r_u16(0x1F80002C);
    w_u16(output + 26, (before_value + increment - 4096) & 0xFFF);
    before_value = r_u16(before + 4);
    increment = r_u16(0x1F800030);
    result = (0 - (before_value + increment)) & 0xFFF;
    w_u16(output + 28, result);
    return result;
}

uint32 sub_80014F0C(uint32 file, uint32 slot, uint32 maximum)
{
    uint16 count, lookup[32], record[8];
    uint32 destination, index, variant, i, result;
    file = (uint16)file;
    slot = (uint16)slot;
    maximum = (uint16)maximum;
    FUNCTION_MARKER(0x80014F0Cu, "SLES_007.30");
    result = sub_8004E0A0(file);
    if ((sint32)result < 0)
        return result;
    sub_8004DD18(draft_local_address(&count, 2), 2);
    sub_8004DD18(draft_local_address(lookup, sizeof(lookup)), 64);
    if (count >= maximum)
        count = (uint16)maximum;
    if ((sint32)(350u - slot) < count)
        count = (uint16)(350u - slot);
    result = count;
    destination = 0x800C0564u + 16 * slot;
    if (count)
    {
        --count;
        do
        {
            sub_8004DD18(draft_local_address(record, sizeof(record)), 16);
            index = (uint16)sub_800127C8(lookup[record[0]], 0xFFFFu);
            variant = r_u8(0x800C020Cu + index) == 2 ? 0 : r_u8(0x800AF768u + 40 * index + record[1]);
            w_u16(destination, r_u16(0x800AEE74u + 2 * index));
            w_u16(destination + 2, r_u16(0x800C0224u + 2 * variant));
            for (i = 2; i < 8; ++i)
                w_u16(destination + 2 * i, record[i]);
            result = (uint32)count - 1u;
            destination += 16;
            if (!count)
            {
                count = 0xFFFFu;
                break;
            }
            --count;
        } while (1);
    }
    nullsub_2();
    return result;
}

uint32 sub_8003681C(uint32 node)
{
    FUNCTION_MARKER(0x8003681C, "SLES_007.30");
    uint32 region = r_u16(0x800BC0CC), kind, state, result, gain = 8;
    sint32 first, last, distance;
    if (region == 0xFFFF)
        return 0xFFFF;
    kind = r_u8(r_u32(0x80071704) + 14 * region + 9);
    first = r_s16(node + 12);
    if ((sint32)kind < first)
    {
        distance = first - (sint32)kind;
        if (distance >= 9)
            distance = 8;
        gain = 8 - distance;
    }
    last = r_u8(node + 14);
    if (last < (sint32)kind)
    {
        distance = (sint32)kind - last;
        if (distance >= 9)
            distance = 8;
        gain = 8 - distance;
    }
    state = r_u16(node + 16);
    if (!state)
    {
        if (gain)
        {
            w_u16(node + 18, sub_8004496C());
            sub_8004486C(1, r_u16(node + 18), r_u16(node + 20), r_u16(node + 22), 1, 512);
            w_u16(node + 16, 1);
        }
        return 1;
    }
    if (state != 1)
        return 1;
    if (gain)
        return sub_8004486C(2, r_u16(node + 18), 0, 0, ((gain * r_u16(node + 24)) >> 3) & 0xFFFF, 512);
    sub_800449A0(r_u16(node + 18));
    sub_8004486C(4, r_u16(node + 18), 0, 0, 0, 0);
    result = r_u16(node + 14) & 0x400;
    w_u16(node + 16, 0);
    return result ? sub_80032FD0(node) : result;
}

uint32 sub_8002F36C(void)
{
    uint32 packet, mode_packet, ordering, result, color, page_index, page;
    sint16 fade;
    FUNCTION_MARKER(0x8002F36Cu, "SLES_007.30");
    fade = (sint16)(r_u16(0x8007194Cu) + r_u16(0x800717A4u));
    w_u16(0x8007194Cu, (uint16)fade);
    if (fade < 0)
    {
        w_u16(0x8007194Cu, 0);
        w_u16(0x800717A4u, 0);
    }
    if ((sint16)r_u16(0x8007194Cu) >= 256)
    {
        w_u16(0x8007194Cu, 255);
        w_u16(0x800717A4u, 0);
    }
    result = (uint32)(sint32)(sint16)r_u16(0x8007194Cu);
    if (!result)
        return result;
    packet = r_u32(0x80071680u);
    w_u32(0x80071680u, packet + 40);
    w_u8(packet + 3, 3);
    w_u8(packet + 7, 98);
    color = r_u8(0x8007194Cu);
    w_u16(packet + 10, 0);
    w_u16(packet + 8, 0);
    w_u8(packet + 4, color);
    color = r_u8(0x8007194Cu);
    w_u16(packet + 12, 384);
    w_u8(packet + 5, color);
    color = r_u8(0x8007194Cu);
    w_u16(packet + 14, 251);
    w_u8(packet + 6, color);
    ordering = r_u32(0x8007184Cu);
    mode_packet = r_u32(0x80071680u);
    w_u32(packet, (r_u32(packet) & 0xFF000000u) | (r_u32(ordering) & 0xFFFFFFu));
    result = r_u32(ordering);
    page_index = r_u16(0x800716FCu);
    w_u32(ordering, (result & 0xFF000000u) | (packet & 0xFFFFFFu));
    page = r_u16(0x80071780u + 2 * page_index);
    w_u32(0x80071680u, mode_packet + 40);
    sub_8005EEB8(mode_packet, 1, 1, page, 0);
    ordering = r_u32(0x8007184Cu);
    w_u32(mode_packet, (r_u32(mode_packet) & 0xFF000000u) | (r_u32(ordering) & 0xFFFFFFu));
    result = (r_u32(ordering) & 0xFF000000u) | (mode_packet & 0xFFFFFFu);
    w_u32(ordering, result);
    return result;
}

void sub_80050E48(void)
{
    FUNCTION_MARKER(0x80050E48, "SLES_007.30");

    sint32 mode;

    if (r_u8(0x800715E4))
    {
        if (r_u16(0x80071930))
        {
            sub_80050A08();
        }
        else
        {
            sub_80050414();
            sub_8004E73C();
            if (r_u8(0x800AFFB0))
            {
                sub_8004F220(0x800AFEC0, 30);
                sub_8004F1F8(0x800AFEC0, 30);
            }
            if (r_u8(0x800B00D0))
            {
                sub_8004F220(0x800AFFE0, 218);
                sub_8004F1F8(0x800AFFE0, 346);
            }
            if (r_u8(0x80071760))
                sub_8004EB88(r_u8(0x800716CC), r_u16(0x800715E0), r_u16(0x800716B8), 128);
            sub_8004F8BC();
            if (!r_u16(0x800715BC))
            {
                mode = r_s16(0x80071558);
                if (mode == 2)
                {
                    sub_80050134();
                    mode = r_s16(0x80071558);
                }
                if (mode == 1)
                    sub_8004FC14();
            }
        }
    }
    else
    {
        sub_8004EDD8(228, 239, 0x80010BE4);
        sub_80018A9C(0, 0, 384, 16, 0, 0, 0, 1);
        sub_80018A9C(0, 235, 384, 16, 0, 0, 0, 1);
    }
}

uint32 sub_8005764C(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8005764Cu, "SLES_007.30");

    uint16 v3;
    uint32 v4;
    uint32 v5;
    sint32 v6;
    sint32 v7;
    sint32 v8;
    uint16 v9;
    sint32 v10;
    uint32 v11;
    sint32 v12;
    uint16 v13;
    sint32 result;
    uint16 v15[4];

    sub_8004E0A0((uint16)a1);
    sub_8004DD18(draft_local_address(v15, sizeof(v15)), 2);
    v3 = 0;
    v4 = sub_80011A98(v15[0]);
    v5 = sub_80011A98(2 * v15[0]);
    sub_8004DD18(v4, v15[0]);
    v6 = 0;
    if (v15[0])
    {
        v7 = 0;
        do
        {
            ++v6;
            v3 += (uint8)r_u8((uint32)(v4 + 1u * (v7)));
            v7 = (uint16)v6;
        } while ((uint16)v6 < (uint32)v15[0]);
    }
    v8 = v3;
    v9 = 0;
    if (!v3)
        v8 = 1;
    v10 = 0;
    v11 = sub_80011A98(12 * v8);
    if (v15[0])
    {
        v12 = 0;
        do
        {
            v13 = (uint8)r_u8((uint32)(v4 + 1u * (v12)));
            w_u16((uint32)((v5 + 2u * (v12))), v9);
            if (v13)
            {
                sub_8004DD18((v11 + 4u * (3 * v9)), 12 * v13);
                v9 += v13;
            }
            v12 = (uint16)++v10;
        } while ((uint16)v10 < (uint32)v15[0]);
    }
    nullsub_2();
    result = 40 * (uint16)a2;
    w_u32((uint32)((result - 2146697952)), v4);
    w_u32((uint32)((result - 2146697948)), v5);
    w_u32((uint32)((result - 2146697944)), v11);
    return result;
}
