/* the defaults that differ by platform, where neither a setting nor an environment variable says (C and C++).
 * Android (ANDROID-PERF-01): no anisotropic filtering (16x is costly on phone GPUs) and a FIFO swapchain on Vulkan
 * (mailbox is reported to show frames out of order and to flicker on a Mali when the touch overlay changes the
 * system compositor's path). The settings "anisotropy" / "present_mode" and RECOMP_ANISO / RECOMP_PRESENT_MODE
 * still win. */
#ifndef PLATFORM_DEFAULTS_H
#define PLATFORM_DEFAULTS_H

#if defined(__ANDROID__) || defined(NATIV_IOS)
#define DEFAULT_ANISOTROPY 1
#define DEFAULT_POST_AA 0      /* the two full-screen filters took 5 million of a frame's 13 million GPU cycles on a Mali-G52 */
#define DEFAULT_SHARPEN 0
#if defined(__ANDROID__)
#define DEFAULT_FRAME_HISTORY 0   /* (F5 has no key on a phone; each kept frame is one more render pass) */
#define DEFAULT_FRAMES_IN_FLIGHT 2   /* (one: every late GPU frame costs a refresh) */
#else
#define DEFAULT_FRAME_HISTORY 180
#define DEFAULT_FRAMES_IN_FLIGHT 1
#endif
#define DEFAULT_VULKAN_MAILBOX 0
#else
#define DEFAULT_ANISOTROPY 16
#define DEFAULT_POST_AA 1
#define DEFAULT_SHARPEN 0.35
#define DEFAULT_FRAME_HISTORY 180
#define DEFAULT_FRAMES_IN_FLIGHT 1
#define DEFAULT_VULKAN_MAILBOX 1
#endif

#define DEFAULT_STR_(x) #x
#define DEFAULT_STR(x) DEFAULT_STR_(x)
#define DEFAULT_ANISOTROPY_STR DEFAULT_STR(DEFAULT_ANISOTROPY)

#endif
