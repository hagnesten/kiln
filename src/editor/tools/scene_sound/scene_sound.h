#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t sound_peaks_per_second = 200;

	constexpr double sound_drift_seconds = 0.08;

	constexpr double sound_scrub_seconds = 0.12;

	bool load_scene_sound ( const wchar_t* path, assets::sound_pcm& out, base::text& problem );

	void sound_to_stereo ( assets::sound_pcm& sound );

	void sound_peaks ( const assets::sound_pcm& sound, base::list < float >& out );

	double sound_seconds_at ( const scene_sound& sound, float frame, float fps );

	void scale_sound ( const assets::sound_pcm& sound, float volume, base::list < int16_t >& out );

	void mix_scene_sound ( const scene_sound& sound, float first_frame, float frames_per_second, float scene_fps, int32_t frames, float video_fps, int32_t rate, base::list < int16_t >& out );

}