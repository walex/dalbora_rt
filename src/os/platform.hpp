#ifndef __os_platform_hpp__
#define __os_platform_hpp__

#ifdef _WIN32

#ifdef _WIN64

#define WINDOWS_x64_PLATFORM 2
#define WINDOWS_PLATFORM WINDOWS_x64_PLATFORM

#else

#define WINDOWS_x86_PLATFORM 1
#define WINDOWS_PLATFORM WINDOWS_x86_PLATFORM

#endif

#elif __ANDROID__

#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/bitmap.h>
#include <android/log.h>

#define ANDROID_PLATFORM

#elif __APPLE__

#include "TargetConditionals.hpp"

#define IOS_SIM_PLATFORM 1
#define IOS_DEVICE_PLATFORM 2

#if TARGET_IPHONE_SIMULATOR

#define IOS_PLATFORM IOS_SIM_PLATFORM

#elif TARGET_OS_IPHONE

#define IOS_PLATFORM IOS_DEVICE_PLATFORM

#elif TARGET_OS_MAC

#error "mac osx is not supported"

#else

#error "not supported Apple platform"

#endif

#elif __EMSCRIPTEN__

#define EMSCRIPTEN_PLATFORM 1

#include <emscripten.h>

#elif __linux__

#define LINUX_PLATFORM

#elif __unix__

#error "not supported unix platform"

#elif defined(_POSIX_VERSION)

#error "not supported posix version"

#else

#error "not supported platform"

#endif

#if defined(__clang__)

#define INLINE_METHOD(m) inline m

#if defined(ANDROID_PLATFORM)

/* *** ndk r16b *** */
/*
Opencv 3.3 and 3.4 (static or shared) are compiled with gnustl libraries.
So we were forced to compile this library using also gnustl libraries.
We had to implement by "hand" some std c++ 11 functions needed by this system because gnustl still does not implements it.
gnustl and gcc aparently will be deprecated on future ndk versions.
Ideally we should compile this library with libc++ but opencv throws link errors because gnustl is not entirely compatible with libc++.
We hope that on future releases of opencv or ndk one of this scenarios will occur.
1) Have an android version of opencv libraries entirely compiled with libc++,
at the moment is not possible as libopencv_java3.so only can be built with gnustl ( see opencv toolchain )
2) Wait for next version of ndk (17 or superior) with the hope that libc++ turns more compatible with gnustl.
*/
// #define ANDROID_GNU_STL

#endif

#elif defined(__GNUC__) || defined(__GNUG__)

#define INLINE_METHOD(m) inline m

#elif defined(_MSC_VER)

#if defined(WINDOWS_PLATFORM)

#define NOMINMAX
#include <Windows.h>

#else

#error "Only windows platform is supported on Microsoft Visul Studio"

#endif

#define __PRETTY_FUNCTION__ __FUNCSIG__
#define INLINE_METHOD(m) __forceinline m

#endif

#ifndef __STDC_LIB_EXT1__

#if defined(__clang__) || defined(__GNUC__) || defined(__GNUG__)

#define timer_localtime(a, b) localtime_r(a, b);
#define strcpy_s(a, b, c) strcpy(a, c)
#define strncpy_s(a, b, c, d) strncpy(a, c, b);

// #define sprintf_s(a,b,c,...) sprintf(a,c, __VA_ARGS__)
#define sprintf_s(a, b, ...) sprintf(a, __VA_ARGS__)
#define localtime_s(a, b) localtime_r(b, a)
#elif defined(_MSC_VER)

#define timer_localtime(a, b) localtime_s(b, a);

#endif

#else

#define timer_localtime std::localtime_s

#endif

#define SAFE_RELEASE(a) \
	if (a)              \
		a->release();
#define SAFE_RELEASE2(a) \
	if (a)               \
		a->Release();
#define SAFE_DELETE(a) \
	if (a)             \
		delete a;
#define SAFE_DELETE_ARRAY(a) \
	if (a)                   \
		delete[] a;
#define SAFE_INVOKE(a, b) \
	if (a)                \
	a->b
#define SAFE_DELETE_LIST(l) \
	for (auto *p : l)       \
	{                       \
		SAFE_DELETE(p);     \
	}

#include <stdio.h>
#include <stdlib.h>

inline void _assert_fail(const char* expr, const char* file, int line, const char* func, ...) {
	fprintf(stderr, "Assertion failed: (%s)\n", expr);
	fprintf(stderr, "  File:  %s\n", file);
	fprintf(stderr, "  Line:    %d\n", line);
	fprintf(stderr, "  Function:  %s\n", func);
	va_list args;
	va_start(args, func);
	const char* msg = va_arg(args, const char*);
	va_end(args);
	if (msg) {
		fprintf(stderr, "  Message:  %s\n", msg);
	}
#ifdef DEBUG
	abort();
#endif
}

#define ASSERT_EXPR(expr, ...) \
    do { \
        if (!(expr)) _assert_fail(#expr, __FILE__, __LINE__, __func__, ""##__VA_ARGS__); \
    } while(0)
#define ASSERT_PTR(expr, ...) ASSERT_EXPR(expr != nullptr, __VA_ARGS__)
#define ASSERT_NULL(expr, ...) ASSERT_EXPR(expr == nullptr, __VA_ARGS__)

#define ASSERT_HRESULT_SUCCESS(expr, ...) ASSERT_EXPR(expr == S_OK, __VA_ARGS__)

#define UNUSED_PARAM(a)

#define STRINGIFY_EXT(X) #X
#define STRINGIFY(X) STRINGIFY_EXT(X)

#define PREPROCESSOR_COMBINE_STRING_EXT(X, Y) X##Y // helper macro
#define PREPROCESSOR_COMBINE_STRING(X, Y) PREPROCESSOR_COMBINE_STRING_EXT(X, Y)
#define PREPROCESSOR_CONCATENATE_STRING(a, b) a #b

#include <sys/types.h>
#include <sys/stat.h>

#ifdef INCLUDE_OPENCV
// #define HAVE_OPENCV_DNN
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/video/tracking.hpp>
// #include <opencv2/objdetect/objdetect.hpp>
// #include <opencv2/dnn.hpp>
#else
namespace cv
{

	class Mat;
};
#endif

#include <limits>
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <vector>
#include <span>
#include <array>
#include <stack>
#include <list>
#include <queue>
#include <semaphore>
#include <mutex>
#include <chrono>
#include <thread>
#include <algorithm>
#include <memory>
#include <utility>
#include <exception>
#include <map>
#include <unordered_map>
#include <atomic>
#include <iomanip>
#include <ctime>
#include <assert.h>
#include <cmath>
#include <functional>
#include <filesystem>
#include <typeinfo>
#include <stdarg.h>
#include <set>
#ifdef WINDOWS_PLATFORM
#define _USE_MATH_DEFINES
#include <math.h>
#endif
#include <numeric>
#define __STDC_WANT_LIB_EXT1__ 1
#include <random>

#ifndef _MAX_FNAME
#define _MAX_FNAME 256
#endif

std::string GetCurrentThreadID();
void SetCurrentThreadName(const std::string &name);

#if defined(ANDROID_GNU_STL)

namespace std
{

#if !defined(_GLIBCXX_USE_C99_MATH_TR1)

	float round(float arg);
	double round(double arg);
	long double round(long double arg);

#endif

	string to_string(int value);
	string to_string(long value);
	string to_string(long long value);
	string to_string(unsigned value);
	string to_string(unsigned long value);
	string to_string(unsigned long long value);
	string to_string(float value);
	string to_string(double value);
	string to_string(long double value);
}
#endif

#ifndef MAX_PATH

#define MAX_PATH 260

#endif // !MAX_PATH

#ifdef ANDROID_PLATFORM

#define LD(label, ...) __android_log_print(ANDROID_LOG_DEBUG, label, __VA_ARGS__)

#else

	#ifdef WINDOWS_PLATFORM
	#define LD(label, ...) OutputDebugStringA(__VA_ARGS__)
	#else
		#define LD(label, ...) printf(__VA_ARGS__)
	#endif

#endif

#define LOG_D(format, ...) LD(__PRETTY_FUNCTION__, format, __VA_ARGS__)

void msg_box(void *parent_window, const char *title, const char *message);
bool run_program(const std::string& programa_path, const std::vector<std::string>& args);
void set_thread_affinity(const std::vector<unsigned int> &cores);
void print_fps(const char* label = nullptr, const double inteval_secs = 2.0);
std::string get_executable_folder(const std::string& concat_path = "");
std::string load_string_from_file(const char* path);
void save_binary_to_file(const char* const path, const uint8_t* const content, size_t size);

#define ALIGN(value, alignment) \
    (((value) + ((alignment) - 1)) & ~((alignment) - 1))

#define IMPLEMENT_COPYABLE_CLASS(class_name)      \
    class_name(const class_name&) = default;            \
    class_name& operator=(const class_name&) = default;

#define IMPLEMENT_MOVABLE_CLASS(class_name)      \
    class_name(class_name&&) noexcept = default;        \
    class_name& operator=(class_name&&) noexcept = default;


#define DEGREE_TO_RADIAN_F(x) ((x) * 3.14159265358979323846f / 180.0f)

template<typename T>
struct observer_ptr_deleter {
	using fn_t = void(*)(T*);
	fn_t fn;
	observer_ptr_deleter(fn_t f = nullptr) {
		fn = !f ? &empty_deleter : f;
	}
	void operator()(T* p) const { fn(p); }
	static void empty_deleter(T*) {}
	static void release_deleter(T* p) { delete p; }
};

template<typename T, typename D = observer_ptr_deleter<T>>
struct observer_ptr : std::unique_ptr<T, D> {
	observer_ptr(T* p = nullptr, observer_ptr_deleter<T> f = nullptr) : std::unique_ptr<T, D>(p, D(f)) {}
	observer_ptr(observer_ptr& other) noexcept
		: std::unique_ptr<T, D>(other.release(), other.get_deleter()) {}
	operator T* () const { return this->get(); }
	observer_ptr& operator=(T* p) { this->reset(p); return *this; }
	observer_ptr& operator=(observer_ptr&& other) noexcept {
		std::unique_ptr<T, D>::operator=(std::move(other));
		return *this;
	}
};

template <typename T, typename U>
observer_ptr<T> make_releseable_observer_ptr(U* ptr) {
	return observer_ptr<T>(ptr, &observer_ptr_deleter<T>::release_deleter);
}

template <typename T, typename U>
observer_ptr<T> make_observer_ptr(U* ptr) {
	return observer_ptr<T>(ptr, nullptr);
}


#if defined(_MSC_VER)
#define ALIGN_AS(x) __pragma(warning(suppress : 4324)) alignas(x)
#else
#define ALIGN_AS(x) alignas(x)
#endif

#if defined(_MSC_VER)
#define ALIGN_AS_BEGIN(x) \
        __pragma(warning(push)) \
        __pragma(warning(disable : 4324)) \
        alignas(x)
#define ALIGN_AS_END \
        __pragma(warning(pop))
#else
#define ALIGN_AS_BEGIN(x) alignas(x)
#define ALIGN_AS_END
#endif

#define IMPLEMENT_ENUM_CLASS_LOGICAL_OPERATIONS(__op__) \
inline constexpr __op__ operator|(__op__ a, __op__ b) { \
using T = std::underlying_type_t<__op__>; \
return static_cast<__op__>(static_cast<T>(a) | static_cast<T>(b)); \
} \
inline constexpr __op__ operator&(__op__ a, __op__ b) { \
	using T = std::underlying_type_t<__op__>; \
	return static_cast<__op__>(static_cast<T>(a) & static_cast<T>(b)); \
} \
inline __op__& operator|=(__op__& a, __op__ b) { \
a = a | b; \
return a; \
}

#endif
