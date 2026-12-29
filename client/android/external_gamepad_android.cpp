/*
 * WiVRn VR streaming
 * Copyright (C) 2026  Patrick Carey
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "external_gamepad_android.h"

#include "jnipp.h"
#include "scenes/external_gamepad.h"

#include <algorithm>
#include <android/api-level.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <chrono>
#include <jni.h>
#include <spdlog/spdlog.h>
#include <utility>

namespace
{
namespace k = external_gamepad::android_key;
static_assert(k::dpad_up == AKEYCODE_DPAD_UP and k::dpad_down == AKEYCODE_DPAD_DOWN);
static_assert(k::dpad_left == AKEYCODE_DPAD_LEFT and k::dpad_right == AKEYCODE_DPAD_RIGHT);
static_assert(k::button_a == AKEYCODE_BUTTON_A and k::button_b == AKEYCODE_BUTTON_B);
static_assert(k::button_x == AKEYCODE_BUTTON_X and k::button_y == AKEYCODE_BUTTON_Y);
static_assert(k::button_l1 == AKEYCODE_BUTTON_L1 and k::button_r1 == AKEYCODE_BUTTON_R1);
static_assert(k::button_l2 == AKEYCODE_BUTTON_L2 and k::button_r2 == AKEYCODE_BUTTON_R2);
static_assert(k::button_thumbl == AKEYCODE_BUTTON_THUMBL and k::button_thumbr == AKEYCODE_BUTTON_THUMBR);
static_assert(k::button_start == AKEYCODE_BUTTON_START and k::button_select == AKEYCODE_BUTTON_SELECT);
static_assert(k::button_mode == AKEYCODE_BUTTON_MODE);

bool failed(JNIEnv & env)
{
	if (not env.ExceptionCheck())
		return false;
	env.ExceptionClear();
	return true;
}

template <typename F>
bool any_external_pad(JNIEnv & env, F && use)
{
	jclass input_device = env.FindClass("android/view/InputDevice");
	if (failed(env) or not input_device)
		return false;

	jmethodID get_device_ids = env.GetStaticMethodID(input_device, "getDeviceIds", "()[I");
	jmethodID get_device = env.GetStaticMethodID(input_device, "getDevice", "(I)Landroid/view/InputDevice;");
	jmethodID get_sources = env.GetMethodID(input_device, "getSources", "()I");
	jmethodID is_external = env.GetMethodID(input_device, "isExternal", "()Z");
	if (failed(env) or not get_device_ids or not get_device or not get_sources or not is_external)
	{
		env.DeleteLocalRef(input_device);
		return false;
	}

	bool done = false;
	auto ids = static_cast<jintArray>(env.CallStaticObjectMethod(input_device, get_device_ids));
	if (not failed(env) and ids)
	{
		const jsize count = env.GetArrayLength(ids);
		for (jsize i = 0; i < count and not done; ++i)
		{
			jint id = 0;
			env.GetIntArrayRegion(ids, i, 1, &id);
			jobject device = env.CallStaticObjectMethod(input_device, get_device, id);
			if (failed(env) or not device)
				continue;
			const jint sources = env.CallIntMethod(device, get_sources);
			const bool gamepad = not failed(env) and (sources & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD;
			if (gamepad)
			{
				const bool external = env.CallBooleanMethod(device, is_external);
				done = not failed(env) and external and use(device);
			}
			env.DeleteLocalRef(device);
		}
		env.DeleteLocalRef(ids);
	}
	env.DeleteLocalRef(input_device);
	return done;
}

jmethodID method(JNIEnv & env, jclass c, const char * name, const char * signature, bool is_static = false)
{
	if (not c)
		return nullptr;
	jmethodID m = is_static ? env.GetStaticMethodID(c, name, signature) : env.GetMethodID(c, name, signature);
	return failed(env) ? nullptr : m;
}

jclass find(JNIEnv & env, const char * name)
{
	jclass c = env.FindClass(name);
	return failed(env) ? nullptr : c;
}

void say_once(int motors, bool ok)
{
	static int last = -1;
	const int now = motors * 2 + ok;
	if (std::exchange(last, now) == now)
		return;
	if (motors == 0)
		spdlog::info("external gamepad: no paired gamepad with a rumble motor");
	else if (ok)
		spdlog::info("external gamepad: rumble sent to {} motor(s)", motors);
	else
		spdlog::warn("external gamepad: Android refused the rumble ({} motor(s))", motors);
}

jobject one_shot(JNIEnv & env, std::chrono::milliseconds duration, int level)
{
	jclass effect = find(env, "android/os/VibrationEffect");
	jmethodID create = method(env, effect, "createOneShot", "(JI)Landroid/os/VibrationEffect;", true);
	if (not create)
		return nullptr;
	jobject shot = env.CallStaticObjectMethod(effect, create, static_cast<jlong>(duration.count()), static_cast<jint>(level));
	return failed(env) ? nullptr : shot;
}

int rumble_by_motor(JNIEnv & env, jobject device, const external_gamepad::rumble_command & command, bool & ok)
{
	jmethodID get_manager = method(env, env.GetObjectClass(device), "getVibratorManager", "()Landroid/os/VibratorManager;");
	jobject manager = get_manager ? env.CallObjectMethod(device, get_manager) : nullptr;
	if (failed(env) or not manager)
		return 0;
	jclass manager_class = find(env, "android/os/VibratorManager");
	jmethodID get_ids = method(env, manager_class, "getVibratorIds", "()[I");
	jmethodID cancel = method(env, manager_class, "cancel", "()V");
	jmethodID vibrate = method(env, manager_class, "vibrate", "(Landroid/os/CombinedVibration;)V");
	auto ids = get_ids ? static_cast<jintArray>(env.CallObjectMethod(manager, get_ids)) : nullptr;
	if (failed(env) or not ids)
		return 0;
	const int motors = env.GetArrayLength(ids);
	if (motors == 0 or not cancel or not vibrate)
		return motors;

	auto level = command.level;
	if (motors == 1)
		level = {std::max(level[0], level[1]), 0};

	if (level[0] == 0 and level[1] == 0)
	{
		env.CallVoidMethod(manager, cancel);
		ok = not failed(env);
		return motors;
	}

	jclass combined = find(env, "android/os/CombinedVibration");
	jclass parallel = find(env, "android/os/CombinedVibration$ParallelCombination");
	jmethodID start = method(env, combined, "startParallel", "()Landroid/os/CombinedVibration$ParallelCombination;", true);
	jmethodID add = method(env, parallel, "addVibrator", "(ILandroid/os/VibrationEffect;)Landroid/os/CombinedVibration$ParallelCombination;");
	jmethodID combine = method(env, parallel, "combine", "()Landroid/os/CombinedVibration;");
	if (not start or not add or not combine)
		return motors;
	jobject both = env.CallStaticObjectMethod(combined, start);
	if (failed(env) or not both)
		return motors;
	for (int i = 0; i < std::min(motors, 2); ++i)
	{
		if (level[i] == 0)
			continue;
		jint id = 0;
		env.GetIntArrayRegion(ids, i, 1, &id);
		jobject shot = one_shot(env, command.duration, level[i]);
		if (not shot)
			return motors;
		env.CallObjectMethod(both, add, id, shot);
		if (failed(env))
			return motors;
	}
	jobject vibration = env.CallObjectMethod(both, combine);
	if (failed(env) or not vibration)
		return motors;
	env.CallVoidMethod(manager, vibrate, vibration);
	ok = not failed(env);
	return motors;
}

int rumble_as_one(JNIEnv & env, jobject device, const external_gamepad::rumble_command & command, bool & ok)
{
	jmethodID get_vibrator = method(env, env.GetObjectClass(device), "getVibrator", "()Landroid/os/Vibrator;");
	jobject vibrator = get_vibrator ? env.CallObjectMethod(device, get_vibrator) : nullptr;
	if (failed(env) or not vibrator)
		return 0;
	jclass vibrator_class = find(env, "android/os/Vibrator");
	jmethodID has = method(env, vibrator_class, "hasVibrator", "()Z");
	jmethodID cancel = method(env, vibrator_class, "cancel", "()V");
	jmethodID vibrate = method(env, vibrator_class, "vibrate", "(Landroid/os/VibrationEffect;)V");
	const bool any = has and env.CallBooleanMethod(vibrator, has);
	if (failed(env) or not any)
		return 0;
	if (not cancel or not vibrate)
		return 1;
	const int level = std::max(command.level[0], command.level[1]);
	if (level == 0)
		env.CallVoidMethod(vibrator, cancel);
	else if (jobject shot = one_shot(env, command.duration, level))
		env.CallVoidMethod(vibrator, vibrate, shot);
	else
		return 1;
	ok = not failed(env);
	return 1;
}
} // namespace

bool external_gamepad::android_pad_present()
{
	return any_external_pad(jni::jni_thread::env(), [](jobject) { return true; });
}

void external_gamepad::android_pad_rumble(const rumble_command & command)
{
	JNIEnv & env = jni::jni_thread::env();
	const bool by_motor = android_get_device_api_level() >= 31;
	int motors = 0;
	bool ok = false;
	any_external_pad(env, [&](jobject device) {
		if (env.PushLocalFrame(32) != 0)
		{
			failed(env);
			return false;
		}
		motors = by_motor ? rumble_by_motor(env, device, command, ok) : rumble_as_one(env, device, command, ok);
		env.PopLocalFrame(nullptr);
		return motors > 0;
	});
	say_once(motors, ok);
}
