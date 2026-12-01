#include "psx.h"
#include "game_draft_signatures.h"

extern void sub_800449A0(uint32 channel);

static void special_copy_player(uint32 destination, uint32 source)
{
    uint32 offset;
    for (offset = 0; offset < 288u; offset += 16u)
    {
        uint32 a = r_u32(source + offset), b = r_u32(source + offset + 4u);
        uint32 c = r_u32(source + offset + 8u), d = r_u32(source + offset + 12u);
        w_u32(destination + offset, a);
        w_u32(destination + offset + 4u, b);
        w_u32(destination + offset + 8u, c);
        w_u32(destination + offset + 12u, d);
    }
}

uint32 sub_8003278C(uint32 pitch)
{
    FUNCTION_MARKER(0x8003278C, "SLES_007.30");
    uint32 channel = (uint16)sub_800448F4();
    uint32 volume = (uint16)sub_80044F58(16000);
    return sub_8004486C(1, channel, 24, (uint16)pitch, volume, r_u16(0x80071A20));
}

void sub_80056A5C(uint32 player)
{
    FUNCTION_MARKER(0x80056A5C, "SLES_007.30");
    uint32 active = r_u8(player + 240), kind, counter, channel;
    if (!active || (r_u16(0x8007199C) && active - 1 == (r_u16(0x80071928) ^ 1)))
        return;
    counter = r_u16(0x800718F8);
    kind = r_u16(0x800719F4);
    w_u16(0x800718F8, counter + 1);
    if (kind == 0)
        sub_80056324(player);
    else if (kind == 1)
        sub_8005653C(player);
    else if (kind == 2)
        sub_800567C4(player);
    if (!(r_u16(0x800718F8) & 3))
        sub_8003278C((sub_80011B8C() & 127) + 400);
    if (r_u16(0x800718F8) == 100)
    {
        w_u16(0x8007199C, 0);
        w_u8(0x80071544, 0);
        sub_800513CC(player, 0);
        sub_80022B24(0);
        sub_80013B64(1, 0, 0, 0);
        channel = r_u16(0x8007168C);
        w_u16(0x8007171C, 1);
        sub_800449A0(channel);
        sub_8004486C(4, r_u16(0x8007168C), 0, 0, 0, 0);
        w_u32(0x8007179C, r_u16(0x80071830));
        sub_80044FB0();
    }
    sub_80058484(player + 76, r_u32(player + 52));
    sub_800585D8(player + 76);
    sub_80052EE8(player);
}

uint32 sub_800571F0(void)
{
    FUNCTION_MARKER(0x800571F0, "SLES_007.30");
    uint32 temporary = sub_800119DC(288), i, player;
    special_copy_player(temporary, 0x800AFEC0);
    sub_80056A5C(temporary);
    special_copy_player(0x800AFEC0, temporary);
    special_copy_player(temporary, 0x800AFFE0);
    sub_80056A5C(temporary);
    special_copy_player(0x800AFFE0, temporary);
    sub_80011A70(288);
    for (i = 0; i < 2; ++i)
    {
        player = 0x800AFEC0 + 288 * i;
        if (r_u8(player + 240) && r_u8(player + 240) - 1 == r_u16(0x80071928))
        {
            sub_80046278(r_u16(player + 266));
            sub_8001DEB0(r_u32(r_u32(player + 52)));
        }
    }
    return 0;
}

void sub_800406B8(uint32 node)
{
    FUNCTION_MARKER(0x800406B8, "SLES_007.30");
    uint32 descriptor = r_u32(node + 12u), mesh = r_u32(descriptor);
    sub_80058484(node + 92u, descriptor);
    sub_80046278(r_u16(node + 224u));
    if (r_u16(0x800BFD2Cu + 40u * r_u16(node + 92u)) == 2u)
        sub_8001DEB0(mesh);
    else
        sub_8001C4B8(mesh);
}

void sub_8003F5E0(void)
{
    FUNCTION_MARKER(0x8003F5E0, "SLES_007.30");
    uint32 node = r_u32(0x80071868u);
    while (node)
    {
        uint32 kind = r_u32(node + 8u), next = r_u32(node + 4u);
        if (kind == 13u)
            sub_800406B8(node);
        node = next;
    }
}
