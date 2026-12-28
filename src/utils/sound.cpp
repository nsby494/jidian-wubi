#include "sound.h"

#include <cstdio>
#include <cstdlib>

#if defined(__APPLE__)
#include <AudioToolbox/AudioServices.h>
#include <CoreFoundation/CoreFoundation.h>
#endif

#include "config.h"
#include "log.h"
#include "settings.h"

const char *Sound::s_soundData[6] = {
    "letter.wav", // SOUND_LETTER
    "enter.wav",  // SOUND_ENTER
    "back.wav",   // SOUND_BACK
    "recode.wav", // SOUND_RECODE
    "space.wav",  // SOUND_SAPCE
    "empty.wav"   // SOUND_EMPTY
};

void Sound::play(SoundType soundType, SoundScene scene)
{
    const bool enabled =
        (scene == SoundScene::Typing) ? settings::instance().get_typeEffect() : settings::instance().get_uiAudioEffect();
    if (!enabled)
    {
        return;
    }

#if defined(__LINUX__)
    char cmd[128] = {0};
    sprintf(cmd, "aplay %s%s%s > /dev/null 2>&1 &", FREEWB_INSTALL_PKGDATADIR "/sound", "/", s_soundData[soundType]);
    if (system(cmd) == -1)
    {
        FREEWB_ERROR("Failed to play sound: {}", cmd);
    }
#elif defined(__APPLE__)
    // 预加载 6 个短音效为 SystemSoundID（约 40 KB），按键只做一次微秒级播放调用，
    // 避免 Linux 下每次按键 fork shell + aplay 的延迟与内存抖动。
    static SystemSoundID s_soundIDs[6] = {0, 0, 0, 0, 0, 0};
    static bool s_initialized = false;
    if (!s_initialized)
    {
        s_initialized = true;
        CFBundleRef bundle = CFBundleGetMainBundle();
        CFStringRef dirStr =
            CFStringCreateWithCString(kCFAllocatorDefault, FREEWB_INSTALL_PKGDATADIR "/sound", kCFStringEncodingUTF8);
        CFURLRef dirUrl = CFURLCreateWithFileSystemPath(kCFAllocatorDefault, dirStr, kCFURLPOSIXPathStyle, true);
        for (int i = 0; i < 6; ++i)
        {
            CFStringRef name = CFStringCreateWithCString(kCFAllocatorDefault, s_soundData[i], kCFStringEncodingUTF8);
            CFURLRef url = CFURLCreateCopyAppendingPathComponent(kCFAllocatorDefault, dirUrl, name, false);
            if (url != nullptr)
            {
                AudioServicesCreateSystemSoundID(url, &s_soundIDs[i]);
                CFRelease(url);
            }
            CFRelease(name);
        }
        CFRelease(dirUrl);
        CFRelease(dirStr);
        (void)bundle;
    }
    if (soundType >= 0 && soundType < 6 && s_soundIDs[soundType] != 0)
    {
        AudioServicesPlaySystemSound(s_soundIDs[soundType]);
    }
#endif
}
