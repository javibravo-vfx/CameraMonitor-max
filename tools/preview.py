"""Draws what the plug-in would draw (the same list of items from src/) over an image. preview.py <test binary> <out.png> <image>"""
import subprocess, sys
from PIL import Image, ImageDraw, ImageFont
INK = [(0,0,0),(0,0,0),(244,244,244),(189,194,199),(79,196,106),(240,185,74),(153,153,153)]
FONT = "DejaVuSansCondensed.ttf"
def view(binary, W, H, aspect, framing, plate, *flags, opacity=60):  # flags: text size, then "nosf" without Safe Frames
    im = Image.new("RGB", (W, H), (56, 56, 56)); iw, ih = (W, round(W/aspect)) if W/aspect <= H else (round(H*aspect), H)
    s = max(iw/plate.width, ih/plate.height); p = plate.resize((round(plate.width*s), round(plate.height*s)))
    l, t = (p.width-iw)//2, (p.height-ih)//2; X, Y = (W-iw)//2, (H-ih)//2; im.paste(p.crop((l, t, l+iw, t+ih)), (X, Y)); d = ImageDraw.Draw(im, "RGBA")
    rows = [r.split("\t") for r in subprocess.run([binary, "dump", str(W), str(H), str(aspect), str(framing), "445", "42", *flags], capture_output=True, text=True, check=True).stdout.splitlines()]
    for k, x0, y0, x1, y1, ink, pt, text in rows:
        x0, y0, x1, y1 = map(float, (x0, y0, x1, y1)); c = INK[int(ink)]
        if k == "0": d.rectangle((round(x0), round(y0), round(x1)-1, round(y1)-1), fill=c + ((round(opacity*2.55),) if ink == "0" else ()))
        elif k == "1": d.line((x0, y0, x1, y1), fill=c)
        else: d.text((x0, y0), text.replace("~", "\u00b0"), fill=c, anchor="ls", font=ImageFont.truetype(FONT, round(int(pt)*96/72)))
    x = 8  # Max's own menu, as a reference
    for t in ("+", "PREVIZ_cam_A", "Standard", "Default Shading"):
        f = ImageFont.truetype(FONT, 17); w = d.textlength(t, font=f) + 14; d.rounded_rectangle((x, 9, x+w, 35), 4, fill=(45, 45, 45)); d.text((x+7, 28), t, fill=(200, 200, 200), anchor="ls", font=f); x += w + 7
    return im
if __name__ == "__main__":
    plate = Image.open(sys.argv[3]).convert("RGB"); b = sys.argv[1]
    rows = [view(b, 1344, 870, 16/9, 0, plate, "0.0105", "nosf"), view(b, 1344, 870, 16/9, 0, plate, "0.014", "nosf"), view(b, 1344, 870, 2.39, 0, plate, "0.0105", "nosf")]
    c = Image.new("RGB", (1384, sum(i.height + 20 for i in rows) + 20), (30, 30, 30)); y = 20
    for i in rows: c.paste(i, (20, y)); y += i.height + 20
    c.save(sys.argv[2])
