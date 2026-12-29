// SPDX-License-Identifier: BSL-1.0

#pragma once

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#define ANDROID_TILT_SNAP_GRAVITY 9.82f
#define ANDROID_TILT_SNAP_TOLERANCE 0.9f

#define ANDROID_TILT_SNAP_GAP_NS ((int64_t)500 * 1000 * 1000)

#define ANDROID_TILT_SNAP_FRESH_NS ((int64_t)100 * 1000 * 1000)

struct android_tilt_snap_state
{
	bool pending;
	bool have_gyro;
	bool have_accel;
	int64_t last_gyro_ns;
	int64_t last_accel_ns;
};

static inline void
android_tilt_snap_init(struct android_tilt_snap_state *s)
{
	s->pending = true;
	s->have_gyro = false;
	s->have_accel = false;
	s->last_gyro_ns = 0;
	s->last_accel_ns = 0;
}

static inline void
android_tilt_snap_on_accel(struct android_tilt_snap_state *s, int64_t timestamp_ns)
{
	s->have_accel = true;
	s->last_accel_ns = timestamp_ns;
}

static inline bool
android_tilt_snap_on_gyro(struct android_tilt_snap_state *s, int64_t timestamp_ns, bool *out_wants_snap)
{
	const bool gap = s->have_gyro && (timestamp_ns - s->last_gyro_ns) > ANDROID_TILT_SNAP_GAP_NS;
	if (gap) {
		s->pending = true;
	}
	s->have_gyro = true;
	s->last_gyro_ns = timestamp_ns;

	int64_t age_ns = timestamp_ns - s->last_accel_ns;
	if (age_ns < 0) {
		age_ns = -age_ns;
	}
	*out_wants_snap = s->pending && s->have_accel && age_ns <= ANDROID_TILT_SNAP_FRESH_NS;

	return gap;
}

static inline void
android_tilt_snap_done(struct android_tilt_snap_state *s)
{
	s->pending = false;
}

static inline struct xrt_vec3
android_tilt_snap_rotate(const struct xrt_quat *q, const struct xrt_vec3 *v)
{
	const float tx = 2.0f * (q->y * v->z - q->z * v->y);
	const float ty = 2.0f * (q->z * v->x - q->x * v->z);
	const float tz = 2.0f * (q->x * v->y - q->y * v->x);

	struct xrt_vec3 r;
	r.x = v->x + q->w * tx + (q->y * tz - q->z * ty);
	r.y = v->y + q->w * ty + (q->z * tx - q->x * tz);
	r.z = v->z + q->w * tz + (q->x * ty - q->y * tx);
	return r;
}

static inline bool
android_tilt_snap(struct xrt_quat *rot, const struct xrt_vec3 *accel, float *out_angle_rad)
{
	const float len = sqrtf(accel->x * accel->x + accel->y * accel->y + accel->z * accel->z);
	if (fabsf(len - ANDROID_TILT_SNAP_GRAVITY) >= ANDROID_TILT_SNAP_TOLERANCE) {
		return false;
	}

	struct xrt_vec3 w = android_tilt_snap_rotate(rot, accel);
	w.x /= len;
	w.y /= len;
	w.z /= len;

	struct xrt_quat c;
	if (w.y < -0.9999f) {
		c.x = 0.0f;
		c.y = 0.0f;
		c.z = 1.0f;
		c.w = 0.0f;
	} else {
		c.x = -w.z;
		c.y = 0.0f;
		c.z = w.x;
		c.w = 1.0f + w.y;
		const float c_len = sqrtf(c.x * c.x + c.z * c.z + c.w * c.w);
		c.x /= c_len;
		c.z /= c_len;
		c.w /= c_len;
	}

	const struct xrt_quat o = *rot;
	struct xrt_quat r;
	r.w = c.w * o.w - c.x * o.x - c.y * o.y - c.z * o.z;
	r.x = c.w * o.x + c.x * o.w + c.y * o.z - c.z * o.y;
	r.y = c.w * o.y - c.x * o.z + c.y * o.w + c.z * o.x;
	r.z = c.w * o.z + c.x * o.y - c.y * o.x + c.z * o.w;

	const float r_len = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
	rot->x = r.x / r_len;
	rot->y = r.y / r_len;
	rot->z = r.z / r_len;
	rot->w = r.w / r_len;

	const float cos_angle = w.y > 1.0f ? 1.0f : (w.y < -1.0f ? -1.0f : w.y);
	*out_angle_rad = acosf(cos_angle);
	return true;
}
