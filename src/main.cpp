#include <eui_neo.h>
#include <version>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <processenv.h>
#include <shellapi.h>

namespace {
#if defined(LFD_CONSTEXPR)
#error LFD_CONSTEXPR shall not be pre-defined
#else
#if __cplusplus >= 202202L
#define LFD_CONSTEXPR constexpr
#else
#define LFD_CONSTEXPR
#endif
#endif
    template <class T, std::enable_if_t<std::is_pod_v<T>, int> = 0>
    struct LocalFreeDeleter {
        constexpr LocalFreeDeleter() noexcept = default;

        template <class U,
                  std::enable_if_t<std::is_convertible_v<U, T>, int> = 0>
        LFD_CONSTEXPR LocalFreeDeleter(const LocalFreeDeleter<U>& d) noexcept {}

        LFD_CONSTEXPR void operator()(T* ptr) {
            static_assert(sizeof(T) > 0, "can't delete an incomplete type");
            LocalFree(ptr);
        }
    };
#undef LFD_CONSTEXPR
    std::unique_ptr<LPWSTR, LocalFreeDeleter<LPWSTR>> wargv;
} // namespace

static inline int getCommandLineArgs() {
    int argc;
    LPWSTR wcmd = GetCommandLineW();
    {
        int iGuessSize = 0;
        LPWSTR pBuffer = nullptr;
        iGuessSize = NormalizeString(NormalizationC, wcmd, -1, nullptr, 0);
    }

    wargv.reset(CommandLineToArgvW(GetCommandLineW(), &argc));
    if (wargv == nullptr) {
        DWORD err = GetLastError();
    }
}

namespace app {
    const DslAppConfig& dslAppConfig() {
        static const DslAppConfig config = DslAppConfig{}
                                               .title("ProjectPlane")
                                               .pageId("my_project")
                                               .windowSize(960, 640);
        return config;
    }

    void compose(eui::Ui& ui, const eui::Screen& screen) {
        ui.column("root")
            .size(screen.width, screen.height)
            .padding(32.0f)
            .content([&] {
                ui.text("title").text("Hello EUI-NEO").fontSize(28.0f).build();
            })
            .build();
    }
} // namespace app