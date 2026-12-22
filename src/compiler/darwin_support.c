#include "compiler_internal.h"
#include "utils/json.h"

const char *_darwin_sysroot(const char *label)
{
#if __APPLE__
	if (label)
	{
		scratch_buffer_clear();
		scratch_buffer_printf("/Applications/Xcode.app/Contents/Developer/Platforms/%s.platform/Developer/SDKs/%s.sdk", label, label);
		const char *xcode_sysroot = scratch_buffer_to_string();
		if (file_is_dir(xcode_sysroot)) return xcode_sysroot;
	}
	const char *commandline_tool_sysroot = "/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk";
	if (compiler.platform.os == OS_TYPE_MACOSX && file_is_dir(commandline_tool_sysroot)) return commandline_tool_sysroot;
#endif
	return NULL;
}

const char *ios_sysroot(bool simulator)
{
	return _darwin_sysroot(simulator ? "iPhoneSimulator" : "iPhoneOS");
}

const char *tvos_sysroot(bool simulator)
{
	return _darwin_sysroot(simulator ? "AppleTVSimulator" : "AppleTVOS");
}

const char *watchos_sysroot(bool simulator)
{
	return _darwin_sysroot(simulator ? "WatchSimulator" : "WatchOS");
}

const char *macos_sysroot(void)
{
	return _darwin_sysroot("MacOSX");
}

void parse_version(const char *version_string, Version *version)
{
	StringSlice slice = slice_from_string(version_string);
	StringSlice first = slice_next_token(&slice, '.');
	version->major = atoi(first.ptr); // NOLINT
	version->minor = atoi(slice.ptr); // NOLINT
}

static DarwinSDK *_darwin_sysroot_sdk_information(const char *sdk_path, const char *label, const char *target_key)
{
	JsonParser parser;
	size_t len;

	scratch_buffer_clear();
	scratch_buffer_printf("%s/SDKSettings.json", sdk_path);
	const char *settings_json_path = scratch_buffer_to_string();
	if (!file_exists(settings_json_path)) error_exit("Invalid %s SDK path: '%s'.", label, sdk_path);
	const char *file = file_read_all(settings_json_path, &len);
	json_init_string(&parser, file);
	DarwinSDK *sdk = CALLOCS(DarwinSDK);
	JSONObject *top_object = json_parse(&parser);
	JSONObject *supported_targets = json_map_get(top_object, "SupportedTargets");
	JSONObject *darwin_target = supported_targets ? json_map_get(supported_targets, target_key) : NULL;
	if (!darwin_target) error_exit("SDK at '%s' does not support target '%s'.", sdk_path, target_key);

	const char *default_deploy_target = json_map_get(darwin_target, "DefaultDeploymentTarget")->str;
	parse_version(default_deploy_target, &sdk->deploy_target);

	const char *min_deploy_target = json_map_get(darwin_target, "MinimumDeploymentTarget")->str;
	parse_version(min_deploy_target, &sdk->min_deploy_target);

	return sdk;
}

DarwinSDK *ios_sysroot_sdk_information(const char *sdk_path, bool simulator)
{
	return _darwin_sysroot_sdk_information(sdk_path, "iOS", simulator ? "iphonesimulator" : "iphoneos");
}

DarwinSDK *tvos_sysroot_sdk_information(const char *sdk_path, bool simulator)
{
	return _darwin_sysroot_sdk_information(sdk_path, "tvOS", simulator ? "appletvsimulator" : "appletvos");
}

DarwinSDK *watchos_sysroot_sdk_information(const char *sdk_path, bool simulator)
{
	return _darwin_sysroot_sdk_information(sdk_path, "watchOS", simulator ? "watchsimulator" : "watchos");
}

DarwinSDK *macos_sysroot_sdk_information(const char *sdk_path)
{
	return _darwin_sysroot_sdk_information(sdk_path, "MacOS", "macosx");
}

const char *_darwin_cross_compile_library(const char *sdk)
{
	const char *local = find_rel_exe_dir(sdk);
	if (local && file_is_dir((char *)local)) return local;

#if PLATFORM_WINDOWS
	char *app_data = getenv("LOCALAPPDATA");
	if (app_data)
	{
		scratch_buffer_clear();
		scratch_buffer_printf("%s/c3/%s", app_data, sdk);
		const char *path = scratch_buffer_to_string();
		if (file_is_dir(path)) return path;
	}
#else
	char *cache_home = getenv("XDG_CACHE_HOME");
	if (cache_home)
	{
		scratch_buffer_clear();
		scratch_buffer_printf("%s/c3/%s", cache_home, sdk);
		const char *path = scratch_buffer_to_string();
		if (file_is_dir(path)) return path;
	}

	char *home = getenv("HOME");
	if (home)
	{
		scratch_buffer_clear();
		scratch_buffer_printf("%s/.cache/c3/%s", home, sdk);
		const char *path = scratch_buffer_to_string();
		if (file_is_dir(path)) return path;
	}
#endif
	return NULL;
}

const char *ios_cross_compile_library(bool simulator)
{
	return _darwin_cross_compile_library(simulator ? "iPhoneSimulator.sdk" : "iPhoneOS.sdk");
}

const char *tvos_cross_compile_library(bool simulator)
{
	return _darwin_cross_compile_library(simulator ? "AppleTVSimulator.sdk" : "AppleTVOS.sdk");
}

const char *watchos_cross_compile_library(bool simulator)
{
	return _darwin_cross_compile_library(simulator ? "WatchSimulator.sdk" : "WatchOS.sdk");
}

const char *macos_cross_compile_library(void)
{
	return _darwin_cross_compile_library("MacOSX.sdk");
}