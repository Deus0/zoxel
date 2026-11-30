// tst: coop_skybox, one skybox is drawn round each camera that renders it (RenderAtCamera)
//  - two direct-screen cameras, eight units apart, one real skybox parented to the first
//  - no game, players, characters, canvases, terrain or render textures; split_screen covers player/camera lifecycle
//  - waits for the skybox's gpu resources, resets both draw records, then waits for both cameras' real render passes
//  - the old bug drew both at the first camera: the second saw the skybox from outside, the world past its walls cut off
//  - run: bash bsh/tst.sh coop_skybox
int zox_tst_coop_skybox_stage = 0;
entity zox_tst_coop_skybox = 0;

byte zox_tst_coop_skybox_ready(ecs* world) {
    if (zox_tst_coop_skybox_stage == 0) {
        if (!zox_valid(main_app) || !zox_valid(shader_skybox) || !zox_getv(shader_skybox, ShaderGPULink).x) {
            zox_tst_waiting = "the skybox shader";
            return 0;
        }
        for (int i = 0; i < 2; i++) {
            const float3 position = { i * 8.0f, 2, 0 };
            const entity camera = spawn_viewport_camera(world, main_app, position, quaternion_identity, 90,
                viewport_grid_cell(i, 2, 1));
            zox_remove(camera, RenderCamera);
            main_cameras[i] = camera;
        }
        set_main_cameras(2);
        zox_tst_coop_skybox = spawn_skybox(world, main_cameras[0], shader_skybox);
        zox_tst_coop_skybox_stage = 1;
        return 0;
    }
    const entity skybox = zox_tst_coop_skybox;
    if (zox_tst_coop_skybox_stage == 1) {
        zox_tst_waiting = "the two cameras and skybox gpu resources";
        const guint2 mesh = zox_getv(skybox, MeshGPULink);
        const MaterialBasic3D* attributes = zox_get(skybox, MaterialBasic3D);
        if (!mesh.x || !mesh.y || !zox_getv(skybox, MaterialGPULink) || !attributes ||
            attributes->vertex_position < 0 || attributes->mvp_matrix < 0)
        {
            return 0;
        }
        for (int i = 0; i < 2; i++) {
            render_at_camera_drawn[i] = (float3) { 99999, 99999, 99999 };
        }
        zox_tst_coop_skybox_stage = 2;
        return 0;
    }
    zox_tst_waiting = "both cameras to draw the skybox";
    for (int i = 0; i < 2; i++) {
        if (render_at_camera_drawn[i].x == 99999) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_coop_skybox_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_valid(zox_tst_coop_skybox), "no skybox");
    zox_tst_check(zox_has(zox_tst_coop_skybox, RenderAtCamera), "the skybox isn't drawn round each camera");
    zox_tst_check(main_cameras_count == 2, "[%i] main cameras, expected 2", main_cameras_count);
    if (main_cameras_count < 2 || !zox_valid(main_cameras[0]) || !zox_valid(main_cameras[1])) {
        return;
    }
    const float3 a = zox_getv(main_cameras[0], Position3D);
    const float3 b = zox_getv(main_cameras[1], Position3D);
    zox_tst_check(float3_distance(a, b) > 1, "the cameras are [%.2f] apart, the test can't tell their skyboxes apart",
        float3_distance(a, b));
    for (int i = 0; i < 2; i++) {
        const entity camera = main_cameras[i];
        zox_tst_check(!zox_has(camera, RenderCamera), "camera [%i] unexpectedly renders through a texture", i + 1);
        const float3 at = zox_getv(camera, Position3D);
        const float3 drawn = render_at_camera_drawn[i];
        zox_log("[tst] camera [%i] at [%.2fx%.2fx%.2f] drew its skybox at [%.2fx%.2fx%.2f]", i + 1,
            at.x, at.y, at.z, drawn.x, drawn.y, drawn.z);
        zox_tst_check(float3_distance(at, drawn) < 0.01f,
            "camera [%i]'s skybox drawn [%.3f] from it", i + 1, float3_distance(at, drawn));
    }
}

void zox_tsts_coop_skybox(ecs* world) {
    zox_tst_add("coop_skybox", zox_tst_coop_skybox_ready, zox_tst_coop_skybox_check, 60);
    zox_tst_set_setup("coop_skybox", zox_tst_world_setup, 1);
}
