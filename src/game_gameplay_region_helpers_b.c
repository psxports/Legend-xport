#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

uint32 sub_800467A0(uint32 position)
{
    FUNCTION_MARKER(0x800467A0, "SLES_007.30");
    uint32 transformed[4];
    uint32 region, descriptor, heading, axis, x, z;
    do
    {
        region = r_u16(position + 10);
        w_u16(0x1F800020, 0);
        descriptor = r_u32(0x80071704) + 14 * region;
        heading = r_u16(r_u32(0x800716D0) + 2 * r_u8(descriptor + 9));
        w_u16(0x1F800024, 0);
        w_u16(0x1F800022, (heading + 2048) & 4095);
        sub_8005D138(0x1F800020, 0x1F800000);
        for (axis = 0; axis < 5; ++axis)
            draft_gte_control(axis, r_u32(0x1F800000 + 4 * axis));
        w_u16(0x1F800020, 0);
        w_u16(0x1F800022, 0);
        w_u16(0x1F800024, 32);
        sub_8005CDA8(0x1F800020, draft_local_address(transformed, sizeof(transformed)));
        x = r_u32(position) + transformed[0];
        z = r_u32(position + 4);
        w_u32(position, x);
        z += transformed[2];
        x = r_u32(position);
        w_u32(position + 4, z);
        sub_80046324(x, z, position + 10);
        descriptor = r_u32(0x80071704) + 14 * r_u16(position + 10);
    } while ((sint32)r_u8(descriptor + 9) >= r_s16(0x800717A0));
    return 1;
}
