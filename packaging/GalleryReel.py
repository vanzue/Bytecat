"""Optional silent overview. Only the packaging tool needs FFmpeg and Pillow."""
import base64
import io
import math
import os
from pathlib import Path
import subprocess

from PIL import Image, ImageDraw, ImageFont


# Show the four temperaments together and give each shot at least one loop.
def chapters(clips):
    for group in dict.fromkeys(c['group'] for c in clips):
        items = [c for c in clips if c['group'] == group]
        if group == 'Signature moves':
            for i in range(0, len(items), 4):
                yield items[i]['tag'].split(' · ')[-1], items[i:i+4]
        else:
            size = 6 if group == 'Special reactions' else 10
            for i in range(0, len(items), size):
                title = group if len(items) <= size else f'{group}   /   {i//size + 1}'
                yield title, items[i:i+size]


def frames(art, width, height):
    w, h, cols = art['w'], art['h'], art['cols']
    scale = min(height/h, width/w, 6 if w < 42 else 4)
    atlas = Image.open(io.BytesIO(base64.b64decode(art['src'].split(',')[1])))
    poses = []
    for i in range(max(art['order'])+1):
        x, y = i % cols*w, i // cols*h
        poses.append(atlas.crop((x, y, x+w, y+h)).resize(
            (int(w*scale), int(h*scale)), Image.Resampling.NEAREST))
    return [poses[i] for i in art['order']]


def render(clips):
    fonts = Path(os.environ['WINDIR'])/'Fonts'
    title_font, name_font = [ImageFont.truetype(str(fonts/'seguisb.ttf'), size) for size in (47, 25)]
    label, small = [ImageFont.truetype(str(fonts/'segoeui.ttf'), size) for size in (21, 19)]
    colors = ['#face97', '#c3b0fd', '#ffb4bb', '#88dad7']
    panels = ['#2c2727', '#252435', '#30242e', '#1d2c32']
    pages = list(chapters(clips))
    for number, (title, page) in enumerate(pages, 1):
        count = len(page)
        cols = 3 if count in (5, 6, 9) else 5 if count == 10 else 4
        rows = math.ceil(count/cols)
        bh = {1: 440, 2: 315, 3: 202}[rows]
        bw = (1472-(cols-1)*20)//cols
        base = Image.new('RGB', (1600, 900), '#14151b')
        d = ImageDraw.Draw(base)
        d.text((64, 53), 'B Y T E C A T    /    ANIMATION GALLERY', font=label, fill=colors[0], anchor='lm')
        d.text((64, 114), title, font=title_font, fill='#fff5e7', anchor='lm')
        d.text((1536, 113), f'{number:02}   /   {len(pages):02}', font=name_font, fill='#b2b1bf', anchor='rm')
        d.text((64, 860), 'Bytecat 0.23.0    /    Native previews · Sample readings · Time cuts',
               font=small, fill='#b2b1bf', anchor='lm')
        tracks = []
        for j, c in enumerate(page):
            row, col = divmod(j, cols)
            per_row = min(cols, count-row*cols)
            x = (1600-(bw+20)*per_row+20)//2 + col*(bw+20)
            y = 490-((bh+18)*rows-18)//2 + row*(bh+18)
            k = j % 4 if c['group'] in ('Signature moves', 'Greetings') else number % 4
            d.rounded_rectangle((x, y, x+bw, y+bh), radius=21, fill=panels[k])
            d.text((x+bw//2, y+bh-58), c['name'], font=name_font, fill='#fff5e7', anchor='mm')
            d.text((x+bw//2, y+bh-26), c['tag'], font=small, fill=colors[k], anchor='mm')
            poses = frames(c['art'], bw-32, bh-92)
            tracks.append((poses, x+(bw-poses[0].width)//2, y+(bh-85-poses[0].height)//2))
        length = max(60, math.ceil(max(c['ms'] for c in page)/75))
        for f in range(length):
            out = base.copy()
            for c, (poses, x, y) in zip(page, tracks):
                idx = min(len(poses)-1, (f*75 % (c['ms']+450))//c['step'])
                out.paste(poses[idx], (x, y), poses[idx])
            d = ImageDraw.Draw(out)
            d.rectangle((1130, 859, 1536, 862), '#383843')
            d.rectangle((1130, 859, 1130+406*(f+1)/length, 862), colors[0])
            yield out.tobytes()


def export(clips):
    Path('dist').mkdir(exist_ok=True)
    cmd = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24',
           '-s', '1600x900', '-framerate', '40/3', '-i', '-', '-an', '-c:v', 'libx264',
           '-pix_fmt', 'yuv420p', '-crf', '17', '-r', '30', '-preset', 'veryfast',
           '-movflags', '+faststart', 'dist/Bytecat-Animations.mp4']
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for frame in render(clips):
            encoder.stdin.write(frame)
    if encoder.returncode:
        raise subprocess.CalledProcessError(encoder.returncode, cmd)
