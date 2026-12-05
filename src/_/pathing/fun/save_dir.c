// --nosaves (or a test) sets this, saves then go under it instead of the real save folder
char zox_saves_root[256] = { 0 };

void get_home_directory(char *path, size_t size) {
    if (zox_saves_root[0]) {
        snprintf(path, size, "%s/", zox_saves_root);
        return;
    }
#ifdef zox_windows
    const char *home_directory = getenv("USERPROFILE");
    if (home_directory) {
        snprintf(path, size, "%s\\AppData\\Local\\", home_directory);
    } else {
        zox_loge("home_directory null [get_save_directory]")
    }
#elif defined(zox_web)
    // the browser's IndexedDB, mounted by src/_/platforms/web/pre.js; HOME is memory only, lost on a reload
    snprintf(path, size, "/saves/");
#elif defined(zox_android)
    // Android-specific code
    JNIEnv* env = zox_get_android_jni_env();
    jobject activity = zox_get_android_activity();
    jclass context_class = (*env)->GetObjectClass(env, activity);
    jmethodID get_files_dir = (*env)->GetMethodID(env, context_class, "getExternalFilesDir", "(Ljava/lang/String;)Ljava/io/File;");

    jobject file = (*env)->CallObjectMethod(env, activity, get_files_dir, NULL);
    jclass file_class = (*env)->GetObjectClass(env, file);
    jmethodID get_path = (*env)->GetMethodID(env, file_class, "getPath", "()Ljava/lang/String;");

    jstring path_string = (jstring)(*env)->CallObjectMethod(env, file, get_path);
    const char *path_cstr = (*env)->GetStringUTFChars(env, path_string, NULL);
    snprintf(path, size, "%s/", path_cstr);
    (*env)->ReleaseStringUTFChars(env, path_string, path_cstr);
#else
    const char *home_directory = getenv("HOME");
    if (home_directory) {
        snprintf(path, size, "%s/.local/share/", home_directory);
    } else {
        zox_loge("home_directory null [get_save_directory]")
    }
#endif
}

void get_config_directory(const char *game, char *path, size_t size) {
    if (zox_saves_root[0]) {
        snprintf(path, size, "%s", zox_saves_root);
        return;
    }
#ifdef zox_windows
    const char *appdata = getenv("APPDATA");
    const char *home = getenv("HOME");
    if (appdata && *appdata) {
        snprintf(path, size, "%s%c%s", appdata, char_slash, game);
    } else if (home && *home) {
        snprintf(path, size, "%s%cAppData%cRoaming%c%s", home, char_slash, char_slash, char_slash, game);
    } else {
        snprintf(path, size, ".");
    }
#elif defined(zox_android) || defined(zox_web)
    get_home_directory(path, size);
    const size_t length = strlen(path);
    if (length < size) {
        snprintf(path + length, size - length, "%s", game);
    }
#else
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if (xdg && *xdg) {
        snprintf(path, size, "%s%c%s", xdg, char_slash, game);
    } else if (home && *home) {
        snprintf(path, size, "%s%c.config%c%s", home, char_slash, char_slash, game);
    } else {
        snprintf(path, size, ".");
    }
#endif
}

void get_save_directory(
    const char *game,
    char *path, size_t size
) {
    if (zox_saves_root[0]) {
        snprintf(path, size, "%s/%s", zox_saves_root, game);
        return;
    }
#ifdef zox_windows
    const char *home_directory = getenv("USERPROFILE");
    if (home_directory) {
        snprintf(path, size, "%s\\AppData\\Local\\%s", home_directory, game);
    } else {
        zox_log(" ! home_directory null [get_save_directory]")
    }
#elif defined(zox_web)
    snprintf(path, size, "/saves/%s", game);
#elif defined(zox_android)
    // Android-specific code
    JNIEnv* env = zox_get_android_jni_env();
    jobject activity = zox_get_android_activity();
    jclass context_class = (*env)->GetObjectClass(env, activity);
    jmethodID get_files_dir = (*env)->GetMethodID(env, context_class, "getExternalFilesDir", "(Ljava/lang/String;)Ljava/io/File;");
    jobject file = (*env)->CallObjectMethod(env, activity, get_files_dir, NULL);
    jclass file_class = (*env)->GetObjectClass(env, file);
    jmethodID get_path = (*env)->GetMethodID(env, file_class, "getPath", "()Ljava/lang/String;");
    jstring path_string = (jstring)(*env)->CallObjectMethod(env, file, get_path);
    const char *path_cstr = (*env)->GetStringUTFChars(env, path_string, NULL);
    snprintf(path, size, "%s/%s", path_cstr, game);
    (*env)->ReleaseStringUTFChars(env, path_string, path_cstr);
#else
    const char *home_directory = getenv("HOME");
    if (home_directory) {
        snprintf(path, size, "%s/.local/share/%s", home_directory, game);
    } else {
        zox_log(" ! home_directory null [get_save_directory]")
    }
#endif
}

byte create_new_directory(const char* path) {
    if (!has_path_directory(path)) {
        zox_logv(" + creating new save directory [%s]", path);
        if (zox_mkdir(path)) {
            return 1;
        }
        zox_loge("Error creating directory [%s]", path);
        return 0;
    } else {
        zox_logv("Directory existed [%s]", path);
        return 1;
    }
}

// 1 on existing
byte create_new_save_directory(const char *game) {
    char path[max_path_characters];
    get_save_directory(game, path, sizeof(path));
    return create_new_directory(path);
}

byte has_save_game_directory(const char *game) {
    char path[max_path_characters];
    get_save_directory(game, path, sizeof(path));
    // zox_log(" > save path is [%s]\n", path)
    return has_path_directory(path);
}

byte delete_save_directory(const char *game) {
    char path[max_path_characters];
    get_save_directory(game, path, sizeof(path));
    return delete_dir(path);
}
