// tst: network_body_follow, a peer's body moves smoothly to its streamed position and turns to its rotation
//  - a bare body (Position3D, Velocity3D, Rotation3D, NetBody) linked to a bare peer (NetPosition, NetRotation)
//  - the peer 4 metres off, turned a quarter: the body's velocity steers it there (net_body_follow_system), physics
//    moves it, it turns; then the peer far off (a teleport): the body is put there
//  - run: bash bsh/tst.sh network_body_follow
static byte zox_tst_net_follow_stage = 0;
static entity zox_tst_net_follow_body = 0;
static entity zox_tst_net_follow_peer = 0;
static float zox_tst_net_follow_fastest = 0;    // its fastest on the way: it's steered, not put there
static const float3 zox_tst_net_follow_far = { 100, 0, 0 };

byte zox_tst_network_body_follow_ready(ecs* world) {
    if (zox_tst_net_follow_stage == 0) {
        zox_tst_net_follow_peer = zox_new();
        zox_add(zox_tst_net_follow_peer, NetPeer);
        zox_setv(zox_tst_net_follow_peer, NetPosition, ((float3) { 4, 0, 0 }));
        zox_setv(zox_tst_net_follow_peer, NetRotation, quaternion_from_euler((float3) { 0, 90 * degreesToRadians, 0 }));
        zox_tst_net_follow_body = zox_new();
        zox_add(zox_tst_net_follow_body, NetBody);
        zox_setv(zox_tst_net_follow_body, Position3D, float3_zero);
        zox_setv(zox_tst_net_follow_body, Velocity3D, float3_zero);
        zox_setv(zox_tst_net_follow_body, Rotation3D, float4_identity);
        zox_link(world, zox_tst_net_follow_body, NetPeerLink, zox_tst_net_follow_peer);
        zox_tst_net_follow_stage = 1;
        return 0;
    }
    const float3 position = zox_getv(zox_tst_net_follow_body, Position3D);
    const float speed = float3_length(zox_getv(zox_tst_net_follow_body, Velocity3D));
    if (speed > zox_tst_net_follow_fastest) {
        zox_tst_net_follow_fastest = speed;
    }
    if (zox_tst_net_follow_stage == 1) {
        zox_tst_waiting = "the body to reach its peer's position";
        if (float3_distance(position, zox_getv(zox_tst_net_follow_peer, NetPosition)) > 0.05f) {
            return 0;
        }
        zox_setv(zox_tst_net_follow_peer, NetPosition, zox_tst_net_follow_far);
        zox_tst_net_follow_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the body put at its teleported peer";
    return float3_distance(position, zox_tst_net_follow_far) < 1;
}

void zox_tst_network_body_follow_check(ecs* world) {
    zox_tst_check(zox_tst_net_follow_fastest > 0.5f && zox_tst_net_follow_fastest <= zox_net_body_max_speed + 0.01f,
        "its fastest was [%f], expected steered (above 0.5, at most [%f])", zox_tst_net_follow_fastest,
        zox_net_body_max_speed);
    const float4 rotation = zox_getv(zox_tst_net_follow_body, Rotation3D);
    const float4 target = zox_getv(zox_tst_net_follow_peer, NetRotation);
    const float alike = fabsf(rotation.x * target.x + rotation.y * target.y + rotation.z * target.z + rotation.w * target.w);
    zox_tst_check(alike > 0.99f, "the body turned [%f] of the way to its peer's rotation, expected all", alike);
}
