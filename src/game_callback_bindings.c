#include "psx.h"
#include "xport.h"
#include "game_draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
extern uint32 sub_80045208(void), sub_800452F4(void), sub_8004BFE4(void), sub_80014294(void);
extern uint32 sub_800CB02C(void);
extern uint32 legend_stage0_begin(void);

void nullsub_2(void)
{
    sub_8004E20C();
}

extern uint32 sub_80063C94(uint32, uint32, uint32);

uint32 sub_80045208(void)
{
    FUNCTION_MARKER(0x80045208, "SLES_007.30");
    uint32 i;
    volatile uint32 delay;
    for (i = 0; i < 24u; ++i)
    {
        w_u32(0x800C9E04u, 3);
        w_u32(0x800C9E00u, 1u << i);
        sub_800630B8(0x800C9E00u);
        for (delay = 1; delay <= 500u; ++delay)
        {
        }
        w_u16(0x800BECD0u + 4u * i, r_u16(0x800C9E08u));
        w_u16(0x800BECD2u + 4u * i, r_u16(0x800C9E0Au));
        w_u32(0x800C9E04u, 3);
        w_u32(0x800C9E00u, 1u << i);
        w_u16(0x800C9E08u, 0);
        w_u16(0x800C9E0Au, 0);
        sub_800628B8(0x800C9E00u);
        for (delay = 1; delay <= 500u; ++delay)
        {
        }
    }
    return i < 24u;
}

uint32 sub_800452F4(void)
{
    FUNCTION_MARKER(0x800452F4, "SLES_007.30");
    uint32 i;
    volatile uint32 delay;
    for (i = 0; i < 24u; ++i)
    {
        w_u32(0x800C9E04u, 3);
        w_u32(0x800C9E00u, 1u << i);
        w_u16(0x800C9E08u, r_u16(0x800BECD0u + 4u * i));
        w_u16(0x800C9E0Au, r_u16(0x800BECD2u + 4u * i));
        sub_800628B8(0x800C9E00u);
        for (delay = 1; delay <= 500u; ++delay)
        {
        }
    }
    return i < 24u;
}

uint32 sub_8004BFE4(void)
{
    FUNCTION_MARKER(0x8004BFE4, "SLES_007.30");
    return sub_8004486C(1, 1, 55, 1700, 20000, 512);
}

uint32 sub_80014294(void)
{
    FUNCTION_MARKER(0x80014294u, "SLES_007.30");
    while (!sub_80063C94(3, 0, 0))
    {
    }
    w_u8(0x80071540u, 1);
    return 1;
}

void sub_8004C7C4(uint32 player)
{
    FUNCTION_MARKER(0x8004C7C4, "SLES_007.30");
    uint32 held = 0x800, pad = 0x80071790 + 2 * (uint16)player;
    uint32 keys, first, second, width, half_width, brightness, frame, buffer;
    uint16 state = 0, choice = 0, done = 0;
    sub_80013B64(1, 0, 0, 32);
    sub_80045208();
    sub_80013F80();
    sub_8004BFE4();
    do
    {
        sub_80011BB8();
        sub_800139C0();
        sub_8005E4D0(r_u32(0x8007184C), 2500);
        keys = r_u16(pad);
        w_u16(pad, keys & ~held);
        held &= keys;
        if (state == 0)
        {
            first = r_u32(0x800689D0);
            width = sub_8004ED48(first);
            sub_8004EEFC(192 - ((sint32)width >> 1), 100, r_u32(0x800689D0), 128, 128, 128, 0);
            keys = r_u16(pad);
            if (keys & 0x800)
            {
                done = 1;
                held = 0x800;
                sub_8004BFE4();
            }
            else if (keys & 0x100)
            {
                state = 1;
                held = 0x100;
                choice = 0;
                sub_8004BFE4();
            }
        }
        else if (state == 1)
        {
            brightness = choice == 0 ? 128 : 48;
            first = r_u32(0x800689D4);
            width = sub_8004ED48(first);
            second = r_u32(0x800689D8);
            width += sub_8004ED48(second) + 32;
            half_width = (uint32)((sint32)(width << 16) >> 17);
            sub_8004EEFC(192 - half_width, 100, r_u32(0x800689D4), brightness, 0, 0, 0);
            brightness = choice == 1 ? 128 : 48;
            width = sub_8004ED48(r_u32(0x800689D4));
            sub_8004EEFC(width - half_width + 224, 100, r_u32(0x800689D8), brightness, 0, 0, 0);
            if (r_u16(pad) & 0x8000)
            {
                choice = 0;
                held = 0xFFFF;
                sub_8004BFE4();
            }
            if (r_u16(pad) & 0x2000)
            {
                choice = 1;
                held = 0xFFFF;
                sub_8004BFE4();
            }
            if (r_u16(pad) & 0x40)
            {
                if (choice)
                {
                    state = 2;
                    held = 0xFFFF;
                    choice = 1;
                }
                else
                {
                    done = 1;
                    held = 0x840;
                }
                sub_8004BFE4();
            }
        }
        else if (state == 2)
        {
            first = r_u32(0x800689DC);
            width = sub_8004ED48(first);
            sub_8004EEFC(192 - ((sint32)width >> 1), 100, r_u32(0x800689DC), 128, 128, 128, 0);
            first = r_u32(0x800689E0);
            width = sub_8004ED48(first);
            second = r_u32(0x800689E4);
            width += sub_8004ED48(second) + 32;
            half_width = (uint32)((sint32)(width << 16) >> 17);
            brightness = choice == 0 ? 128 : 48;
            sub_8004EEFC(192 - half_width, 128, r_u32(0x800689E0), brightness, 0, 0, 0);
            brightness = choice == 1 ? 128 : 48;
            width = sub_8004ED48(r_u32(0x800689E0));
            sub_8004EEFC(width - half_width + 224, 128, r_u32(0x800689E4), brightness, 0, 0, 0);
            if (r_u16(pad) & 0x8000)
            {
                choice = 0;
                held = 0xFFFF;
                sub_8004BFE4();
            }
            if (r_u16(pad) & 0x2000)
            {
                choice = 1;
                held = 0xFFFF;
                sub_8004BFE4();
            }
            if (r_u16(pad) & 0x40)
            {
                done = 1;
                held = 0xFFFF;
                sub_8004BFE4();
                if (!choice)
                    w_u16(0x80071888, 1);
            }
        }
        sub_80044A5C(5);
        sub_8005DFE4(0);
        sub_8005B278(2);
        sub_80048180();
        sub_8005E814(r_u32(0x800719D4));
        sub_8005E648(r_u32(0x800719CC));
        sub_8005E5D8(r_u32(0x8007184C) + 9996);
        frame = r_u16(0x800719D0);
        buffer = r_u16(0x800715E8);
        w_u16(0x800719D0, frame + 1);
        w_u16(0x800715E8, buffer ^ 1);
    } while (!done || held);
    sub_80014294();
    sub_800452F4();
    sub_80013B64(1, 0, 0, 0);
}

uint32 sub_8004C020(uint32 slot, uint32 output)
{
    FUNCTION_MARKER(0x8004C020, "SLES_007.30");
    uint32 score = 0, i, rank = 0;
    for (i = 0; i < 6; ++i)
        score = 10 * score - 48 + r_u8(0x800AFFBA + 288 * (slot & 65535) + i);
    w_u32(output, score);
    for (i = 0; i < 10; ++i)
        if (r_s32(0x800AF6F8 + 12 * (9 - i)) < (sint32)score)
            rank = 10 - i;
    return rank & 255;
}

void sub_8004C0DC(uint32 slot, uint32 state, uint32 score)
{
    FUNCTION_MARKER(0x8004C0DC, "SLES_007.30");
    uint32 rank = (state - 1) & 255, held = 0, cursor = 0, done = 0, i, entry = 0x800AF6F0 + 12 * rank;
    uint32 player = 288 * (slot & 65535), pad = 0x80071790 + 2 * (slot & 65535);
    if (rank < 9)
        for (i = 9; i > rank; --i)
        {
            uint32 source = 0x800AF6E4 + 12 * i, destination = source + 12;
            uint32 a = r_u32(source), b = r_u32(source + 4), c = r_u32(source + 8);
            w_u32(destination, a);
            w_u32(destination + 4, b);
            w_u32(destination + 8, c);
        }
    w_u8(entry, r_u8(0x800AFF94 + player));
    {
        uint32 stage = r_u8(0x80071594);
        w_u32(entry + 8, score);
        w_u8(entry + 1, stage);
    }
    sub_80013B64(1, 0, 0, 32);
    sub_80045208();
    sub_80013F80();
    for (i = 0; i < 5; ++i)
        w_u8(entry + 2 + i, 46);
    do
    {
        uint32 keys, text, width, packet, phase, x, character, ordering, tag;
        uint32 frame, buffer;
        sub_80011BB8();
        sub_800139C0();
        sub_8005E4D0(r_u32(0x8007184C), 2500);
        keys = r_u16(pad);
        w_u16(pad, keys & ~held);
        held &= keys;
        text = r_u32(0x800689C0);
        width = sub_8004ED48(text);
        sub_8004EEFC(192 - ((sint32)width >> 1), 16, r_u32(0x800689C0), 128, 128, 128, 0);
        text = r_u32(0x800689C4 + 4 * (slot & 65535));
        width = sub_8004ED48(text);
        sub_8004EEFC(192 - ((sint32)width >> 1), 32, r_u32(0x800689C4 + 4 * (slot & 65535)), 128, 128, 128, 0);
        text = r_u32(0x800689CC);
        width = sub_8004ED48(text);
        sub_8004EEFC(192 - ((sint32)width >> 1), 64, r_u32(0x800689CC), 128, 128, 128, 0);
        sub_8004EEFC(176, 104, 0x800AFFBA + player, 128, 128, 128, 0);
        sub_80017FB0(128, 180, 1, 4 * r_u8(0x800AFF94 + player) + 118);
        sub_8004EEFC(176, 160, entry + 2, 128, 128, 128, 0);
        packet = r_u32(0x80071680);
        w_u32(0x80071680, packet + 40);
        w_u8(packet + 3, 5);
        w_u8(packet + 7, 40);
        phase = r_u16(0x800719D0) & 63;
        if (phase >= 32)
            phase = 64 - phase;
        w_u8(packet + 5, 2 * phase + 128);
        w_u8(packet + 4, 0);
        w_u8(packet + 6, 0);
        x = 16 * cursor + 176;
        ordering = r_u32(0x8007184C) + 32;
        w_u16(packet + 8, x);
        w_u16(packet + 16, x);
        tag = r_u32(packet);
        w_u16(packet + 10, 160);
        w_u16(packet + 12, x + 16);
        w_u16(packet + 14, 160);
        w_u16(packet + 18, 176);
        w_u16(packet + 20, x + 16);
        w_u16(packet + 22, 176);
        w_u32(packet, (tag & 0xFF000000) | (r_u32(ordering) & 0xFFFFFF));
        w_u32(ordering, (r_u32(ordering) & 0xFF000000) | (packet & 0xFFFFFF));
        if ((r_u16(pad) & 0x8000) && cursor)
        {
            --cursor;
            sub_8004BFE4();
            held = 0x8000;
        }
        if ((r_u16(pad) & 0x2000) && cursor < 4)
        {
            ++cursor;
            sub_8004BFE4();
            held = 0x2000;
        }
        keys = r_u16(pad);
        character = r_u8(entry + 2 + cursor);
        if (keys & 0x1000)
        {
            held = 0x1000;
            sub_8004BFE4();
            character = character == 46 ? 65 : character == 90 ? 46 : (character + 1) & 255;
        }
        if (r_u16(pad) & 0x4000)
        {
            held = 0x4000;
            sub_8004BFE4();
            character = character == 46 ? 90 : character == 65 ? 46 : (character - 1) & 255;
        }
        if (r_u16(pad) & 0x800)
        {
            held = 0x800;
            sub_8004BFE4();
            done = 1;
        }
        w_u8(entry + 2 + cursor, character);
        sub_80044A5C(5);
        sub_8005DFE4(0);
        sub_8005B278(2);
        sub_80048180();
        sub_8005E814(r_u32(0x800719D4));
        sub_8005E648(r_u32(0x800719CC));
        sub_8005E5D8(r_u32(0x8007184C) + 9996);
        frame = r_u16(0x800719D0);
        buffer = r_u16(0x800715E8);
        w_u16(0x800719D0, frame + 1);
        w_u16(0x800715E8, buffer ^ 1);
    } while (!done || held);
    sub_80014294();
    sub_800452F4();
    sub_80013B64(1, 0, 0, 0);
}

uint32 draft_guest_call0(uint32 target)
{
    if (target == 0x800CB02Cu && r_u32(0x80071588u) == 11u)
        return sub_800CB02C();
#if defined(_DEBUG)
    fprintf(stderr, "Legend unknown integer callback target 0x%08X\n", target);
    fflush(stderr);
#endif
    abort();
}

void draft_guest_call_void(uint32 target)
{
    if (r_u32(0x80071588) == 182)
    {
        switch (target)
        {
            case 0x800C9F14:
                legend_stage16_begin();
                return;
            case 0x800CA050:
                legend_stage17_begin();
                return;
            case 0x800CA2B8:
                legend_stage18_begin();
                return;
            case 0x800CA614:
                legend_stage19_begin();
                return;
            case 0x800CA968:
                legend_stage20_begin();
                return;
            case 0x800CAAF0:
                legend_stage21_begin();
                return;
        }
    }
    if (r_u32(0x80071588) == 174)
    {
        switch (target)
        {
            case 0x800C9EDC:
                legend_stage12_begin();
                return;
            case 0x800CA010:
                legend_stage13_begin();
                return;
            case 0x800CA2B8:
                legend_stage14_begin();
                return;
            case 0x800CA5F8:
                legend_stage15_begin();
                return;
        }
    }
    if (r_u32(0x80071588) == 168)
    {
        switch (target)
        {
            case 0x800C9F90:
                legend_stage8_begin();
                return;
            case 0x800CA220:
                legend_stage9_begin();
                return;
            case 0x800CA3AC:
                legend_stage10_begin();
                return;
            case 0x800CA750:
                legend_stage11_begin();
                return;
        }
    }
    if (r_u32(0x80071588) == 162 && target == 0x800CB038)
    {
        legend_gallery_run();
        return;
    }
    if (r_u32(0x80071588) == 160 && target == 0x800CA35C)
    {
        legend_stage5_begin();
        return;
    }
    if (r_u32(0x80071588) == 160 && target == 0x800CA5B8)
    {
        legend_stage6_begin();
        return;
    }
    if (r_u32(0x80071588) == 160 && target == 0x800CA180)
    {
        legend_stage4_begin();
        return;
    }
    if (r_u32(0x80071588) == 160 && target == 0x800CA0B4)
    {
        legend_stage4_tick();
        return;
    }
    if (r_u32(0x80071588) == 160 && target == 0x800C9EC0)
    {
        legend_stage3_begin();
        return;
    }
    if (r_u32(0x80071588u) == 154u && target == 0x800CA078u)
    {
        legend_stage1_begin();
        return;
    }
    if (r_u32(0x80071588u) == 154u && target == 0x800CA254u)
    {
        legend_stage2_begin();
        return;
    }
    if (target == 0x800C9EFCu && r_u32(0x80071588u) == 154u)
    {
        legend_stage0_begin();
        return;
    }
#if defined(_DEBUG)
    fprintf(stderr, "Legend unknown void callback target 0x%08X\n", target);
    fflush(stderr);
#endif
    abort();
}
