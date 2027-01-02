#!/usr/bin/env python3
"""plugins.py VLC: for each plugin of LIST below, a line "name directory flags|libraries|sources", from VLC's own Makefile.am files."""
import re, sys, glob, os
V = sys.argv[1]; M = V + '/modules/'
LIST = '''
access: filesystem http access_concat imem idummy timecode access_mms
access_output: access_output_dummy access_output_file access_output_udp access_output_http
audio_filter: remap trivial_channel_mixer simple_channel_mixer audio_format ugly_resampler scaletempo equalizer normvol compressor gain stereo_widen karaoke mono headphone_channel_mixer chorus_flanger param_eq spatializer
audio_mixer: float_mixer integer_mixer
audio_output: directsound waveout afile adummy
codec: avcodec adpcm araw g711 lpcm uleaddvaudio aes3 rawvideo cc cvdsub ddummy dvbsub edummy scte18 scte27 spudec stl subsdec subsusf svcdsub t140 textst ttml webvtt
control: dummy hotkeys oldrc win_hotkeys win_msg gestures
demux: ts avi wav aiff au caf demux_cdg demux_stl demuxdump diracsys es flacsys h26x image mjpeg mpgv nsc nsv nuv playlist ps pva rawaud rawdv rawvid real smf subtitle tta ty vc1 vobsub voc xa mp4 asf directory_demux noseek
keystore: memory_keystore
logger: console_logger file_logger
meta_engine: folder
misc: stats fingerprinter
packetizer: packetizer_av1 packetizer_copy packetizer_mpegvideo packetizer_mpeg4video packetizer_mpeg4audio packetizer_mpegaudio packetizer_h264 packetizer_vc1 packetizer_mlp packetizer_dirac packetizer_flac packetizer_hevc packetizer_a52 packetizer_dts
services_discovery: mediadirs windrive
spu: subsdelay logo marq mosaic rss audiobargraph_v
stream_extractor:
stream_filter: inflate cache_read cache_block prefetch record skiptags hds
text_renderer: tdummy freetype
video_chroma: swscale grey_yuv i420_rgb i420_yuy2 i420_nv12 i422_i420 i422_yuy2 yuy2_i420 yuy2_i422 rv32 chain yuvp i420_10_p010
video_filter: adjust alphamask anaglyph antiflicker ball blend blendbench bluescreen canvas colorthres croppadd deinterlace edgedetection erase extract fps freeze gaussianblur gradfun gradient grain hqdn3d invert magnify mirror motionblur motiondetect oldmovie posterize psychedelic puzzle ripple rotate scale scene sepia sharpen transform vhs wave
video_output: wingdi directdraw vdummy vmem drawable yuv
video_splitter: clone panoramix wall
visualization: visual
gui: winui
'''
FF = '-I$FF -I$FFS'
FLAGS = {'ts': '-I$G', 'freetype': '-I$S/../freetype-2.13.1/include -DHAVE_WIN32_FONTS', 'inflate': '-I$Z', 'mp4': '-I$Z', 'directsound': '-DINITGUID', 'avcodec': FF + ' -DHAVE_AVCODEC -DMERGE_FFMPEG', 'swscale': FF, 'directdraw': '-DDIRECTDRAW_VERSION=0x0700'}
LIBS = {'winui': '-lcomctl32 -lcomdlg32 -lshell32 -lole32 -lgdi32', 'ts': '$O/lib/dvbpsi.lib', 'freetype': '$O/lib/freetype.lib $O/lib/usp10.lib -lgdi32', 'inflate': '$O/lib/z.lib', 'mp4': '$O/lib/z.lib', 'filesystem': '$O/lib/shlwapi.lib', 'avcodec': '$FFLIBS $O/lib/z.lib', 'swscale': '$FFLIBS $O/lib/z.lib', 'directsound': '-lole32 $O/lib/dsound.lib', 'waveout': '-lwinmm', 'directdraw': '-lgdi32', 'wingdi': '-lgdi32', 'win_hotkeys': '-lgdi32'}
text = ''.join(open(f, encoding='utf-8').read() for f in sorted(glob.glob(M + '*/Makefile.am'))).replace('\\\n', ' ')
def sources(n):
    r = []
    for cond, op, val in re.findall(r'^()lib%s_plugin_la_SOURCES\s*(\+?=)\s*(.*)$' % re.escape(n), text, re.M):
        r += [x for x in val.split() if x.endswith(('.c', '.cpp', '.S'))]
    return list(dict.fromkeys(r))
COPY = ['video_chroma/copy.c']
EXTRA = {'avcodec': ['codec/avcodec/fourcc.c', 'codec/avcodec/chroma.c'], 'swscale': ['codec/avcodec/chroma.c'], 'i420_nv12': COPY, 'i420_10_p010': COPY,
         'directdraw': COPY, 'wingdi': COPY, 'flacsys': ['demux/xiph_metadata.c'], 'rotate': ['control/motionlib.c'], 'deinterlace': ['video_filter/deinterlace/common.c'],
         'webvtt': ['codec/webvtt/CSSGrammar.c', 'codec/webvtt/CSSLexer.c']}     # (what its small libraries have)
DROP = {'text_renderer/freetype/fonts/dwrite.cpp', 'text_renderer/freetype/fonts/fontconfig.c', 'text_renderer/freetype/fonts/android.c', 'text_renderer/freetype/fonts/darwin.c', 'video_output/win32/sensors.cpp', 'video_output/win32/win32touch.c', 'video_filter/deinterlace/merge_arm64.S', 'video_filter/deinterlace/merge_arm.S'}     # (Windows 7's sensors and gestures; assembly for other formats of objects)
WIN = {'posix', 'darwin', 'os2', 'linux', 'android', 'arm_neon'}
for line in LIST.strip().splitlines():
    d, names = line.split(':')
    for n in names.split():
        s = [M + x for x in sources(n) + EXTRA.get(n, []) if x not in DROP and not WIN & set(re.split(r'[/_.]', x)) and os.path.exists(M + x)]
        if n == 'winui': s = ['src/winui.c']
        if not s: print('no such plugin:', n, file=sys.stderr); continue
        print('|'.join((n, d, FLAGS.get(n, ''), LIBS.get(n, ''), ' '.join(s))))
