#pragma once
struct Speaker {
    HMODULE module{};
    using Init = void* (*)(const void*);
    using Best = void* (*)(void*);
    using Output = int (*)(void*, const char*, bool);
    using Free = void (*)(void*);
    using Name = const char* (*)(void*);
    void *ctx{}, *backend{};
    Best best{};
    Output output{};
    Free release{};
    Name name{};
    bool init() {
        if (!module) {
            auto dll = home / L"prism.dll";
            if (hashFile(dll) != "7c7d09c8c7306e8e1a0c46d603ccb2a391c194c77843400c11b746e7dd56a467")
                return false;
            module = LoadLibraryExW(dll.c_str(), nullptr,
                                    LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
            if (!module)
                return false;
            best = (Best)GetProcAddress(module, "prism_registry_create_best");
            output = (Output)GetProcAddress(module, "prism_backend_output");
            release = (Free)GetProcAddress(module, "prism_backend_free");
            name = (Name)GetProcAddress(module, "prism_backend_name");
        }
        auto start = (Init)GetProcAddress(module, "prism_init");
        if (!start || !best || !output || !release || !name)
            return false;
        if (!ctx)
            ctx = start(nullptr);
        if (!ctx)
            return false;
        if (!backend) {
            backend = best(ctx);
            if (backend)
                logmsg("Screen reader %s", name(backend));
        }
        return backend != nullptr;
    }
    // Only called while our last utterance owns a skipped startup scene.
    void cancelDescription() {
        if (module && backend) {
            auto stop = (int (*)(void*))GetProcAddress(module, "prism_backend_stop");
            if (stop)
                stop(backend);
        }
    }
    bool say(const string& s, bool interrupt = true) {
        if (s.empty())
            return true;
        if (!backend && !init())
            return false;
        int status = output(backend, s.c_str(), interrupt);
        if (status == 0)
            return true;
        logmsg("Speech error %d. Reconnecting", status);
        release(backend);
        backend = nullptr;
        return false;
    }
};