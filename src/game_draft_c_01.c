#include "psx.h"
#include "psx_spu.h"
#include "xport.h"
#include "game_draft_signatures.h"

/* Unverified draft C; integration deferred */
/* TODO: Missing external boundaries require fail-fast during integration */
extern void draft_gte_control(uint32 index, uint32 value);
extern uint32 sub_80021F28(void);
extern uint32 sub_80067FC8(uint32 stream, uint32 data, uint32 table);
extern uint32 sub_80066B98(uint32 stream);
extern uint32 sub_8005DFE4(uint32 mode);

uint32 sub_80018B38(void)
{
    FUNCTION_MARKER(0x80018B38, "SLES_007.30");
    uint32 i, source, destination, a, b, c, d;
    w_u32(0x800718B8u, sub_80011A98(5600u));
    for (i = 0; i < 350u; ++i)
    {
        source = 0x800C0564u + 16u * i;
        destination = r_u32(0x800718B8u) + 16u * i;
        a = r_u32(source);
        b = r_u32(source + 4u);
        c = r_u32(source + 8u);
        d = r_u32(source + 12u);
        w_u32(destination, a);
        w_u32(destination + 4u, b);
        w_u32(destination + 8u, c);
        w_u32(destination + 12u, d);
    }
    return i;
}

uint32 sub_8003220C(void)
{
    FUNCTION_MARKER(0x8003220C, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 5u; ++i)
        draft_gte_control(i, r_u32(0x800BBFDCu + 4u * i));
    for (i = 0; i < 8u; ++i)
        if (r_u32(0x800BD408u + 4u * i))
            sub_8003160C(i);
    return 0;
}

uint32 sub_800225C8(void)
{
    FUNCTION_MARKER(0x800225C8, "SLES_007.30");
    sub_80020DD8();
    if (r_u8(0x800715E4u))
        sub_800215EC();
    else
        sub_80021F28();
    sub_80020574();
    sub_80020B54();
    w_u32(0x800BC0C8u, sub_80046324(r_u32(0x800BBFC4u), r_u32(0x800BBFCCu), 0x800BC04Cu));
    sub_800204C0();
    sub_800210E8();
    return sub_80020CFC();
}

uint32 sub_8004486C(uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a9, uint32 a10)
{
    FUNCTION_MARKER(0x8004486C, "SLES_007.30");
    uint32 index, destination;
    if (!(uint16)a9 && (uint16)a1 == 1u)
        return 1u;
    index = r_u16(0x80071628u);
    w_u16(0x80071628u, index + 1u);
    destination = 0x800AF028u + 12u * index;
    if (r_u16(0x80071628u) == 24u)
        w_u16(0x80071628u, 0);
    w_u16(destination, a1);
    w_u16(destination + 2u, a2);
    w_u16(destination + 4u, a3);
    w_u16(destination + 6u, a4);
    w_u16(destination + 8u, a9);
    w_u16(destination + 10u, a10);
    return 24u;
}

uint32 sub_800449B8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800449B8, "SLES_007.30");
    uint32 product = a1 * r_u32(0x800717ECu), adjusted, result;
    sint32 left, right;
    adjusted = product + ((sint32)product < 0 ? 255u : 0u);
    left = right = (sint32)adjusted >> 8;
    if ((sint32)a2 < 512)
    {
        product = (uint32)right * a2;
        adjusted = product + ((sint32)product < 0 ? 511u : 0u);
        right = (sint32)adjusted >> 9;
    }
    result = 1023u;
    if ((sint32)a2 >= 513)
    {
        product = (uint32)left * (1023u - a2);
        result = product + ((sint32)product < 0 ? 511u : 0u);
        left = (sint32)result >> 9;
    }
    w_u16(0x800C9E08u, (uint32)left);
    w_u16(0x800C9E0Au, (uint32)right);
    return result;
}

uint32 sub_80032EF0(void)
{
    FUNCTION_MARKER(0x80032EF0, "SLES_007.30");
    uint32 node, next, head, count;
    if (r_u16(0x800718F0u) >= 71u)
        return 0;
    node = r_u32(0x80071670u);
    if (!node)
        return 0;
    next = r_u32(node + 4u);
    head = r_u32(0x80071868u);
    w_u32(node, 0);
    w_u32(0x80071670u, next);
    w_u32(node + 4u, head);
    if (head)
        w_u32(head, node);
    count = r_u16(0x800718F0u);
    w_u32(0x80071868u, node);
    w_u16(0x800718F0u, count + 1u);
    return node;
}

uint32 sub_800448F4(void)
{
    FUNCTION_MARKER(0x800448F4, "SLES_007.30");
    uint32 attempts = 0, index;
    do
    {
        w_u16(0x800719A4u, r_u16(0x800719A4u) + 1u);
        if (r_u16(0x800719A4u) == 24u)
            w_u16(0x800719A4u, 0);
        index = r_u16(0x800719A4u);
        if (!r_u8(0x800AEEB0u + index))
            break;
        ++attempts;
    } while ((uint16)attempts != 32u);
    return index;
}

uint32 sub_80026D18(uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a9, uint32 a10, uint32 a11, uint32 a12, uint32 a13)
{
    FUNCTION_MARKER(0x80026D18, "SLES_007.30");
    w_u16(0x800C0550u, a1);
    w_u16(0x800C0552u, a2);
    w_u16(0x800C0554u, (uint8)a3);
    w_u16(0x800C0556u, (uint8)a4);
    w_u16(0x800C0560u, 0);
    w_u16(0x800C0558u, (uint8)a9);
    w_u16(0x800C055Au, (uint8)a10);
    w_u16(0x800C055Cu, (uint8)a11);
    w_u16(0x800C055Eu, (uint8)a12);
    w_u16(0x800C0562u, (uint8)a13);
    return (uint8)a9;
}

#if 0 /* Replaced card or fullscreen I/O */
uint32 sub_8005A614(uint32 a1)
{
    uint32 index, data, table;
    if (a1)
    {
        w_u16(0x80071A8Eu, r_u16(0x80071A8Eu) ^ 1u);
        index = r_u16(0x80071A8Eu);
        table = r_u32(0x80071538u);
        data = r_u32(0x80071A94u + (uint32)((sint32)(index << 16) >> 14));
        sub_80067FC8(a1, data, table);
        return sub_80066B98(a1);
    }
    /* TODO: Null argument returns an unspecified incoming value */
    return draft_unknown_return("sub_8005A614");
}
#endif

uint32 sub_80044CC0(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80044CC0, "SLES_007.30");
    uint32 x = a1 - r_u32(0x800BBFC4u), y = a2 - r_u32(0x800BBFCCu);
    if ((sint32)x >= 12000 && (sint32)y >= 12000)
        w_u32(0x800718A0u, 0x4000u);
    else
    {
        w_u32(0x800718A0u, sub_8001F8A8(x, y));
        if ((sint32)r_u32(0x800718A0u) >= 16385)
            w_u32(0x800718A0u, 0x4000u);
    }
    return 0x4000u;
}

uint32 sub_80018FA0(uint32 vertex, uint32 normal, uint32 sums, uint32 normals)
{
    FUNCTION_MARKER(0x80018FA0, "SLES_007.30");
    uint32 destination = sums + 16 * (uint16)vertex, source = normals + 8 * (uint16)normal;
    uint32 result, value, z;
    value = (uint32)r_s16(source);
    value += r_u32(destination);
    w_u32(destination, value);
    value = (uint32)r_s16(source + 2);
    value += r_u32(destination + 4);
    w_u32(destination + 4, value);
    z = (uint32)r_s16(source + 4);
    result = r_u32(destination + 12) + 1;
    z += r_u32(destination + 8);
    w_u32(destination + 12, result);
    w_u32(destination + 8, z);
    return result;
}

uint32 sub_8001F950(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8001F950, "SLES_007.30");
    sint16 value = (sint16)a1, target = (sint16)a2;
    if (!(r_u16(0x800719D0u) & (uint16)a3))
    {
        if (value < target)
            value = (sint16)((uint16)value + 1u);
        if (target < value)
            value = (sint16)((uint16)value - 1u);
    }
    return (uint32)(sint32)value;
}

uint32 sub_800456A8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800456A8, "SLES_007.30");
    uint32 i, offset = 32u * (uint16)a1;
    for (i = 0; i < 16u; ++i)
    {
        w_u16(0x800AEA6Cu + offset + 2u * i, 0xFFFFu);
        w_u16(0x800BF908u + offset + 2u * i, a2);
    }
    return 0;
}

void sub_8004469C(uint32 a1)
{
    FUNCTION_MARKER(0x8004469C, "SLES_007.30");
    uint32 location = 0x800AEED8u + 4u * (uint16)a1;
    uint32 allocation = r_u32(location);
    if (allocation)
    {
        sub_80062128(allocation);
        w_u32(location, 0);
    }
}

uint32 sub_80013974(void)
{
    FUNCTION_MARKER(0x80013974u, "SLES_007.30");
    PSX_RECT rectangle = {0, 0, 384, 502};
    ClearImage(&rectangle, 0, 0, 0);
    return sub_8005DFE4(0);
}

uint32 sub_80012780(uint32 allocation, uint32 *x, uint32 *y)
{
    FUNCTION_MARKER(0x80012780u, "SLES_007.30");
    allocation = (uint16)allocation;
    if (allocation >= 10u)
    {
        *x = (uint16)(allocation - 10u) + 6u;
        *y = 256u;
    }
    else
    {
        *x = allocation + 6u;
        *y = 0;
    }
    *x <<= 6;
    return *x;
}

void sub_80013B64(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x80013B64u, "SLES_007.30");
    w_u8(0x800BF1E8u, a1);
    w_u8(0x800BF244u, a1);
    w_u8(0x800BF1E9u, a2);
    w_u8(0x800BF1EAu, a3);
    w_u8(0x800BF1EBu, a4);
    w_u8(0x800BF245u, a2);
    w_u8(0x800BF246u, a3);
    w_u8(0x800BF247u, a4);
}

uint32 sub_80044734(void)
{
    FUNCTION_MARKER(0x80044734, "SLES_007.30");
    uint32 i;
    for (i = 66u; i < 80u; ++i)
        sub_8004469C(i);
    w_u16(0x80071734u, 0xFFFFu);
    return 0xFFFFFFFFu;
}

uint32 sub_8002B134(void)
{
    FUNCTION_MARKER(0x8002B134, "SLES_007.30");
    uint32 i;
    w_u8(0x80071730u, 0);
    for (i = 0; i < 4u; ++i)
        w_u16(0x800BD3BEu + 24u * i, 0);
    return 0;
}

uint32 sub_800574D4(void)
{
    FUNCTION_MARKER(0x800574D4, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 32; ++i)
        sub_800573EC(i);
    return 0;
}

uint32 sub_8001496C(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8001496Cu, "SLES_007.30");
    uint32 offset = 2u * (uint16)a1, result;
    w_u8(a2, r_u8(0x80068550u + offset));
    result = r_u8(0x80068551u + offset);
    w_u8(a3, result);
    return result;
}

#if 0 /* Replaced card or fullscreen I/O */
uint32 sub_8005A7A0(uint32 a1)
{
    a1 = (uint16)a1;
    return r_u16(0x80071A58u) ? (uint16)((3u * a1) >> 1) : a1;
}
#endif

uint32 sub_80031154(void)
{
    FUNCTION_MARKER(0x80031154, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 8u; ++i)
        w_u32(0x800BD408u + 4u * i, 0);
    return 0;
}

uint32 sub_800129B4(uint32 a1)
{
    FUNCTION_MARKER(0x800129B4u, "SLES_007.30");
    uint32 i;
    for (i = 0; i < 8192u; ++i, a1 += 4u)
        w_u32(a1, r_u32(a1) ^ 0x12345678u);
    return 0;
}

uint32 sub_8004496C(void)
{
    FUNCTION_MARKER(0x8004496C, "SLES_007.30");
    uint32 index = (uint16)sub_800448F4();
    w_u8(0x800AEEB0u + index, 1);
    return index;
}

void sub_800449A0(uint32 channel)
{
    FUNCTION_MARKER(0x800449A0, "SLES_007.30");
    w_u8(0x800AEEB0u + (uint16)channel, 0);
}

void sub_8002046C(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8002046C, "SLES_007.30");
    w_u32(0x800BC07Cu, a1);
    w_u32(0x800BC080u, a2);
    w_u32(0x800BC084u, a3);
    w_u32(0x800BC088u, a3);
    w_u32(0x800BC08Cu, a3);
}

uint32 sub_80011B8C(void)
{
    FUNCTION_MARKER(0x80011B8Cu, "SLES_007.30");
    uint32 index = r_u16(0x800719FCu), result = r_u16(0x800BF5E0u + 2u * (uint8)index);
    w_u16(0x800719FCu, index + 1u);
    return result;
}

uint32 sub_80059B88(void)
{
    FUNCTION_MARKER(0x80059B88, "SLES_007.30");
    return sub_80059C50(0x8006A000);
}

uint32 sub_800455DC(void)
{
    FUNCTION_MARKER(0x800455DC, "SLES_007.30");
    return spu_set_key(0, 0xFFFFFF);
}

#if 0 /* Replaced card or fullscreen I/O */
uint32 sub_8005A7D8(void)
{
    return r_u16(0x80071A58u) ? 3u : 2u;
}
#endif

uint32 sub_800471B4(void)
{
    FUNCTION_MARKER(0x800471B4, "SLES_007.30");
    uint32 result = sub_80011A98(32);
    w_u16(result + 28, 0);
    return result;
}

uint32 sub_80011DC0(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80011DC0u, "SLES_007.30");
    uint32 result = (uint16)a1 >> 6;
    w_u32(a3, result);
    w_u32(a2, 16u * (a1 & 63u));
    return result;
}

void sub_80047590(void)
{
    FUNCTION_MARKER(0x80047590, "SLES_007.30");
    w_u16(0x80071688, 0);
    w_u16(0x80071668, 0);
}

uint32 sub_80018E88(uint32 a1)
{
    FUNCTION_MARKER(0x80018E88, "SLES_007.30");
    uint32 result = r_u16(a1 + 8u), previous = r_u16(a1 + 6u);
    w_u16(a1 + 6u, result);
    w_u16(a1 + 8u, previous);
    return result;
}
