"""Pack Gallery.cpp's fixture frames into an offline player and a text index."""
import argparse
import base64
import io
import json
from collections import Counter
from pathlib import Path

from PIL import Image

OBJ = Path('obj')
DOCS = Path('docs')


def png(image):
    out = io.BytesIO()
    image.save(out, format='PNG', optimize=True)
    return 'data:image/png;base64,' + base64.b64encode(out.getvalue()).decode('ascii')


def sheet(frames, w, h):
    # Store held poses only once. The timeline still has the native frame spacing.
    unique = {}
    order = [unique.setdefault(f, len(unique)) for f in frames]
    cols = min(len(unique), 8)
    atlas = Image.new('RGBA', (cols*w, ((len(unique)+cols-1)//cols)*h))
    for data, i in unique.items():
        frame = Image.frombytes('RGBA', (w, h), data, 'raw', 'BGRA')
        if not frame.getbbox():
            raise ValueError('empty frame')
        if w == 176:  # The device-resolution text layer is premultiplied.
            frame = Image.frombytes('RGBa', (w, h), frame.tobytes()).convert('RGBA')
        atlas.paste(frame, (i % cols*w, i // cols*h))
    return dict(w=w, h=h, cols=cols, order=order, src=png(atlas))


def catalogue():
    clips = []
    rows = (OBJ/'Gallery.tsv').read_text(encoding='utf-8').splitlines()
    with (OBJ/'Gallery.bgra').open('rb') as source:
        for line in rows:
            group, name, tag, cue, *numbers = line.split('\t')
            ms, step, w, h, classic = map(int, numbers)
            frames, faces = [], []
            for _ in range(0, ms, step):
                frames.append(source.read(w*h*4))
                if classic:
                    faces.append(source.read(46*17*4))
            item = dict(group=group, name=name, tag=tag, cue=cue, ms=ms, step=step, art=sheet(frames, w, h))
            if len(set(item['art']['order'])) == 1:
                item['tag'] += ' · Held pose'
                item['cue'] += ' The desktop holds this pose for the duration.'
            if classic:
                item['classic'] = sheet(faces, 46, 17)
            clips.append(item)
        if source.read(1) or len({c['name'] for c in clips}) != len(clips):
            raise ValueError('unconsumed frames or duplicate title')
    return clips


def build(reel):
    clips = catalogue()
    groups = Counter(c['group'] for c in clips)
    print(f'{len(clips)} previews, {sum(len(c["art"]["order"]) for c in clips)} samples, '
          f'{sum("classic" in c for c in clips)} classic comparisons')
    print(dict(groups))
    lines = ['# Bytecat · Animation index', '',
             '[Open the offline gallery](Animations.html) · [User guide](Guide.md) · [Rebuild the gallery](Development.md#animation-gallery)', '',
             f'{len(clips)} named previews, including {groups["Signature moves"]} signature moves and {groups["Special reactions"]} shared reactions. '
             'The total includes variations, held expressions, memory details, time cuts and sample icons. It is not a count of unique motions.', '',
             'Open `Animations.html` locally in a browser. Select a preview to replay it, scrub through frames or read its trigger. '
             'Use **Play collection** for a continuous showing of the current selection. Where available, **Classic** shows the earlier 46 × 17 artwork for comparison, not the current monitor.', '',
             'In the app, right-click the tray cat → **Advanced → Companion** for the personality, special reaction, pointer/keyboard and expression previews. '
             'This gallery uses native renders with fixture cats and scripted signals, not your saved cat or actual readings. Durations below are preview lengths.', '']
    for group, count in groups.items():
        lines.extend([f'## {group} ({count})', '', '| Preview | Detail | Length | When to look |', '| --- | --- | ---: | --- |'])
        for i, c in enumerate(clips, 1):
            if c['group'] == group:
                lines.append(f'| [{c["name"]}](Animations.html#{i}) | {c["tag"]} | {c["ms"]/1000:g} s | {c["cue"]} |')
        lines.append('')
    html = Path('packaging/Gallery.html').read_text(encoding='utf-8')
    if html.count('/*GALLERY_DATA*/') != 1:
        raise ValueError('missing gallery placeholder')
    payload = json.dumps(clips, separators=(',', ':'), ensure_ascii=False).replace('<', r'\u003c')
    (DOCS/'Animations.html').write_text(html.replace('/*GALLERY_DATA*/', payload), encoding='utf-8')
    (DOCS/'Animations.md').write_text('\n'.join(lines), encoding='utf-8')
    if reel:
        import GalleryReel
        GalleryReel.export(clips)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--reel', action='store_true', help='also render the MP4 overview')
    build(parser.parse_args().reel)
