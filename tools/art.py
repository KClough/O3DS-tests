"""art.py <title> <icon.png> <banner.png> <silence.wav>: plain drawn pictures for a test title (no game art)."""
import sys, wave
from PIL import Image, ImageDraw, ImageFont
def font(n):
    for p in ("/System/Library/Fonts/Supplemental/Arial Bold.ttf", "/System/Library/Fonts/Helvetica.ttc"):
        try: return ImageFont.truetype(p, n)
        except OSError: pass
    return ImageFont.load_default()
def fit(d, t, w, n):
    while n > 7 and d.textlength(t, font=font(n)) > w: n -= 1
    return font(n)
title, icon, banner, wav = sys.argv[1:]
i = Image.new("RGB", (48, 48), (20, 60, 110)); d = ImageDraw.Draw(i)
d.text((24, 15), "OLD", font=font(15), fill="white", anchor="mm"); d.text((24, 30), "TEST", font=font(13), fill=(255, 210, 70), anchor="mm")
w = "".join(x[0] for x in title.replace("(", "").split())[:4] if " " in title else title[:7]
d.text((24, 42), w, font=fit(d, w, 44, 10), fill="white", anchor="mm"); i.save(icon)
b = Image.new("RGBA", (256, 128), (20, 60, 110, 255)); d = ImageDraw.Draw(b)
d.text((128, 45), title, font=fit(d, title, 236, 34), fill="white", anchor="mm"); d.text((128, 92), "Old 3DS test build", font=font(20), fill=(255, 210, 70), anchor="mm"); b.save(banner)
s = wave.open(wav, "wb"); s.setnchannels(1); s.setsampwidth(2); s.setframerate(16000); s.writeframes(b"\0\0" * 8000); s.close()
