#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"

/* Unverified draft C; integration deferred */
/* TODO: Missing external boundaries require fail-fast during integration */
extern uint32 sub_80044F58(uint32 volume);
extern uint32 sub_80066888(uint32 delay);
extern void nullsub_2(void);
extern uint32 sub_8005D138(uint32 vector, uint32 matrix);
extern uint32 sub_8005CDD8(uint32 matrix, uint32 vector, uint32 result);
extern void draft_gte_control(uint32 index, uint32 value);
extern void draft_gte_data(uint32 index, uint32 value);
extern void draft_gte_command(uint32 opcode);
extern uint32 draft_gte_read(uint32 index);

uint32 sub_8002292C(uint32 a1)
{
    FUNCTION_MARKER(0x8002292C, "SLES_007.30");
    uint16 count[4];
    uint32 result = sub_8004E0A0((uint16)a1), destination;
    if ((sint32)result < 0)
        return result;
    sub_8004DD18(draft_local_address(count, sizeof(count)), 2u);
    destination = sub_80011A98(28u * count[0]);
    w_u32(0x8007167Cu, destination);
    result = sub_8004DD18(destination, 28u * count[0]);
    nullsub_2();
    return result;
}

uint32 sub_8004F8BC(void)
{
    FUNCTION_MARKER(0x8004F8BC, "SLES_007.30");
    uint32 value, tens, units;
    if (r_u16(0x80071828))
    {
        w_u16(0x80071750, r_u16(0x80071750) + 1);
        if (r_u16(0x80071750) == 512)
        {
            value = r_u16(0x80071940);
            if (value)
                w_u16(0x80071940, value - 1);
            w_u16(0x80071750, 0);
        }
    }
    value = r_u16(0x80071940);
    tens = value / 10;
    units = value % 10;
    if (value < 10)
    {
        sub_800180D4(164, 40, 1, tens + 245, 128, 0, 0);
        return sub_800180D4(192, 40, 1, units + 245, 128, 0, 0);
    }
    sub_80017FB0(164, 40, 1, tens + 245);
    return sub_80017FB0(192, 40, 1, units + 245);
}

uint32 sub_800519E4(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x800519E4, "SLES_007.30");
    sint32 acceleration = r_s16(a1 + 4);
    uint32 velocity = r_u32(a1) + acceleration, position;
    uint32 result, force, sound, channel;
    w_u16(a1 + 6, 0);
    w_u32(a1, velocity);
    position = r_u32(a2 + 4) + ((sint32)velocity >> 3);
    w_u32(a2 + 4, position);
    result = (sint32)position < (sint32)a3;
    if ((sint32)r_u32(a1) > 0 && !result)
    {
        w_u32(a2 + 4, a3);
        result = 1;
        if ((sint32)r_u32(a1) >= 1025 && (uint16)a4)
        {
            w_u32(0x1F80002C, 5);
            w_u32(0x1F800028, 0);
            w_u32(0x1F800030, 0);
            sub_80022F08(a2, 0x1F800028, 5, 5, 3);
            sub_8004EC38(4);
            force = r_u32(a1) << 2;
            if ((sint32)force >= 16001)
                force = 16000;
            channel = (uint16)sub_800448F4();
            sound = (uint16)sub_80044F58(force);
            sub_8004486C(1, channel, 1, 800, sound, r_u16(0x80071A20));
        }
        w_u32(a1, 0);
        w_u16(a1 + 6, 1);
    }
    return result;
}

void sub_8004EDD8(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 character, glyph;
    FUNCTION_MARKER(0x8004EDD8, "SLES_007.30");
    character = r_u8(a3++);
    if (!character)
        return;
    do
    {
        glyph = 0xFFFFu;
        if (character - 65u < 26u)
            glyph = character - 65u;
        if (character - 97u < 26u)
            glyph = character - 64u;
        switch (character)
        {
            case '#':
                glyph = 26;
                break;
            case '.':
                glyph = 27;
                break;
            case ':':
                glyph = 28;
                break;
            case ',':
                glyph = 29;
                break;
            case '!':
                glyph = 30;
                break;
            case '?':
                glyph = 31;
                break;
            case '%':
                glyph = 32;
                break;
        }
        if (character - 48u < 10u)
            glyph = character + 11u;
        if (glyph != 0xFFFFu)
            sub_80017FB0((sint16)a1, (sint16)a2, 1, glyph);
        a1 = (uint16)(a1 + 8u);
        character = r_u8(a3++);
    } while (character);
}

uint32 sub_8001A694(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8001A694, "SLES_007.30");
    uint32 x = r_u32(a1 + 64u), z = r_u32(a1 + 72u), projected;
    uint16 radius = (uint16)a2, negative = (uint16)(0u - a2);
    if ((sint32)x < 0)
        x = 0u - x;
    if ((sint32)z < 0)
        z = 0u - z;
    if ((sint32)(x + z) > 60000)
        return 1;
    draft_gte_control(1, 0);
    draft_gte_control(3, 0);
    draft_gte_control(0, 4096);
    draft_gte_control(2, 4096);
    draft_gte_control(4, 4096);
    draft_gte_control(5, r_u32(a1 + 64u));
    draft_gte_control(6, r_u32(a1 + 68u));
    draft_gte_control(7, r_u32(a1 + 72u));
    draft_gte_data(0, negative | ((uint32)negative << 16));
    /* VZ0 consumes only the initialized low halfword */
    draft_gte_data(1, radius);
    draft_gte_command(0x180001u);
    projected = draft_gte_read(14);
    if ((sint16)projected >= 384 || (sint16)(projected >> 16) >= 252)
        return 1;
    draft_gte_data(0, radius | ((uint32)radius << 16));
    draft_gte_command(0x180001u);
    projected = draft_gte_read(14);
    return (sint16)projected < 0 || (sint16)(projected >> 16) < 0;
}

uint32 sub_800528E8(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x800528E8, "SLES_007.30");
    uint32 animation = a2 & 0x7FFF, flagged = a2 & 0x8000, index, root, result;
    if (!flagged)
        sub_800527C8(a1, a2, a3);
    w_u16(a1 + 246, animation);
    index = (uint16)(r_u8(a1 + 212) + 3 * animation);
    root = r_u32(r_u32(a1 + 52));
    sub_8001A2FC(r_u16(0x800693FC + 2 * index), root + 1512);
    root = r_u32(r_u32(a1 + 52));
    sub_8001A2FC(r_u16(0x8006946C + 2 * index), root + 1344);
    root = r_u32(r_u32(a1 + 52));
    result = sub_8001A2FC(r_u16(0x80069434 + 2 * index), root + 1176);
    if (!flagged && animation)
    {
        sub_800513CC(a1, 38);
        result = r_u16(a1 + 228);
        w_u16(a1 + 278, 30);
        result |= 0xF000;
        w_u16(a1 + 228, result);
    }
    w_u8(a1 + 281, 0);
    w_u16(a1 + 248, a3);
    return result;
}

void sub_8004DE84(uint32 amount)
{
    FUNCTION_MARKER(0x8004DE84, "SLES_007.30");
    uint32 valid, cursor, available, remaining, position, whole, remainder, sector, buffer;
    sint32 sectors;
    if (!amount)
        return;
    valid = r_u32(0x8007159C);
    cursor = r_u32(0x80071814);
    available = valid - cursor;
    if ((sint32)available < (sint32)amount)
    {
        remaining = amount - available;
        position = r_u32(0x800717E8);
        w_u32(0x80071814, available + cursor);
        position += available;
        w_u32(0x800717E8, position);
        sectors = (sint32)remaining / 2048;
        whole = (uint32)sectors << 11;
        remainder = remaining - whole;
        sector = r_u32(0x800718FC);
        w_u32(0x800717E8, whole + position);
        w_u32(0x800718FC, (uint32)sectors + sector);
        if (remainder)
        {
            buffer = sub_80011A98(remainder);
            sub_8004DD18(buffer, remainder);
            sub_80011AF8(buffer);
        }
    }
    else
    {
        position = r_u32(0x800717E8);
        w_u32(0x80071814, amount + cursor);
        w_u32(0x800717E8, amount + position);
    }
}

uint32 sub_8001F700(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8001F700, "SLES_007.30");
    uint32 index = (uint16)a1, table = 56u * (uint16)a2;
    uint32 source = r_u32(0x80071570u + 4u * index), base = r_u32(0x80071694u + 4u * index);
    uint32 destination_base = r_u32(0x800B0120u + table), count, i, destination, products[3], result = table;
    count = r_u16(source);
    source += 2u;
    for (i = 0; i < count; ++i, source += 8u, base += 8u)
    {
        destination = destination_base + 8u * r_u16(source);
        products[0] = (uint32)r_s16(source + 2u) * a3;
        products[1] = (uint32)r_s16(source + 4u) * a3;
        products[2] = (uint32)r_s16(source + 6u) * a3;
        w_u16(destination, r_u16(base) + (uint32)((sint32)products[0] >> 7));
        w_u16(destination + 2u, r_u16(base + 2u) + (uint32)((sint32)products[1] >> 7));
        result = r_u16(base + 4u) + (uint32)((sint32)products[2] >> 7);
        w_u16(destination + 4u, result);
    }
    return result;
}

uint32 sub_80026A88(void)
{
    FUNCTION_MARKER(0x80026A88, "SLES_007.30");
    uint32 i, item, id, result, first, second;
    if (r_u16(0x8007172Cu) >= 3u)
        return 0;
    for (i = 0; i < 16u; ++i)
    {
        item = 0x800BEE88u + 18u * i;
        id = r_u16(item);
        if (id == 0xFFFFu || (id != 1024u && r_u8(0x800C9D68u + id)))
            continue;
        first = r_u32(item + 10u);
        second = r_u32(item + 14u);
        w_u32(0x80071850u, first);
        w_u32(0x80071854u, second);
        result = sub_80024074((uint32)(sint32)(sint16)r_u16(item + 2u), (uint32)(sint32)(sint16)r_u16(item + 4u), r_u16(item + 6u), r_u16(item + 8u), id);
        w_u16(item, 0xFFFFu);
        return result;
    }
    return 0;
}

uint32 sub_800573EC(uint32 a1)
{
    FUNCTION_MARKER(0x800573EC, "SLES_007.30");
    uint32 object = 0x800BFD08 + 40 * (uint16)a1, result = r_u32(object);
    if (result)
    {
        sub_80011AF8(r_u32(r_u32(object + 4)));
        sub_80011AF8(r_u32(object + 4));
        sub_80011AF8(r_u32(object + 12));
        sub_80011AF8(r_u32(object + 16));
        sub_80011AF8(r_u32(object + 24));
        sub_80011AF8(r_u32(object + 28));
        result = sub_80011AF8(r_u32(object + 32));
        w_u32(object, 0);
    }
    return result;
}

uint32 sub_80051614(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80051614, "SLES_007.30");
    uint32 z;
    w_u16(0x1F800020, 0);
    w_u16(0x1F800022, a3);
    w_u16(0x1F800024, 0);
    sub_8005D138(0x1F800020, 0x1F800000);
    w_u16(0x1F800020, r_u16(a2 + 12));
    z = r_u16(a2 + 14);
    w_u16(0x1F800022, 0);
    w_u16(0x1F800024, z);
    sub_8005CDD8(0x1F800000, 0x1F800020, 0x1F800028);
    w_u32(a1, r_u32(a1) + r_u32(0x1F800028));
    w_u32(a1 + 8, r_u32(a1 + 8) + r_u32(0x1F800030));
    return r_u32(a2 + 12) != 0;
}

uint32 sub_80057954(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80057954, "SLES_007.30");
    uint32 count = (uint16)(r_u16(a1 + 2) - 1), source = a1 + 12;
    uint32 destination = source + 6 * (uint16)a2, i, source_value, destination_value;
    a2 = (uint16)a2;
    while (count)
    {
        destination += 8;
        for (i = 0; i < a2; ++i, source += 6, destination += 6)
        {
            source_value = r_u16(source);
            destination_value = r_u16(destination);
            w_u16(destination, destination_value + source_value);
            destination_value = r_u16(destination + 2);
            source_value = r_u16(source + 2);
            w_u16(destination + 2, destination_value + source_value);
            destination_value = r_u16(destination + 4);
            source_value = r_u16(source + 4);
            w_u16(destination + 4, destination_value + source_value);
        }
        count = (uint16)(count - 1);
        source += 8;
    }
    return count;
}

uint32 sub_8005129C(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8005129C, "SLES_007.30");
    sint16 local[4];
    uint32 index = (uint16)a1, left = r_u32(0x800718E4) + 8 * index;
    uint32 right = r_u32(0x80071954) + 8 * index;
    uint32 first = r_u32(left), end_first = r_u32(right);
    uint32 product = (end_first - first) * (sint16)a2;
    uint32 second = r_u32(left + 4), end_second = r_u32(right + 4);
    first += (sint32)product >> 7;
    product = (end_second - second) * (sint16)a2;
    local[0] = -1;
    w_u32(a3, first);
    second += (sint32)product >> 7;
    w_u32(a3 + 8, second);
    w_u32(a3 + 4, sub_80046324(first, second, draft_local_address(local, sizeof(local))));
    return r_s16(r_u32(0x800716D0) + 2 * index);
}

uint32 sub_8002B2A0(uint32 a1)
{
    FUNCTION_MARKER(0x8002B2A0, "SLES_007.30");
    uint16 local[4];
    uint32 result = sub_8004E0A0((uint16)a1), i, address;
    if ((sint32)result < 0)
        return result;
    sub_8004DD18(draft_local_address(local, sizeof(local)), 2);
    if (local[0])
        sub_8004DD18(0x800B7120u, 2u * local[0]);
    for (i = 0; i < local[0]; ++i)
    {
        address = 0x800B7120u + 2u * i;
        w_u16(address, sub_800127C8(r_u16(address), 0xFFFFu));
    }
    nullsub_2();
    return i < local[0];
}

#if 0 /* Replaced card or fullscreen I/O */
uint32 sub_8005A47C(uint32 a1)
{
    uint32 attempts, rounds;
    for (rounds = 0; rounds < 6u; ++rounds)
    {
        for (attempts = 0; !CdControl(21, (uint8 *)legend_native_pointer(a1, sizeof(CdlLOC)), NULL); ++attempts)
            if (attempts + 1u == 5u)
                return 0;
        if (rounds + 1u == 6u)
            break;
        if (sub_80066888(448))
            return 1;
    }
    return 0;
}
#endif

uint32 sub_8004B87C(void)
{
    FUNCTION_MARKER(0x8004B87C, "SLES_007.30");
    static const uint32 clear[] = {0x800719AC, 0x80071578, 0x800715DC, 0x800716F0, 0x80071A54, 0x8007162C, 0x800719A0, 0x80071564, 0x800715D0, 0x800716DC, 0x80071A4C, 0x8007161C, 0x800717D0};
    uint32 i;
    w_u16(0x80071A2C, 128);
    w_u16(0x800715EC, 128);
    w_u16(0x80071964, 0xEA60);
    w_u16(0x800719C4, 1);
    w_u16(0x800717F0, 2);
    for (i = 0; i < sizeof(clear) / sizeof(clear[0]); ++i)
        w_u16(clear[i], 0);
    w_u16(0x800C0550, 0xFFFF);
    return 0xFFFF;
}

uint32 sub_80018CFC(uint32 a1)
{
    FUNCTION_MARKER(0x80018CFC, "SLES_007.30");
    uint32 object = 0x800B0120u + 56u * (uint16)a1, result = 7u * (uint16)a1, pointer;
    pointer = r_u32(object);
    if (pointer)
    {
        result = sub_80011AF8(pointer);
        w_u32(object, 0);
    }
    pointer = r_u32(object + 4u);
    if (pointer)
        result = sub_80011AF8(pointer);
    pointer = r_u32(object + 12u);
    w_u32(object + 4u, 0);
    if (pointer)
        result = sub_80011AF8(pointer);
    w_u32(object + 12u, 0);
    return result;
}

void sub_8004EC74(void)
{
    FUNCTION_MARKER(0x8004EC74, "SLES_007.30");
    sint32 increment = r_s16(0x80071808), position;
    if (!increment)
        return;
    position = (sint16)(r_u16(0x800717F4) + increment);
    w_u16(0x800717F4, position);
    if (increment > 0)
    {
        if (position >= increment)
            w_u16(0x80071808, 1 - increment);
    }
    else if (increment >= position)
        w_u16(0x80071808, ~increment);
    if (!r_u16(0x80071808))
        w_u16(0x800717F4, 0);
    sub_8005D108(192, 120 + r_s16(0x800717F4));
}
