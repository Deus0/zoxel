// textured cracks (gen/crack.c, the low option to a crack vox): draws the frames it needs from its cracks, up to the
//  one it heads for (TextureFrameTarget, set from its damage), then steps the frame shown towards it at
//  TextureFrameRate, so cracks grow and widen (and shrink back as it heals) frame by frame
//  - Count its frames (the last black), TextureFrames the ones drawn so far (a new hit lets go of those from the one
//      shown), AnimateTexture when it last stepped
//  - the shown frame drawn again (a new hit on it) is shown at once
void crack_texture_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TextureSize);
    zox_sys_in(VoxCracks);
    zox_sys_in(TextureFrameTarget);
    zox_sys_in(TextureFrameRate);
    zox_sys_in(Count);
    zox_sys_out(TextureFrames);
    zox_sys_out(TextureFrame);
    zox_sys_out(TextureData);
    zox_sys_out(AnimateTexture);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TextureSize, size);
        zox_sys_i(VoxCracks, cracks);
        zox_sys_i(TextureFrameTarget, target);
        zox_sys_i(TextureFrameRate, rate);
        zox_sys_i(Count, count);
        zox_sys_o(TextureFrames, frames);
        zox_sys_o(TextureFrame, shown);
        zox_sys_o(TextureData, data);
        zox_sys_o(AnimateTexture, stepped);
        const int length = size->value.x * size->value.y;
        const int side = size->value.y;
        if (!length || cracks->length != side * side * side) {
            continue;
        }
        byte show = data->length != length;
        // the frames up to its target not drawn yet
        const int drawn = frames->length / length;
        if (drawn <= target->value) {
            resize_TextureFrames(frames, (target->value + 1) * length);
            byte* widened = malloc(cracks->length);
            if (!frames->value || !widened) {
                free(widened);
                continue;
            }
            vox_crack_widen(cracks->value, widened, side, count->value);
            for (int f = drawn; f <= target->value; f++) {
                generate_texture_crack(&frames->value[f * length], size->value, widened, f);
            }
            free(widened);
            show |= shown->value >= drawn && shown->value <= target->value;
        }
        // a frame at a time towards its target
        if (shown->value != target->value && rate->value > 0 &&
            zox_current_time - stepped->value >= 1.0 / rate->value)
        {
            stepped->value = zox_current_time;
            shown->value += shown->value < target->value ? 1 : -1;
            show = 1;
        }
        if (!show || shown->value * length >= frames->length) {
            continue;
        }
        if (data->length != length) {
            resize_TextureData(data, length);
        }
        memcpy(data->value, &frames->value[shown->value * length], length * sizeof(color));
        zox_add(e, TextureDirty);
    }
    zox_sys_on_end();
} zoxd_system(crack_texture_system);
