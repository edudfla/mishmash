# Trying to save the NPO stream to learn Dutch.

## Firefox uses pulse audio. \
`ffmpeg -sources` lists "alsa_output.pci-0000_00_1f.3.analog-stereo.monitor". \
## Things which did work
### This did work:
    > ffmpeg -f pulse -i alsa_output.pci-0000_00_1f.3.analog-stereo.monitor -ac 2 test.m4a
### This also did work:
    > ffmpeg -f pulse -i alsa_output.pci-0000_00_1f.3.analog-stereo.monitor -ac 2 test.mp3
### There is a nice player to check:
    > ffplay tests.m4a
### The page where the tips and hints were found:
    https://trac.ffmpeg.org/wiki/Capture/PulseAudio
The format m4a is Apple and can have some better quality than mp3 in certain scenarios. \
Since the point is to later break into chunks delimited by silence, it can also be saved in raw format (.wav). \

## Now trying to use the filter "sliencedetect".

    > ffmpeg -h filter=silencedetect 2>&1 | nl
        1  ffmpeg version 8.0.1-3ubuntu2+esm5 Copyright (c) 2000-2025 the FFmpeg developers
        2    built with gcc 15 (Ubuntu 15.2.0-16ubuntu1)
        3    configuration: --prefix=/usr --extra-version=3ubuntu2+esm5 --toolchain=hardened --libdir=/usr/lib/x86_64-linux-gnu --incdir=/usr/include/x86_64-linux-gnu --arch=amd64 --enable-gpl --disable-stripping --disable-pocketsphinx --disable-libcaca --disable-libmfx --disable-omx --enable-gnutls --enable-libaom --enable-libass --enable-libbs2b --enable-libcdio --enable-libcodec2 --enable-libdav1d --enable-libflite --enable-libfontconfig --enable-libfreetype --enable-libfribidi --enable-libglslang --enable-libgme --enable-libgsm --enable-libharfbuzz --enable-libmp3lame --enable-libmysofa --enable-libopenjpeg --enable-libopenmpt --enable-libopus --enable-librubberband --enable-libshine --enable-libsnappy --enable-libsoxr --enable-libspeex --enable-libtheora --enable-libtwolame --enable-libvidstab --enable-libvorbis --enable-libvpx --enable-libwebp --enable-libx265 --enable-libxml2 --enable-libxvid --enable-libzimg --enable-openal --enable-opencl --enable-opengl --disable-sndio --enable-libvpl --enable-libdc1394 --enable-libdrm --enable-libiec61883 --enable-chromaprint --enable-frei0r --enable-ladspa --enable-libbluray --enable-libdvdnav --enable-libdvdread --enable-libjack --enable-libjxl --enable-libpulse --enable-librabbitmq --enable-librist --enable-libsrt --enable-libssh --enable-libsvtav1 --enable-libx264 --enable-libzmq --enable-libzvbi --enable-lv2 --enable-sdl2 --enable-libplacebo --enable-librav1e --enable-librsvg --enable-shared
        4    libavutil      60.  8.100 / 60.  8.100
        5    libavcodec     62. 11.100 / 62. 11.100
        6    libavformat    62.  3.100 / 62.  3.100
        7    libavdevice    62.  1.100 / 62.  1.100
        8    libavfilter    11.  4.100 / 11.  4.100
        9    libswscale      9.  1.100 /  9.  1.100
        10    libswresample   6.  1.100 /  6.  1.100
        11  Filter silencedetect
        12    Detect silence.
        13      Inputs:
        14         #0: default (audio)
        15      Outputs:
        16         #0: default (audio)
        17  silencedetect AVOptions:
        18     n                 <double>     ..F.A...... set noise tolerance (from 0 to DBL_MAX) (default 0.001)
        19     noise             <double>     ..F.A...... set noise tolerance (from 0 to DBL_MAX) (default 0.001)
        20     d                 <duration>   ..F.A...... set minimum duration in seconds (default 2)
        21     duration          <duration>   ..F.A...... set minimum duration in seconds (default 2)
        22     mono              <boolean>    ..F.A...... check each channel separately (default false)
        23     m                 <boolean>    ..F.A...... check each channel separately (default false)
### Reference documentation for ffmped silencedetect filter

    https://ffmpeg.org/ffmpeg-filters.html#silencedetect

### Something like that does work:
    > ffmpeg -i test.wav -af silencedetect=noise=0.1:d=0.25 -f null -
Notice that the duration and noise are critical to breaking the stream.

### The following command line brought what seems balanced intervals:
    > ffmpeg -i test.wav -af silencedetect=noise=0.05:d=0.2 -f null - 2>&1 | less -INRS

### To play:
    > ffplay -ss 8.995646 -t (math 17.003875 - 8.995646) test.wav


### Tips and hints

1. When capturing, use `timeout` command line utility to avoid recording indefinitely: `timeout (math 34 x 60 + 10 + 10)s ffmpeg -f pulse -i alsa_output.pci-0000_00_1f.3.analog-stereo.monitor -ac 2 5-5-een-harde-wet-we-noemen-hem-terrorist-s12.m4a`
2. To list the silence data: `ffmpeg -i 5-5-een-harde-wet-we-noemen-hem-terrorist-s12.m4a -af silencedetect=noise=0.05:duration=0.2 -f null - 1>5-5-een-harde-wet-we-noemen-hem-terrorist-s12-silence_data.txt 2>&1`
3. To filter the interesting silence data: `rg -o -e '(?-u)\bsilence_(start|end|duration): [0-9.]+' -I -N 5-5-een-harde-wet-we-noemen-hem-terrorist-s12-silence_data.txt | less -INRS`
4. To play: `timeout (math 7.28575 - 3.237708 + .5)s ffplay -vn -nodisp -loop 1 -ss 3.237708 -t (math 7.28575 - 3.237708) 5-5-een-harde-wet-we-noemen-hem-terrorist-s12.m4a`

## Script to play interactively (mainly based on [Building a small REPL in Python](https://bernsteinbear.com/blog/simple-python-repl/))

```python
    #!/usr/bin/env python3
    # script begin 000
    # python3 (sed -n '/^    # script begin 000$/,/^    # script end 000$/s/    //p' audio_stream_slicer.md | psub)
    import click
    import code
    import os
    import pathlib
    import re
    import subprocess
    import sys
    from types import ModuleType
    from typing import Optional
    readline: Optional[ModuleType]
    try:
        import readline
    except ImportError:
        readline = None
    #-------------------------------------------------------------------------------
    class Config(object):
        def __init__(self, audio_file: str, silencedetect_data: list):
            self.audio_file: str = audio_file
            self.silencedetect_data: list = silencedetect_data

    class Repl(code.InteractiveConsole):

        def __init__(self, config: Config):
            super().__init__()
            self._config = config
            #
            # It is presumed that the stream finishes in a silent interval.
            #
            self._audio_starts = ["0"] + [t[1] for t in config.silencedetect_data if t[0] == "end"]
            self._audio_starts.pop()
            self._audio_ends = [t[1] for t in config.silencedetect_data if t[0] == "start"]
            self._pre_post_silences = ["0"] + [t[1] for t in config.silencedetect_data if t[0] == "duration"]
            self._atempo = 1.0
            self._asetrate = self.get_sample_rate()
            self._asetrate_default = self._asetrate

        def get_sample_rate(self):
            a = subprocess.Popen(["ffprobe", "-v", "quiet", "-print_format", "flat", "-show_streams", self._config.audio_file], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
            b, c = a.communicate()
            return int(re.findall(r"(?am)streams.stream.0.sample_rate=\"(.*)\"$", b.decode("utf-8"))[0])

        def runsource(self, source, filename="<input>", symbol="single"):
            if source.lower() in ['q', 'quit', 'x', 'exit']:
                sys.exit(0)
            if source[:2] == 'p ':
                interval = int(source[2:])
                if interval < len(self._audio_ends):
                    trailing_silence = float(self._pre_post_silences[interval])
                    if trailing_silence > 0.5:
                        trailing_silence = 0.5
                    ffplay_ss = float(self._audio_starts[interval])
                    if ffplay_ss > trailing_silence:
                        ffplay_ss -= trailing_silence
                    leading_silence = float(self._pre_post_silences[interval + 1])
                    if leading_silence > 0.5:
                        leading_silence = 0.5
                    ffplay_t = float(self._audio_ends[interval]) - ffplay_ss + leading_silence
                    # ffplay_cmd = ["ffplay", "-v", "quiet", "-vn", "-nodisp", "-loop", "1", "-ss", str(ffplay_ss), "-t", str(ffplay_t)]
                    ffplay_cmd = ["ffplay", "-v", "quiet", "-vn", "-nodisp", "-loop", "1"]
                    # ffplay_cmd = ["ffplay", "-loop", "1"]
                    ffplay_af = f"atrim=start={ffplay_ss}:duration={ffplay_t}"
                    if 1.0 != self._atempo:
                        ffplay_af += f",atempo={self._atempo}"
                    if self._asetrate != self._asetrate_default:
                        ffplay_af += f",asetrate={self._asetrate}"
                    ffplay_cmd += ["-af", ffplay_af]
                    ffplay_cmd.append(self._config.audio_file)
                    print(' '.join(ffplay_cmd))
                    ffplay = subprocess.Popen(ffplay_cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                    # ffplay.communicate()
                    # ffplay.wait()
                    #
                    # TODO: find a better way to handle ffplay instead of using wait with timeout.
                    # wait without timeout hangs.
                    try:
                        ffplay.wait(float((self._asetrate_default * ffplay_t ) / (self._asetrate * self._atempo)))
                    except subprocess.TimeoutExpired as e:
                        ffplay.terminate()
            elif source[:3] == 'pi ':
                a = source.split(' ')
                if len(a) != 3:
                    return
                i = int(a[1])
                if i < 0:
                    return
                j = int(a[2])
                if j >= len(self._audio_ends):
                    return
                trailing_silence = float(self._pre_post_silences[i])
                if trailing_silence > 0.5:
                    trailing_silence = 0.5
                ffplay_ss = float(self._audio_starts[i])
                if ffplay_ss > trailing_silence:
                    ffplay_ss -= trailing_silence
                leading_silence = float(self._pre_post_silences[j + 1])
                if leading_silence > 0.5:
                    leading_silence = 0.5
                ffplay_t = float(self._audio_ends[j]) - ffplay_ss + leading_silence
                # ffplay_cmd = ["ffplay", "-v", "quiet", "-vn", "-nodisp", "-loop", "1", "-ss", str(ffplay_ss), "-t", str(ffplay_t)]
                ffplay_cmd = ["ffplay", "-v", "quiet", "-vn", "-nodisp", "-loop", "1"]
                # ffplay_cmd = ["ffplay", "-loop", "1"]
                ffplay_af = f"atrim=start={ffplay_ss}:duration={ffplay_t}"
                if 1.0 != self._atempo:
                    ffplay_af += f",atempo={self._atempo}"
                if self._asetrate != self._asetrate_default:
                    ffplay_af += f",asetrate={self._asetrate}"
                ffplay_cmd += ["-af", ffplay_af]
                ffplay_cmd.append(self._config.audio_file)
                print(' '.join(ffplay_cmd))
                ffplay = subprocess.Popen(ffplay_cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                try:
                    ffplay.wait(float((self._asetrate_default * ffplay_t ) / (self._asetrate * self._atempo)))
                except subprocess.TimeoutExpired as e:
                    ffplay.terminate()
            elif source == 'n':
                print(len(self._audio_ends))
            elif source[:2] == 't ':
                n = int(source[2:])
                lst = [(float(t_i_t_f[1]) - float(t_i_t_f[0]), t_i_t_f[0], i) for i, t_i_t_f in enumerate(zip(self._audio_starts, self._audio_ends))]
                lst.sort()
                for i, j in enumerate(lst[-n:]):
                    print(i, j[2], j[1], j[0])
            elif source[:2] == 'b ':
                n = int(source[2:])
                lst = [(float(t_i_t_f[1]) - float(t_i_t_f[0]), t_i_t_f[0], i) for i, t_i_t_f in enumerate(zip(self._audio_starts, self._audio_ends))]
                lst.sort()
                for i, j in enumerate(lst[:n]):
                    print(i, j[2], j[1], j[0])
            elif source == 'h':
                print(f"""
                h - help
                q - quit
                n - number of segments
                p # - play segment #
                t # - list top # intervals ordered by duration
                b # - list bottom # intervals ordered by duration
                pi # # - play interval # to #
                atempo v - set atempo value (current = {self._atempo})
                asetrate v - set bitrate (current = {self._asetrate}, stream is {self._asetrate_default})
                """)
            elif source[:7] == "atempo ":
                self._atempo = float(source[7:])
            elif source[:9] == "asetrate ":
                self._asetrate = float(source[9:])

    @click.command("play_slices")
    @click.option('-a', '--audio-file', help="Path to the audio file")
    @click.option('-n', '--noise', default=0.05, help="Noise threshold level passed to ffmpeg silencedetect filter")
    @click.option('-d', '--duration', default=0.2, help="Duration threshold used passed to ffmpeg silencedetect filter")
    def play_slices(audio_file, noise, duration):
        if not os.path.exists(audio_file):
            raise Exception(f"File {audio_file} not found or not accessible.")
        if not os.path.isfile(audio_file):
            raise Exception(f"File {audio_file} is not a file.")
        a = pathlib.Path(audio_file)
        silence_detect_raw_data = ""
        silence_data_txt_path = f"{a.parent}{os.sep}{a.stem}-silence_data.txt"
        if not os.path.exists(silence_data_txt_path):
            cmd = ["ffmpeg", "-i", audio_file, "-af", f"silencedetect=noise={noise}:duration={duration}", "-f", "null", "-"]
            print(' '.join(cmd))
            ffmpeg_silence_detect = subprocess.Popen(["ffmpeg", "-i", audio_file, "-af", f"silencedetect=noise={noise}:duration={duration}", "-f", "null", "-"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, shell=False)
            stdout_data, stderr_data = ffmpeg_silence_detect.communicate()
            if 0 != ffmpeg_silence_detect.returncode:
                raise Exception(f"ffmpeg silencedetect failed f{ffmpeg_silence_detect.stderr.read()}.")
            silence_data_txt = open(silence_data_txt_path, "wb")
            silence_data_txt.write(stderr_data)
            silence_detect_raw_data = stderr_data
        else:
            silence_detect_raw_data = open(silence_data_txt_path).read()
        interesting_data = re.findall(r'(?am)\bsilence_(start|end|duration): ([0-9.+-]+)', silence_detect_raw_data)
        Repl(Config(audio_file, interesting_data)).interact(banner="type h<ENTER> for help", exitmsg="")

    #-------------------------------------------------------------------------------
    if __name__ == "__main__":
        play_slices(prog_name="play_slices.py")
    #-------------------------------------------------------------------------------
    # script end 000
```

# Switching to NVIDIA driver.

## Proof that NVIDIA driver is not the current:

    > glxinfo | fgrep OpenGL
    OpenGL vendor string: Intel

## Site with instructions:

    https://www.fosslinux.com/165571/switch-ubuntu-wayland-nvidia.htm

## Result of some of the steps used to check (from [How to Switch Ubuntu to Wayland on NVIDIA (Tested)](https://www.fosslinux.com/165571/switch-ubuntu-wayland-nvidia.htm)):

    > echo $XDG_SESSION_TYPE
    wayland
    > ls -l "$XDG_RUNTIME_DIR/$WAYLAND_DISPLAY"
    srwxrwxr-x 1 edudfla edudfla 0 Dec 29 22:11 /run/user/1000/wayland-0=
    > cat /proc/driver/nvidia/version
    NVRM version: NVIDIA UNIX x86_64 Kernel Module  580.196.11  Sat Nov 14 01:55:18 UTC 2026
    GCC version:
    > nvidia-smi
    Tue Dec 29 23:04:26 2026
    +-----------------------------------------------------------------------------------------+
    | NVIDIA-SMI 580.196.11             Driver Version: 580.196.11     CUDA Version: 13.0     |
    +-----------------------------------------+------------------------+----------------------+
    | GPU  Name                 Persistence-M | Bus-Id          Disp.A | Volatile Uncorr. ECC |
    | Fan  Temp   Perf          Pwr:Usage/Cap |           Memory-Usage | GPU-Util  Compute M. |
    |                                         |                        |               MIG M. |
    |=========================================+========================+======================|
    |   0  NVIDIA GeForce GTX 1050 Ti     Off |   00000000:01:00.0  On |                  N/A |
    | N/A   47C    P8            N/A  / 5001W |     101MiB /   4096MiB |      1%      Default |
    |                                         |                        |                  N/A |
    +-----------------------------------------+------------------------+----------------------+

    +-----------------------------------------------------------------------------------------+
    | Processes:                                                                              |
    |  GPU   GI   CI              PID   Type   Process name                        GPU Memory |
    |        ID   ID                                                               Usage      |
    |=========================================================================================|
    |    0   N/A  N/A            4031      G   /usr/bin/kwin_wayland                     1MiB |
    +-----------------------------------------------------------------------------------------+
    > sudo cat /sys/module/nvidia_drm/parameters/modeset
    Y
    > sudo cat /sys/module/nvidia_drm/parameters/fbdev
    Y
    > lsmod | grep nouveau || echo "nouveau not loaded"
    nouveau not loaded

All good. \
Works much better now. \
The core solution was `sudo ubuntu-drivers install nvidia:580`. \
The number `580` comes from consulting [What's a legacy driver? | NVIDIA](https://www.nvidia.com/en-us/drivers/unix/legacy-gpu/). \
The guide to install the correct driver and check if everything is in place was [How to Switch Ubuntu to Wayland on NVIDIA (Tested)](https://www.fosslinux.com/165571/switch-ubuntu-wayland-nvidia.htm). \
