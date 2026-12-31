#include "hd.h"
#include "online_game.h"
#include "camera.h"
#include "lighting.h"
#include "display.h"
#include "psx_gpu.h"
#include "vid.h"
#include "vid_shadow.h"
#include "vid_psx_sampling.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum
{
    HD_HISTORY = 16384,
    HD_POSES = 8192,
    HD_POSES_PER_ROW = 128,
    HD_VERTEX_LIMIT = 65536,
    HD_VERTEX_SLOTS = HD_VERTEX_LIMIT * 2,
    HD_DIRECT = 32,
    HD_FILTER = 64,
    HD_RECEIVER = 128,
    HD_SHADOW_SIZE = 1024,
    HD_ACTOR_PASS = 16
};

typedef struct HD_TRANSFORM
{
    float row[3][4];
    float projection[4];
} HD_TRANSFORM;

typedef struct HD_POSE
{
    HD_TRANSFORM previous, current;
} HD_POSE;

typedef struct HD_FACE
{
    uintptr owner, key;
    float point[4][3];
    HD_TRANSFORM transform;
    uint32 count, filtered, cull, shadow, lit, panel, retiring, receiver;
    float color[4][3];
} HD_FACE;

typedef struct HD_RUN
{
    uint32 first, count, blend;
} HD_RUN;

static struct
{
    VID_TARGET *shadow_map;
    VID_SHADER *shadow_shader;
    VID_MATERIAL *shadow_material;
    HD_RUN *actors;
    uint32 actor_capacity, actor_count, skip, menu, filter;
    const MESH *root;
    uint32 actor_packets[FRAME_PACKET_BYTES / 4];
    uint8 filters[FRAME_PACKET_BYTES / 4];
    float sun[3][4];
    VID_SHADER *shader;
    VID_TEXTURE *vram;
    VID_MATERIAL *materials[16];
    MATRIXF view, aim, transform, light;
    const float (*positions)[3];
    uint16 angles[2];
    sint32 aim_valid;
    VID_GEOMETRY *mesh;
    VID_TEXTURE *poses;
    VID_INDEX *indices;
    VID_VERTEX16 *vertices;
    uint32 vertex_slots[HD_VERTEX_SLOTS];
    uint32 vertex_count, mesh_size, index_count;
    uintptr pose_owner[HD_POSES];
    uint32 pose_index;
    HD_POSE pose[HD_POSES];
    HD_RUN *runs;
    uint32 capacity, allocated, count, run_count;
    uint32 version[GPU_VRAM_HEIGHT];
    HD_FACE history[2][HD_HISTORY];
    HD_FACE *faces[FRAME_PACKET_BYTES / 4];
    HD_FACE *current, *previous;
    uint8 anchors[FRAME_PACKET_BYTES / 4];
    uint32 index, anchor, anchor_start, packet_anchor;
    sint32 active, ready, direct, retiring;
    float clear[3], margin;
    PSX_RECT area;
} hd;

static const char vertex_shader[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;"
                                    "layout(location=2) in vec4 aColor;layout(location=3) in vec4 aPrev;"
                                    "layout(location=4) in vec4 aStyle;layout(location=5) in uvec4 aTex;layout(location=6) in uvec2 aOld;"
                                    "uniform vec4 uDraw[5];uniform sampler2D uAux0;out vec3 vShadow;"
                                    "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;flat out vec4 style;"
                                    "vec3 projectPoint(vec3 p,int pose,int side,out vec3 q){q=vec3(0.0);"
                                    "if(pose==0)return vec3(p.xy,1.0);"
                                    "int x=((pose-1)%128)*8+side;int y=(pose-1)/128;"
                                    "vec4 v=vec4(p,1.0);"
                                    "q=vec3(dot(texelFetch(uAux0,ivec2(x,y),0),v),"
                                    "dot(texelFetch(uAux0,ivec2(x+1,y),0),v),dot(texelFetch(uAux0,ivec2(x+2,y),0),v));"
                                    "vec3 lens=texelFetch(uAux0,ivec2(x+3,y),0).xyz;"
                                    "float z=q.z;return vec3(lens.xy*z+lens.z*q.xy,z);}"
                                    "void main(){"
                                    "vec3 a,b;vec3 prev=projectPoint(aPrev.xyz+(floor(aStyle.yzw/4096.0)-2048.0)/2048.0,int(aPrev.w),0,a);"
                                    "vec3 curr=projectPoint(aPos.xyz+(mod(aStyle.yzw,4096.0)-2048.0)/2048.0,int(aPrev.w),4,b);"
                                    "vec3 p=mix(prev,curr,uDraw[0].x);"
                                    "vec4 q=vec4(mix(a,b,uDraw[0].x),1.0);"
                                    "vShadow=vec3(dot(uDraw[1],q),dot(uDraw[2],q),dot(uDraw[3],q));"
                                    "vec2 xy=p.xy;vec2 extent=uDraw[0].yz;float scale=uDraw[0].w;"
                                    "if(aPos.w==4.0||aPos.w==5.0){"
                                    "float anchor=aPos.w==4.0?0.5:1.0;"
                                    "xy.x=extent.x*(anchor*p.z+(xy.x/uDraw[4].z-anchor*p.z)*uDraw[4].w);}"
                                    "else if(aPos.w==1.0)xy.x*=scale;"
                                    "else if(aPos.w==2.0)xy.x=extent.x*p.z+(xy.x-extent.x*p.z)*scale;"
                                    "else if(aPos.w==0.0)xy.x=(xy.x-extent.x*0.5*p.z)*scale+extent.x*0.5*p.z;"
                                    "float z=aPrev.w==0.0?0.0:((65536.0+32.0)*p.z-2.0*65536.0*32.0)/(65536.0-32.0);gl_Position=vec4((xy/extent*2.0-p.z)*vec2(1.0,-1.0),z,p.z);"
                                    "if(uDraw[4].x>0.5)gl_Position=vec4(vShadow,1.0);vUV=aUV*0.5;vec3 last=vec3(aOld.x&255u,aOld.x>>8,aOld.y);vColor=vec4(mix(last,aColor.rgb,uDraw[0].x)/255.0,aStyle.x);vDepth=p.z;vFog=vec2(0.0);"
                                    "style=vec4(aTex.xy,aTex.z|(aTex.w>>10u)<<16u,aTex.w&1023u);}";

#define HD_SAMPLE "flat in vec4 style;" VID_PSX_SAMPLING_GLSL "uint vidPsxWord(ivec2 address){uvec2 b=uvec2(round(texelFetch(uTex,address,0).rg*255.0));return b.x|(b.y<<8);}"

static const char shadow_fragment[] = HD_SAMPLE "void main(){uvec4 s=uvec4(style);"
                                                "if((s.w&4u)!=0u && vidPsxDecode(s.x,s.y,ivec2(floor(vUV)))==0u)discard;"
                                                "outColor=vec4(0.0);}";

static const char fragment_shader[] = HD_SAMPLE VID_SHADOW_SAMPLING_GLSL "in vec3 vShadow;uniform highp sampler2DArrayShadow uAux1;uniform vec4 uDraw[5];"
                                                                         "vec4 filterTranslucent(vec2 coord,uint page,uint clut){"
                                                                         "vec2 p=coord-0.5,f=fract(p);ivec2 b=ivec2(floor(p));ivec4 region=ivec4(0,0,256,256);"
                                                                         "vec4 a=vidPsxTap(b,page,clut,region,0u,2u,false);"
                                                                         "vec4 c=vidPsxTap(b+ivec2(1,0),page,clut,region,0u,2u,false);"
                                                                         "vec4 d=vidPsxTap(b+ivec2(0,1),page,clut,region,0u,2u,false);"
                                                                         "vec4 e=vidPsxTap(b+ivec2(1,1),page,clut,region,0u,2u,false);"
                                                                         "vec4 t=mix(mix(a,c,f.x),mix(d,e,f.x),f.y);return vec4(t.rgb/max(t.a,0.00001),t.a);}"
                                                                         "float shadowLight(){vec3 p=vShadow*0.5+0.5;"
                                                                         "vec2 g=vidShadowGradient(dFdx(p),dFdy(p));"
                                                                         "float t=uDraw[4].y;vec2 edge=min(p.xy,1.0-p.xy);float d=min(edge.x,edge.y);"
                                                                         "if(t==0.0||d<=2.0*t||p.z<=0.0||p.z>=1.0)return 1.0;"
                                                                         "p.z-=t*(0.125+min(1.0,abs(g.x)+abs(g.y)));"
                                                                         "float vis=vidShadowTent3Array(uAux1,p,0.0,vec2(t),g);"
                                                                         "return mix(1.0,0.5+0.5*vis,smoothstep(2.0*t,16.0*t,d));}"
                                                                         "void main(){"
                                                                         "uvec4 s=uvec4(style);uint flags=s.w;vec3 color=vColor.rgb;float alpha=vColor.a;float light=(flags&128u)!=0u?shadowLight():1.0;"
                                                                         "if((flags&32u)!=0u){outColor=vidPsxColor(vidPsxWord(ivec2(floor(vUV))),0u,true);return;}"
                                                                         "if((flags&4u)!=0u){"
                                                                         "uvec2 uv=uvec2(ivec2(floor(vUV)));"
                                                                         "uvec2 mask=(uvec2(s.z,s.z>>5)&31u)<<3;"
                                                                         "uv=(uv&~mask)|((uvec2(s.z>>10,s.z>>15)<<3)&mask);"
                                                                         "uint word;"
                                                                         "vec2 coord=vec2(uv&255u)+fract(vUV);"
                                                                         "uint stp=(flags>>8)&3u;bool filterOn=(flags&64u)!=0u;"
                                                                         "vec4 texel;if(filterOn&&stp==2u&&((s.x>>5)&3u)!=0u){"
                                                                         "texel=vec4(vidPsxFilterAdditive(coord,s.x,s.y,ivec4(0,0,256,256),0u,stp),1.0);"
                                                                         "}else if(filterOn&&stp==2u){texel=filterTranslucent(coord,s.x,s.y);alpha*=texel.a;"
                                                                         "}else texel=vidPsxSample(coord,s.x,s.y,ivec4(0,0,256,256),0u,stp,"
                                                                         "filterOn,false,word);"
                                                                         "if(texel.a==0.0)discard;"
                                                                         "color=texel.rgb*((flags&1u)!=0u?vec3(1.0):color*(255.0/128.0));}"
                                                                         "outColor=vec4(light*min(color,vec3(1.0)),alpha);}";

static void hd_release(void)
{
    gpu_set_draw_observer(NULL, NULL);
    gpu_set_raster(1);
    if (hd.mesh)
        vid_mesh_free(hd.mesh);
    for (uint32 i = 0; i < 16; ++i)
    {
        if (hd.materials[i])
            vid_mat_free(hd.materials[i]);
    }
    if (hd.shadow_material)
        vid_mat_free(hd.shadow_material);
    if (hd.shadow_map)
        vid_target_free(hd.shadow_map);
    if (hd.shadow_shader)
        vid_shader_free(hd.shadow_shader);
    free(hd.actors);
    if (hd.shader)
        vid_shader_free(hd.shader);
    if (hd.vram)
        vid_tex_free(hd.vram);
    if (hd.poses)
        vid_tex_free(hd.poses);
    if (hd.indices)
        vid_index_free(hd.indices);
    free(hd.vertices);
    free(hd.runs);
    memset(&hd, 0, sizeof(hd));
}

static void hd_init(void)
{
    static const uint32 blends[] = {VID_BLEND_NONE, VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT};
    hd.shader = vid_shader_create(vertex_shader, fragment_shader);
    hd.vram = vid_tex_create(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT);
    hd.poses = vid_tex_create_fmt(8 * HD_POSES_PER_ROW, HD_POSES / HD_POSES_PER_ROW, VID_RGBA32F);
    hd.shadow_shader = vid_shader_create(vertex_shader, shadow_fragment);
    hd.shadow_map = vid_target_create_depth_array(HD_SHADOW_SIZE, 1);
    hd.shadow_material = vid_mat_create();
    if (!hd.shader || !hd.vram || !hd.poses || !hd.shadow_map || !hd.shadow_material || !hd.shadow_shader)
        abort();
    VID_MATERIAL_DATA *depth = vid_mat_data(hd.shadow_material);
    depth->shader = hd.shadow_shader;
    depth->texture = hd.vram;
    depth->aux[0] = hd.poses;
    depth->depth_test = depth->depth_write = 1;
    depth->depth_compare = VID_DEPTH_LEQUAL;
    depth->depth_bias_slope = 1;
    depth->depth_bias_units = 4;
    vid_mat_commit(hd.shadow_material);
    for (uint32 i = 0; i < 16; ++i)
    {
        hd.materials[i] = vid_mat_create();
        VID_MATERIAL_DATA *data = vid_mat_data(hd.materials[i]);
        data->shader = hd.shader;
        data->texture = hd.vram;
        data->aux[0] = hd.poses;
        data->aux[1] = vid_target_texture(hd.shadow_map);
        data->blend = blends[i % 4];
        data->depth_test = i >= 4;
        data->depth_write = i >= 4 && i % 4 == 0;
        data->depth_compare = VID_DEPTH_LEQUAL;
        data->cull = i >= 8 && i < 12;
        if (i >= 12)
        {
            data->depth_bias_slope = -1.0f;
            data->depth_bias_units = -2.0f;
            data->depth_write = 0;
        }

        data->filter = VID_FILTER_NEAREST;
        vid_mat_commit(hd.materials[i]);
    }
    xport_set_cleanup(hd_release);
}

static void hd_upload(void)
{
    uint8 *dst = vid_tex_data(hd.vram);
    uint32 first = GPU_VRAM_HEIGHT, last = 0;
    for (uint32 y = 0; y < GPU_VRAM_HEIGHT; ++y)
    {
        uint32 version = gpu_vram_row_version(y);
        if (hd.ready && hd.version[y] == version)
            continue;
        hd.version[y] = version;
        if (first > y)
            first = y;
        last = y + 1;
        for (uint32 i = y * GPU_VRAM_WIDTH; i < (y + 1) * GPU_VRAM_WIDTH; ++i)
        {
            dst[4 * i] = (uint8)VRAM[i];
            dst[4 * i + 1] = (uint8)(VRAM[i] >> 8);
        }
    }
    if (first < last)
        vid_tex_commit_rows(hd.vram, first, last - first);
    hd.ready = 1;
}

void hd_reset_history(void)
{
    memset(hd.history, 0, sizeof(hd.history));
    memset(hd.vertex_slots, 0, sizeof(hd.vertex_slots));
    hd.vertex_count = 0;
    hd.previous = hd.current = NULL;
}

static HD_FACE *hd_lookup(uint32 index, uintptr owner, uintptr identity)
{
    uint32 key = (uint32)((owner >> 4) ^ identity) * 2654435761u;
    for (uint32 i = 0; i < HD_HISTORY; ++i)
    {
        HD_FACE *item = &hd.history[index][(key + i) & (HD_HISTORY - 1)];
        if (!item->owner || (item->owner == owner && item->key == identity))
            return item;
    }
    return NULL;
}

static uint32 hd_packet_word(const void *packet)
{
    uint32 offset = (uint32)((const uint8 *)packet - (game_frame.packet_end - FRAME_PACKET_BYTES));
    if (offset >= FRAME_PACKET_BYTES || offset % 4)
        abort();
    return offset / 4;
}

void hd_anchor(uint32 anchor)
{
    if (!hd.active)
        return;
    uint32 end = (uint32)(game_frame.packet_cursor - (game_frame.packet_end - FRAME_PACKET_BYTES)) / 4;
    if (end > FRAME_PACKET_BYTES / 4 || end < hd.anchor_start)
        abort();
    memset(hd.anchors + hd.anchor_start, hd.anchor, end - hd.anchor_start);
    hd.anchor = anchor;
    hd.anchor_start = end;
}

void hd_forget_owner(const void *owner)
{
    if (!hd.active)
        return;
    for (uint32 i = 0; i < HD_HISTORY; ++i)
    {
        HD_FACE *face = &hd.history[hd.index ^ 1][i];
        if (face->owner == (uintptr)owner)
            face->count = 0;
    }
}

static HD_FACE *hd_new_face(const void *packet, const void *owner, uintptr key, uint32 count)
{
    HD_FACE *item = hd_lookup(hd.index, (uintptr)owner, key);
    // a source can be submitted several times with distinct transforms
    while (item && item->owner)
    {
        key += 0x9E3779B9u;
        item = hd_lookup(hd.index, (uintptr)owner, key);
    }
    if (!item)
        abort();
    item->owner = (uintptr)owner;
    item->key = key;
    item->count = count;
    if (packet)
        hd.faces[hd_packet_word(packet)] = item;
    return item;
}

sint32 hd_enabled(void)
{
    return hd.active;
}

#define HD_RAD (6.28318530718f / 4096.0f)

void hd_set_aim(void)
{
    VECTORF direction = {(sint32)(game_camera.focus.ux - game_camera.pos.ux), (sint32)(game_camera.focus.uy - game_camera.pos.uy), (sint32)(game_camera.focus.uz - game_camera.pos.uz)};
    VECTORF right = {direction.vz, 0, -direction.vx}, down;
    hd.aim_valid = NormalizeVectorf(&right, &right) > 0 && NormalizeVectorf(&direction, &direction) > 0;
    if (!hd.aim_valid)
        return;
    OuterProductf(&direction, &right, &down);
    hd.aim = (MATRIXF){
        .m = {{right.vx, right.vy, right.vz}, {down.vx, down.vy, down.vz}, {direction.vx, direction.vy, direction.vz}}
    };
    memcpy(hd.angles, game_camera.rot, sizeof(hd.angles));
}

void hd_set_view(void)
{
    const uint16 *r = game_camera.rot;
    if (hd.aim_valid && r[0] == hd.angles[0] && r[1] == hd.angles[1])
        hd.view = hd.aim;
    else
    {
        IdentityMatrixf(&hd.view);
        RotMatrixYf((r[1] & 4095) * HD_RAD, &hd.view);
        RotMatrixXf((r[0] & 4095) * HD_RAD, &hd.view);
    }
    RotMatrixZf((r[2] & 4095) * HD_RAD, &hd.view);
}

static void hd_relative(MATRIXF *matrix, const uint32 *origin)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        matrix->t[i] = origin ? (float)(sint32)(origin[i] - game_camera.pos.axis[i]) : 0;
    }
}

static float hd_clamp(float value, float limit)
{
    return value < 0 ? 0 : value > limit ? limit : value;
}

static void hd_light_matrix(const MATRIXF *model)
{
    MATRIXF directions = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        float yaw = (lighting.cur[i].yaw & 4095) * HD_RAD, pitch = (lighting.cur[i].pitch & 4095) * HD_RAD;
        directions.m[i][0] = -sinf(yaw) * cosf(pitch);
        directions.m[i][1] = -sinf(pitch);
        directions.m[i][2] = cosf(yaw) * cosf(pitch);
    }
    MulMatrix0f(&directions, model, &hd.light);
}

void hd_shade_face(const void *packet, const MODEL_FACE *face, const GEOMETRY_VERTEX *normals, uint32 group, uint32 vertex_lit, uint32 points)
{
    if (!hd.active || (hd.root && packet))
        return;
    HD_FACE *item = packet ? hd.faces[hd_packet_word(packet)] : hd.current;
    item->lit = 1;
    float extra[3] = {0};
    if (points)
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            const POINT_LIGHT *light = &lighting.points[i];
            if (!light->active)
                continue;
            float sq = 0;
            for (uint32 j = 0; j < 3; ++j)
            {
                float distance = (sint32)(lighting.object_pos[j] - light->pos.axis[j]);
                distance += (item->point[0][j] + item->point[1][j] + item->point[2][j]) / 3.0f;
                sq += distance * distance;
            }
            float weight = hd_clamp(1.0f - sqrtf(sq) / 4096.0f, 1);
            for (uint32 j = 0; j < 3; ++j)
            {
                extra[j] += weight * light->color[j];
            }
        }
    }
    for (uint32 i = 0; i < item->count; ++i)
    {
        FACE_COLOR base = face->color[group == 2 || group == 3 ? i : 0];
        if (vertex_lit && group != 2 && group != 3)
            base.packed = 0x969696;
        float rgb[3] = {base.r, base.g, base.b};
        if (normals)
        {
            const SVECTOR *n = &normals[vertex_lit ? face->vertex[i] : face->n].val;
            float intensity[3];
            for (uint32 j = 0; j < 3; ++j)
            {
                const float *row = hd.light.m[j];
                intensity[j] = hd_clamp((row[0] * n->vx + row[1] * n->vy + row[2] * n->vz) / 4096.0f, 8);
            }
            const float *v = item->point[i];
            const float *z = item->transform.row[2];
            float depth = z[0] * v[0] + z[1] * v[1] + z[2] * v[2] + z[3];
            // preserve SetFogFar and lighting_update_fog_and_tint in the original depth domain
            float ratio = hd_clamp(item->transform.projection[2] / fmaxf(depth, 1), 2);
            float fog = hd_clamp((sint32)xport_gte_read_control(28) / 16777216.0f + (sint16)xport_gte_read_control(27) * ratio / 256.0f, 1);
            for (uint32 j = 0; j < 3; ++j)
            {
                float light = (sint32)xport_gte_read_control(13 + j) / 4096.0f;
                for (uint32 k = 0; k < 3; ++k)
                {
                    light += lighting.colors.m[j][k] * intensity[k] / 4096.0f;
                }
                float color = rgb[j] * hd_clamp(light, 8);
                rgb[j] = color + fog * ((sint32)xport_gte_read_control(21 + j) / 16.0f - color);
            }
        }
        for (uint32 j = 0; j < 3; ++j)
        {
            item->color[i][j] = hd_clamp(rgb[j] + extra[j], 255);
        }
    }
}

void hd_set_world(const uint32 *origin)
{
    if (!hd.active)
        return;
    MATRIXF local;
    IdentityMatrixf(&local);
    hd.positions = NULL;
    hd_relative(&local, origin);
    hd_light_matrix(&local);
    CompMatrixf(&hd.view, &local, &hd.transform);
}

void hd_set_billboard(const uint32 *pos, const SVECTOR *rotation)
{
    if (!hd.active)
        return;
    hd_set_world(pos);
    if (rotation)
    {
        VECTORF angles = {rotation->vx * HD_RAD, rotation->vy * HD_RAD, rotation->vz * HD_RAD};
        RotMatrixf(&angles, &hd.transform);
    }
    else
    {
        MATRIXF identity;
        IdentityMatrixf(&identity);
        memcpy(hd.transform.m, identity.m, sizeof(identity.m));
    }
}

static void hd_build_bone(const MESH *mesh, MATRIXF *out)
{
    VECTORF angles = {((mesh->rot.axis[0] & 4095) + mesh->render_rot[0]) * HD_RAD, ((mesh->rot.axis[1] & 4095) + mesh->render_rot[1]) * HD_RAD, ((mesh->rot.axis[2] & 4095) + mesh->render_rot[2]) * HD_RAD};
    IdentityMatrixf(out);
    if (mesh->rot_order == 1)
        RotMatrixYXZf(&angles, out);
    else if (mesh->rot_order == 2)
    {
        RotMatrixYf(angles.vy, out);
        RotMatrixZf(angles.vz, out);
        RotMatrixXf(angles.vx, out);
    }
    else
        RotMatrixf(&angles, out);
    if (!mesh->parent)
    {
        hd_relative(out, mesh->pos.axis);
#if USE_NET
        online_game_predict(mesh, out->t);
#endif
    }
    else
    {
        MATRIXF parent;
        hd_build_bone(mesh->parent, &parent);
        for (uint32 i = 0; i < 3; ++i)
        {
            out->t[i] = (sint16)mesh->offset.axis[i] + mesh->render_offset[i];
        }
        CompMatrixf(&parent, out, out);
    }
}

void hd_set_mesh(const MESH *mesh, const uint32 *scale)
{
    if (!hd.active)
        return;
    MATRIXF model;
    hd.positions = mesh->model->render_vertices;
    hd_build_bone(mesh, &model);
    hd_light_matrix(&model);
    CompMatrixf(&hd.view, &model, &hd.transform);
    if (mesh->hidden)
        memcpy(hd.transform.m, hd.view.m, sizeof(hd.view.m));
    else if (scale)
    {
        VECTORF size = {(sint32)scale[0] / 4096.0f, (sint32)scale[1] / 4096.0f, (sint32)scale[2] / 4096.0f};
        ScaleMatrixf(&hd.transform, &size);
    }
}

sint32 hd_mesh_visible(const MESH *mesh, float radius)
{
    MATRIXF model, view;
    hd_build_bone(mesh, &model);
    CompMatrixf(&hd.view, &model, &view);
    float h = (uint16)xport_gte_read_control(26);
    float x = (sint32)xport_gte_read_control(24) / 65536.0f;
    float y = (sint32)xport_gte_read_control(25) / 65536.0f;
    float z = view.t[2] + radius;
    return h * (view.t[0] - radius) < (384 + hd.margin - x) * z && h * (view.t[0] + radius) >= -(x + hd.margin) * z && h * (view.t[1] - radius) < (252 - y) * z && h * (view.t[1] + radius) >= -y * z;
}

sint32 hd_face_visible(const GEOMETRY_VERTEX *vertices, const MODEL_FACE *face, uint32 count)
{
    float h = (uint16)xport_gte_read_control(26);
    float x = (sint32)xport_gte_read_control(24) / 65536.0f;
    float y = (sint32)xport_gte_read_control(25) / 65536.0f;
    uint32 outside = 31;
    for (uint32 i = 0; i < count; ++i)
    {
        const SVECTOR *v = &vertices[face->vertex[i]].val;
        VECTORF p = {v->vx, v->vy, v->vz};
        RotTransf(&hd.transform, &p, &p);
        float sx = x * p.vz + h * p.vx, sy = y * p.vz + h * p.vy;
        outside &= (sx < -hd.margin * p.vz) | ((sx > (384 + hd.margin) * p.vz) << 1) | ((sy < 0) << 2) | ((sy > 251 * p.vz) << 3) | ((p.vz < 32) << 4);
    }
    return !outside;
}

sint32 hd_front_face(const void *owner, sint32 area, const MODEL_FACE *face, const GEOMETRY_VERTEX *vertices, uint32 count)
{
    if (!hd.active || hd.root)
        return area > 0;
    hd.retiring = 0;
    VECTORF p[4];
    for (uint32 i = 0; i < count; ++i)
    {
        const SVECTOR *v = &vertices[face->vertex[i]].val;
        VECTORF point = {v->vx, v->vy, v->vz};
        if (hd.positions)
        {
            const float *f = hd.positions[face->vertex[i]];
            point = (VECTORF){f[0], f[1], f[2]};
        }
        RotTransf(&hd.transform, &point, &p[i]);
    }
    // both halves share edge 1-2, with opposite winding
    VECTORF edge = {p[2].vx - p[1].vx, p[2].vy - p[1].vy, p[2].vz - p[1].vz};
    for (uint32 i = 0; i < count; i += 3)
    {
        VECTORF side = {p[i].vx - p[1].vx, p[i].vy - p[1].vy, p[i].vz - p[1].vz}, n;
        OuterProductf(&edge, &side, &n);
        float dot = n.vx * p[1].vx + n.vy * p[1].vy + n.vz * p[1].vz;
        if ((i ? -dot : dot) >= 0)
            return 1;
    }
    // keep the preceding front face until the GPU crosses the silhouette
    HD_FACE *last = hd_lookup(hd.index ^ 1, (uintptr)owner, (uintptr)face);
    hd.retiring = last && last->count == count && !last->retiring;
    return hd.retiring;
}

void hd_prepare_polygon(uint32 *packet)
{
    if (!hd.active || !hd.current)
        return;
    // only the observer copy needs nondegenerate XY for the software packet decoder
    uint32 code = packet[1] >> 24;
    if ((code & 0xe0) != 0x20)
        return;
    uint32 stride = 1 + !!(code & 4) + !!(code & 16);
    uint32 count = 3 + !!(code & 8);
    if (count != hd.current->count || 2 + (count - 1) * stride > (packet[0] >> 24))
        return;
    for (uint32 i = 0; i < count; ++i)
    {
        packet[2 + i * stride] = (i & 1) | ((i >> 1) << 16);
    }
}

static void hd_transform(HD_FACE *item, const GEOMETRY_VERTEX *vertices, const uint16 *indices)
{
    HD_TRANSFORM *transform = &item->transform;
    for (uint32 i = 0; i < 3; ++i)
    {
        memcpy(transform->row[i], hd.transform.m[i], 3 * sizeof(float));
        transform->row[i][3] = hd.transform.t[i];
    }
    transform->projection[0] = (sint32)xport_gte_read_control(24) / 65536.0f;
    transform->projection[1] = (sint32)xport_gte_read_control(25) / 65536.0f;
    transform->projection[2] = (uint16)xport_gte_read_control(26);
    if (!vertices)
        return;
    for (uint32 j = 0; j < item->count; ++j)
    {
        for (uint32 k = 0; k < 3; ++k)
        {
            item->point[j][k] = hd.positions ? hd.positions[indices[j]][k] : (sint16)vertices[indices[j]].axis[k];
        }
    }
}

void hd_record_face(const void *packet, const void *owner, const MODEL_FACE *face, const GEOMETRY_VERTEX *vertices, uint32 count, uint32 cull)
{
    if (!hd.active)
        return;
    if (hd.root)
    {
        hd.actor_packets[hd_packet_word(packet)] = hd.actor_count;
        return;
    }
    HD_FACE *item = hd_new_face(packet, owner, (uintptr)face, count);
    item->receiver = hd.positions == NULL;
    item->filtered = 1;
    item->cull = cull;
    item->retiring = cull && hd.retiring;
    hd_transform(item, vertices, face->vertex);
}

void hd_record_quad(const void *packet, const void *owner, uint32 slot, const GEOMETRY_VERTEX *points)
{
    static const uint16 indices[] = {0, 1, 2, 3};
    if (!hd.active)
        return;
    HD_FACE *item = hd_new_face(packet, owner, slot, 4);
    item->filtered = 1;
    hd_transform(item, points, indices);
}

void hd_record_panel(const void *packet, const void *owner, const SVECTOR *angles, float depth, const GEOMETRY_VERTEX *points)
{
    if (!hd.active)
        return;
    VECTORF rotation = {angles->vx * HD_RAD, angles->vy * HD_RAD, angles->vz * HD_RAD};
    hd.positions = NULL;
    IdentityMatrixf(&hd.transform);
    RotMatrixf(&rotation, &hd.transform);
    hd.transform.t[2] = depth;
    hd_record_quad(packet, owner, 0, points);
    HD_FACE *item = hd.faces[hd_packet_word(packet)];
    item->panel = 1;
    item->filtered = 0;
}

void hd_record_flip(const void *packet, const void *owner, uint32 x, uint32 y, uint32 angle, uint32 width, uint32 height)
{
    if (!hd.active)
        return;
    HD_FACE *item = hd_new_face(packet, owner, x, 4);
    float radians = (angle & 4095) * HD_RAD;
    float w = (width - 1) * 0.5f * cosf(radians);
    float skew = -0.0625f * (width - 1) * sinf(radians);
    for (uint32 i = 0; i < 4; ++i)
    {
        item->point[i][0] = (sint32)x + (i & 1 ? w : -w);
        item->point[i][1] = (sint32)y - (i & 2 ? 0 : (sint32)height - 1) + (i == 0 || i == 3 ? skew : -skew);
    }
}

void hd_record_shadow(const void *packet, const void *owner, const GEOMETRY_VERTEX *points)
{
    if (!hd.active)
        return;
    hd_set_world(NULL);
    hd_record_quad(packet, owner, 0, points);
    hd.faces[hd_packet_word(packet)]->shadow = 1;
}

void hd_scale_billboard(float x, float y)
{
    if (!hd.active)
        return;
    hd.transform.m[0][0] = x;
    hd.transform.m[1][1] = y;
}

void hd_record_trail(const void *packet, const void *sample, const uint32 *origin, const float points[4][3])
{
    hd_set_world(origin);
    hd_record_quad(packet, sample, 0, NULL);
    memcpy(hd.faces[hd_packet_word(packet)]->point, points, sizeof(float) * 12);
}

void hd_record_water(const void *packet, const void *owner, const uint32 *center, const GEOMETRY_VERTEX *corners, uint32 row, uint32 column, const uint16 *height)
{
    if (!hd.active)
        return;
    hd_set_world(center);
    hd_record_quad(packet, owner, row * 8 + column, NULL);
    HD_FACE *item = hd.faces[hd_packet_word(packet)];
    for (uint32 i = 0; i < 4; ++i)
    {
        float u = (column + (i & 1)) / 8.0f, y = (float)(row + (i >> 1));
        for (uint32 k = 0; k < 3; ++k)
        {
            float v = y / (!height && k == 1 ? 9 - y : 4);
            float a = (sint16)corners[0].axis[k], b = (sint16)corners[1].axis[k];
            a += v * ((sint16)corners[2].axis[k] - a);
            b += v * ((sint16)corners[3].axis[k] - b);
            item->point[i][k] = a + u * (b - a);
        }
        if (height)
            item->point[i][1] += (sint16)height[(column + 2 * row + i) & 3];
    }
}

static uint32 hd_pose_index(const HD_FACE *a, const HD_FACE *b)
{
    if (!b->transform.projection[2])
        return 0;
    HD_POSE pose = {a->transform, b->transform};
    uint32 key = (uint32)(b->owner >> 4) * 2654435761u;
    for (uint32 n = 0; n < HD_POSES; ++n)
    {
        uint32 i = (key + n) & (HD_POSES - 1);
        if (!hd.pose_owner[i])
        {
            hd.pose_owner[i] = b->owner;
            hd.pose[i] = pose;
            return i + 1;
        }
        if (hd.pose_owner[i] == b->owner && !memcmp(&hd.pose[i], &pose, sizeof(pose)))
            return i + 1;
    }
    abort();
}

static void hd_bind_face(HD_FACE *face)
{
    hd.current = face;
    hd.previous = NULL;
    hd.pose_index = 0;
    if (face)
    {
        HD_FACE *last = hd_lookup(hd.index ^ 1, face->owner, face->key);
        if (last && last->count == face->count)
        {
            const HD_TRANSFORM *a = &last->transform, *b = &face->transform;
            if (fabsf(a->row[0][3] - b->row[0][3]) < 4096 && fabsf(a->row[1][3] - b->row[1][3]) < 4096 && fabsf(a->row[2][3] - b->row[2][3]) < 4096 && a->projection[2] == b->projection[2])
                hd.previous = last;
        }
        hd.pose_index = hd_pose_index(hd.previous ? hd.previous : face, face);
    }
}

void hd_select_face(uint32 offset)
{
    if (!hd.active)
        return;
    uint32 word = offset / 4;
    hd.packet_anchor = hd.anchors[word];
    hd.filter = hd.filters[word];
    hd_bind_face(hd.faces[word]);
    hd.skip = hd.actor_packets[word];
    if (hd.skip)
    {
        HD_RUN *actor = &hd.actors[hd.skip - 1];
        // keep the original position in the ordering table for the whole skeleton
        if (actor->count && !actor->blend)
        {
            actor->blend = HD_ACTOR_PASS;
            hd.runs[hd.run_count++] = *actor;
        }
    }
}

static VID_VERTEX16 *hd_reserve(uint32 count, uint32 blend)
{
    if (hd.count + count > hd.capacity)
    {
        hd.capacity = hd.capacity ? 2 * hd.capacity : 4096;
        hd.vertices = realloc(hd.vertices, hd.capacity * sizeof(*hd.vertices));
        hd.runs = realloc(hd.runs, hd.capacity / 3 * sizeof(*hd.runs));
        if (!hd.vertices || !hd.runs)
            abort();
    }
    // model ranges enter the draw list only during ordering table traversal
    if (!hd.root)
    {
        if (!hd.run_count || hd.runs[hd.run_count - 1].blend != blend)
            hd.runs[hd.run_count++] = (HD_RUN){hd.count, 0, blend};
        hd.runs[hd.run_count - 1].count += count;
    }
    hd.count += count;
    return hd.vertices + hd.count - count;
}

static void hd_emit(const GpuDrawPrimitive *draw, uint32 blend, uint32 stp)
{
    static const uint32 quad[] = {0, 1, 2, 1, 3, 2};
    uint32 count = draw->count == 3 ? 3 : 6;
    uint32 pass = hd.pose_index && !hd.current->panel ? (hd.current->shadow ? 12 : hd.current->cull ? 8 : 4) : 0;
    VID_VERTEX16 *out = hd_reserve(count, pass + blend);
    uint32 part;
    if (hd.root)
        part = 0;
    else
        gpu_draw_observer_source(&part);
    float alpha = blend == 1 ? 0.5f : blend == 2 && ((draw->page >> 5) & 3) == 3 ? 0.25f : 1.0f;
    uint32 flags = draw->flags | (stp << 8);
    if (hd.filter || (draw->flags & GPU_DRAW_BLEND && draw->flags & GPU_DRAW_TEXTURE))
        flags |= HD_FILTER;
    if (hd.current && hd.current->receiver)
        flags |= HD_RECEIVER;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 j = part && pass && count == 3 && i < 2 ? 1 - i : quad[i];
        const GpuDrawVertex *v = &draw->vertex[draw->count == 2 ? j & 1 : j];
        sint32 x = v->x - hd.area.x, y = v->y - hd.area.y;
        uint32 layout = hd.packet_anchor;
        if (layout == HD_PLAYER_RIGHT)
        {
            // paired origins sum to 248, portrait starts at -2 and gauge ends at +110
            x += hd.area.w - (248 - 2 + 110);
            layout = HD_RIGHT;
        }
        if (draw->count == 2)
        {
            sint32 dx = draw->vertex[1].x - draw->vertex[0].x;
            sint32 dy = draw->vertex[1].y - draw->vertex[0].y;
            if (abs(dx) >= abs(dy))
            {
                x += (j & 1) == (dx >= 0);
                y += j >> 1;
            }
            else
            {
                y += (j & 1) == (dy >= 0);
                x += j >> 1;
            }
        }
        float pixel[3] = {(float)x, (float)y, 0};
        const float *a = pixel, *b = pixel;
        uint32 pose = 0;
        if (hd.current && (draw->count == 3 || hd.root) && j + part < hd.current->count)
        {
            b = hd.current->point[j + part];
            a = hd.previous ? hd.previous->point[j + part] : b;
            pose = hd.pose_index;
            if (hd.current->filtered)
                flags |= HD_FILTER;
        }
        else if (hd.direct || (draw->count == 4 && draw->vertex[3].x - draw->vertex[0].x >= hd.area.w))
            layout = HD_FILL;
        sint32 offset = draw->count == 3 || hd.root;
        out[i] = (VID_VERTEX16){
            .pos = {(sint16)b[0], (sint16)b[1], (sint16)b[2], (sint16)layout},
              .uv = {(sint16)(2 * v->u + offset), (sint16)(2 * v->v + offset)},
              .color = {(uint8)(v->rgb >> 16), (uint8)(v->rgb >> 8), (uint8)v->rgb, 255},
              .n = {(sint16)a[0], (sint16)a[1], (sint16)a[2], (sint16)pose},
              .extra = {alpha},
              .tex = {draw->page, draw->clut, (uint16)draw->texture_window, (uint16)(flags | ((draw->texture_window >> 16) & 15) << 10)}
        };
        uint8 old[3];
        for (uint32 k = 0; k < 3; ++k)
        {
            // pack two signed fractional components exactly in one float attribute
            sint32 prev = (sint32)((a[k] - out[i].n[k]) * 2048);
            sint32 curr = (sint32)((b[k] - out[i].pos[k]) * 2048);
            out[i].extra[1 + k] = (float)((prev + 2048) * 4096 + curr + 2048);
            if (pose && hd.current->lit)
                out[i].color[k] = (uint8)(hd.current->color[j + part][k] + 0.5f);
            old[k] = pose && hd.previous && hd.previous->lit && hd.current->lit ? (uint8)(hd.previous->color[j + part][k] + 0.5f) : out[i].color[k];
        }
        out[i].rect[0] = old[0] | (old[1] << 8);
        out[i].rect[1] = old[2];
    }
}

sint32 hd_scanout_width(void)
{
    PSX_RECT scanout;
    return gpu_get_scanout_rect(&scanout) && scanout.w > 0 ? scanout.w : game_frame.active_disp->disp.w;
}

void hd_set_menu(void)
{
    hd.menu = 1;
}

void hd_filter_packet(const void *packet)
{
    if (hd.active)
        hd.filters[hd_packet_word(packet)] = 1;
}

static void hd_shadow_projection(void)
{
    // positive Y points down, tilt the sunlight slightly toward positive X
    const VECTORF basis[3] = {
        {0.98386991f, -0.17888544f, 0},
        {0,           0,            1},
        {0.17888544f, 0.98386991f,  0},
    };
    const float radius = 6144.0f;
    const float step = 2.0f * radius / HD_SHADOW_SIZE;
    VECTORF focus = {game_camera.focus.x, game_camera.focus.y, game_camera.focus.z};
    VECTORF camera = {game_camera.pos.x, game_camera.pos.y, game_camera.pos.z};
    for (uint32 i = 0; i < 3; ++i)
    {
        const VECTORF *axis = &basis[i];
        VECTORF row;
        ApplyMatrixf(&hd.view, axis, &row);
        float center = focus.vx * axis->vx + focus.vy * axis->vy + focus.vz * axis->vz;
        float origin = camera.vx * axis->vx + camera.vy * axis->vy + camera.vz * axis->vz;
        if (i < 2)
            center = (sint32)(center / step + (center >= 0 ? 0.5f : -0.5f)) * step;
        float extent = i == 2 ? 4 * radius : radius;
        hd.sun[i][0] = row.vx / extent;
        hd.sun[i][1] = row.vy / extent;
        hd.sun[i][2] = row.vz / extent;
        hd.sun[i][3] = (origin - center) / extent;
    }
}

void hd_begin_model(const MESH *root)
{
    if (!hd.active || (root->skeleton && root->skeleton->root != root))
        return;
    if (hd.actor_count == hd.actor_capacity)
    {
        hd.actor_capacity = hd.actor_capacity ? hd.actor_capacity * 2 : 16;
        hd.actors = realloc(hd.actors, hd.actor_capacity * sizeof(*hd.actors));
        if (!hd.actors)
            abort();
    }
    if (!hd.actor_count)
        hd_shadow_projection();
    hd.root = root;
    hd.actors[hd.actor_count++] = (HD_RUN){hd.count, 0, 0};
}

void hd_end_model(HD_SHADING shading, const uint8 *flash)
{
    if (!hd.root)
        return;
    HD_RUN *actor = &hd.actors[hd.actor_count - 1];
    // use source topology for both views, including the back and offscreen limbs
    for (const MESH *bone = hd.root; bone; bone = bone->next)
    {
        const MODEL_RESOURCE *model = bone->model;
        if (!model || !(bone->flags & 1) || (!flash && !hd.root->visible))
            continue;
        hd_set_mesh(bone, NULL);
        for (uint32 group = 0; group < (shading == HD_FACE_LIT ? 8u : 6u); ++group)
        {
            const FACE_GROUP *faces = &model->surface.groups[group];
            for (uint32 n = 0; n < faces->count; ++n)
            {
                const MODEL_FACE *face = &faces->faces[n];
                uint32 count = 3 + (group & 1);
                HD_FACE *item = hd_new_face(NULL, bone, (uintptr)face, count);
                item->filtered = item->cull = 1;
                item->receiver = hd.root->skeleton && !flash;
                hd_transform(item, model->surface.vertices, face->vertex);
                hd_bind_face(item);
                GpuDrawPrimitive draw = {0};
                draw.count = count;
                if (flash)
                {
                    for (uint32 j = 0; j < count; ++j)
                    {
                        draw.vertex[j].rgb = (flash[0] << 16) | (flash[1] << 8) | flash[2];
                    }
                }
                else
                {
                    hd_shade_face(NULL, face, shading == HD_UNLIT ? NULL : model->normals, group, shading == HD_VERTEX_LIT, 0);
                    if (group >= 4)
                    {
                        draw.flags = GPU_DRAW_TEXTURE;
                        draw.page = face->tex[1].attribute;
                        draw.clut = face->tex[0].attribute;
                        for (uint32 j = 0; j < count; ++j)
                        {
                            uint16 uv = j == 3 ? face->tex[2].attribute : face->tex[j].uv;
                            draw.vertex[j].u = uv & 255;
                            draw.vertex[j].v = uv >> 8;
                        }
                    }
                }
                hd_emit(&draw, 0, 0);
                if (group >= 6 && !flash)
                {
                    uint32 vertices = count == 3 ? 3 : 6;
                    VID_VERTEX16 *back = hd_reserve(vertices, 8);
                    for (uint32 k = 0; k < vertices; ++k)
                    {
                        back[k] = (back - vertices)[vertices - 1 - k];
                    }
                }
            }
        }
    }
    actor->count = hd.count - actor->first;
    hd.root = NULL;
    hd_bind_face(NULL);
}

static void hd_collect(void *context, const GpuDrawPrimitive *draw)
{
    static const uint32 blends[4] = {1, 2, 3, 2};
    if (!draw || hd.skip)
        return;
    if (draw->flags & GPU_DRAW_BLEND)
    {
        uint32 textured = draw->flags & GPU_DRAW_TEXTURE;
        if (textured)
            hd_emit(draw, 0, 1);
        hd_emit(draw, blends[(draw->page >> 5) & 3], textured ? 2 : 0);
    }
    else
        hd_emit(draw, 0, 0);
}

static uint32 hd_cache_vertex(VID_VERTEX16 *mesh, const VID_VERTEX16 *v)
{
    // camera transforms live outside the vertex key
    uint32 key = 2166136261u;
    for (uint32 i = 0; i < sizeof(*v); ++i)
    {
        key = (key ^ ((const uint8 *)v)[i]) * 16777619u;
    }
    for (;;)
    {
        uint32 *slot = &hd.vertex_slots[key & (HD_VERTEX_SLOTS - 1)];
        if (!*slot)
        {
            mesh[hd.vertex_count] = *v;
            *slot = ++hd.vertex_count;
            return *slot - 1;
        }
        if (!memcmp(mesh + *slot - 1, v, sizeof(*v)))
            return *slot - 1;
        ++key;
    }
}

static void hd_commit(void)
{
    if (!hd.shader)
        hd_init();
    hd_upload();
    if (!hd.count)
        return;

    HD_POSE *poses = (HD_POSE *)vid_tex_data(hd.poses);
    uint32 first = HD_POSES, last = 0;
    for (uint32 i = 0; i < HD_POSES; ++i)
    {
        if (hd.pose_owner[i] && memcmp(poses + i, hd.pose + i, sizeof(HD_POSE)))
        {
            if (first > i)
                first = i;
            last = i;
            poses[i] = hd.pose[i];
        }
    }
    if (first <= last)
    {
        first /= HD_POSES_PER_ROW;
        vid_tex_commit_rows(hd.poses, first, last / HD_POSES_PER_ROW - first + 1);
    }
    if (hd.capacity > hd.allocated)
    {
        if (hd.indices)
            vid_index_free(hd.indices);
        hd.indices = vid_index_create(hd.capacity);
        hd.allocated = hd.capacity;
        hd.index_count = 0;
    }
    if (hd.vertex_count + hd.count > hd.mesh_size || hd.vertex_count + hd.count > HD_VERTEX_LIMIT)
    {
        if (hd.mesh_size < HD_VERTEX_LIMIT || hd.count > hd.mesh_size)
        {
            if (hd.mesh)
                vid_mesh_free(hd.mesh);
            hd.mesh_size = hd.capacity > HD_VERTEX_LIMIT ? hd.capacity : HD_VERTEX_LIMIT;
            hd.mesh = vid_mesh_create_16(hd.mesh_size);
        }
        hd.vertex_count = 0;
        memset(hd.vertex_slots, 0, sizeof(hd.vertex_slots));
    }
    VID_VERTEX16 *mesh = vid_mesh_data_16(hd.mesh);
    uint32 *indices = vid_index_data(hd.indices);
    uint32 base = hd.vertex_count, changed = hd.index_count != hd.count;
    for (uint32 i = 0; i < hd.count; ++i)
    {
        uint32 index;
        if (hd.count > HD_VERTEX_LIMIT)
        {
            index = i;
            mesh[i] = hd.vertices[i];
            hd.vertex_count = i + 1;
        }
        else
            index = hd_cache_vertex(mesh, &hd.vertices[i]);
        if (changed || indices[i] != index)
        {
            indices[i] = index;
            changed = 1;
        }
    }
    if (hd.vertex_count != base)
        vid_mesh_commit_range(hd.mesh, base, hd.vertex_count - base);
    if (changed)
    {
        vid_index_commit(hd.indices, hd.count);
        hd.index_count = hd.count;
    }
}

sint32 hd_latch(void)
{
    sint32 changed = hd.active != (xport_hd && !xport_is_headless());
    if (changed)
    {
        hd.active = !hd.active;
        hd_reset_history();
    }
    gpu_set_raster(!hd.active);
    return changed;
}

void hd_begin(void)
{
    if (!hd.active)
        return;
    hd.menu = hd.skip = hd.actor_count = hd.filter = 0;
    hd.root = NULL;
    memset(hd.actor_packets, 0, sizeof(hd.actor_packets));
    memset(hd.filters, 0, sizeof(hd.filters));
    hd.direct = 0;
    hd.anchor_start = hd.anchor = hd.packet_anchor = 0;
    memset(hd.anchors, 0, sizeof(hd.anchors));
    memset(hd.pose_owner, 0, sizeof(hd.pose_owner));
    hd.index ^= 1;
    hd.count = hd.run_count = 0;
    hd.current = hd.previous = NULL;
    memset(hd.history[hd.index], 0, sizeof(hd.history[0]));
    memset(hd.faces, 0, sizeof(hd.faces));
    hd.area = game_frame.active_draw->clip;
    sint32 w, h;
    vid_resize(&w, &h);
    hd.margin = h && w > 0 ? fmaxf(0, 144.0f * w / h - 192.0f) : 0;
}

void hd_begin_submission(void)
{
    gpu_frame_begin();
    if (hd.active)
    {
        // character vertices precede the rest of the VBO, draw order comes from the packet traversal
        hd.run_count = 0;
        gpu_set_draw_observer(hd_collect, NULL);
    }
}

void hd_end(void)
{
    if (hd.active)
    {
        const DRAWENV *draw = game_frame.active_draw;
        gpu_set_draw_observer(NULL, NULL);
        hd.clear[0] = draw->r0 / 255.0f;
        hd.clear[1] = draw->g0 / 255.0f;
        hd.clear[2] = draw->b0 / 255.0f;
        hd_commit();
    }
    else
    {
        // present the page just rebuilt even on the first frame after HD
        PutDispEnv(&game_frame.disp[1 - game_frame.buffer]);
    }
    gpu_frame_end();
}

void hd_show_image(const DISPENV *disp)
{
    if (!hd.active)
        return;
    hd.menu = hd.skip = hd.actor_count = hd.filter = 0;
    hd.direct = 1;
    hd.count = hd.run_count = 0;
    hd.current = NULL;
    hd.pose_index = 0;
    hd.area = disp->disp;
    sint32 x = hd.area.x, y = hd.area.y, r = x + hd.area.w, b = y + hd.area.h;
    GpuDrawPrimitive image = {
        .vertex = {{x, y, x, y, 0}, {r, y, r, y, 0}, {x, b, x, b, 0}, {r, b, r, b, 0}},
          .flags = HD_DIRECT, .count = 4
    };
    hd_emit(&image, 0, 0);
    hd_commit();
}

void hd_present(float phase)
{
    if (!hd.active)
    {
        gpu_present();
        xport_present_complete();
        return;
    }
    sint32 width, height;
    vid_resize(&width, &height);
    if (!width || !height || !hd.shader)
        return;
    VID_RECT rect = hd.menu ? vid_best_fit(width, height) : (VID_RECT){0, 0, width, height};
    float scale = hd.menu ? 1.0f : (4.0f / 3.0f) * height / width;
    float native_width = hd.direct ? hd.area.w : hd_scanout_width();
    float width_units = hd.menu ? native_width : hd.area.w;
    float uniforms[20] = {phase, width_units, (float)hd.area.h, scale};
    uniforms[18] = native_width;
    uniforms[19] = (float)vid_best_fit(width, height).w / width;
    memcpy(uniforms + 4, hd.sun, sizeof(hd.sun));
    if (hd.run_count && hd.actor_count && !hd.menu)
    {
        if (!vid_begin(0, 0, 0))
            return;
        if (!vid_target_select_depth_layer(hd.shadow_map, 0))
        {
            vid_cancel();
            abort();
        }
        vid_viewport((VID_RECT){0, 0, HD_SHADOW_SIZE, HD_SHADOW_SIZE});
        uniforms[16] = 1;
        vid_uniforms(uniforms, 5);
        vid_pass(hd.shadow_material);
        for (uint32 i = 0; i < hd.actor_count; ++i)
        {
            const HD_RUN *actor = &hd.actors[i];
            if (actor->count && !vid_submit(hd.mesh, hd.indices, actor->first, actor->count))
            {
                vid_cancel();
                abort();
            }
        }
        if (!vid_end())
            abort();
        uniforms[16] = 0;
        uniforms[17] = 1.0f / HD_SHADOW_SIZE;
    }
    if (!(hd.menu ? vid_begin(0, 0, 0) : vid_begin(hd.clear[0], hd.clear[1], hd.clear[2])))
        return;
    vid_viewport(rect);
    if (hd.menu && !vid_clear_viewport(hd.clear[0], hd.clear[1], hd.clear[2], 0))
    {
        vid_cancel();
        abort();
    }
    vid_uniforms(uniforms, 5);
    for (uint32 i = 0; i < hd.run_count; ++i)
    {
        HD_RUN *run = &hd.runs[i];
        vid_pass(hd.materials[run->blend == HD_ACTOR_PASS ? 8 : run->blend]);
        if (!vid_submit(hd.mesh, hd.indices, run->first, run->count))
        {
            vid_cancel();
            abort();
        }
    }
    if (!vid_end())
        abort();
}

sint32 hd_margin(void)
{
    return hd.active ? (sint32)hd.margin : 0;
}
