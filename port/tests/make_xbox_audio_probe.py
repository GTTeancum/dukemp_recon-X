"""Generate tiny nonmusical diagnostic click fixtures; no game assets exist here."""
import pathlib, subprocess, sys, wave, struct
if len(sys.argv)!=2:
    raise SystemExit("usage: make_xbox_audio_probe.py NEW_EXISTING_BUILD_DIR")
out=pathlib.Path(sys.argv[1])
def wav(path,rate):
    frames=rate//10
    # A single bipolar impulse, 2ms each side, then silence.
    samples=([12000]*(rate//500)+[-12000]*(rate//500)+
             [0]*(frames-2*(rate//500)))
    with wave.open(str(path),"wb") as f:
        f.setnchannels(1);f.setsampwidth(2);f.setframerate(rate)
        f.writeframes(struct.pack("<"+"h"*frames,*samples))
wav(out/"click.wav",48000)
wav(out/"click-source.wav",24000)
subprocess.run(["ffmpeg","-nostdin","-v","error","-y","-i",str(out/"click-source.wav"),
                "-map_metadata","-1","-c:a","libvorbis","-q:a","3",str(out/"click.ogg")],check=True)
with (out/"src"/"audio_probe_data.h").open("w") as f:
    f.write("// Generated nonmusical diagnostic click data; private build only.\n")
    for leaf,name in (("click.wav","probe_wav"),("click.ogg","probe_ogg")):
        data=(out/leaf).read_bytes()
        f.write("static const unsigned char "+name+"[] = {\n")
        for i in range(0,len(data),24):
            f.write(",".join(str(b) for b in data[i:i+24])+",\n")
        f.write("};\n")
