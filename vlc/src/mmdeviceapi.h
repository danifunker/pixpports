/* mmdeviceapi.h: of Windows Vista: the one thing directsound.c names, for a way of starting that Windows XP never takes */
typedef struct { DWORD cbDirectXAudioActivationParams; GUID guidAudioSession; DWORD dwAudioStreamFlags; } DIRECTX_AUDIO_ACTIVATION_PARAMS;
