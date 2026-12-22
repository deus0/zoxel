// Doppler: a sound coming closer is read faster (higher), one leaving slower
//  - from how its offset from the listener changed in a frame, along the line between them, whichever of them moved
//  - moved too far in one frame, either of them teleported: none that frame
float sound_doppler(float3 last, float3 offset, double seconds) {
    if (seconds <= 0 || float3_distance(last, offset) / seconds > doppler_teleport_speed) {
        return 1;
    }
    const float closing = (float) ((float3_length(last) - float3_length(offset)) / seconds);
    return clampf(doppler_sound_speed / (doppler_sound_speed - doppler_strength * closing), doppler_speed_min,
        doppler_speed_max);
}
