"""Maakt Resources/eu_map.png: de grond onder de vluchtmissie door Europa (v7.4.0).

Bron: Natural Earth 1:50m (landen, meren, rivieren), publiek domein (naturalearthdata.com).
Downloads staan in tools/cache/ (ne_50m_admin_0_countries/lakes/rivers .geojson, van github.com/nvkelso/natural-earth-vector).

Projectie (moet gelijk zijn aan Game/nljobs.c): x = (lon - EU_LON0) * EU_KX, z = -(lat - EU_LAT0) * EU_KZ (spelmeters),
1 spelmeter = 100 echte meter. De afbeelding beslaat lon LON_MIN..LON_MAX, lat LAT_MIN..LAT_MAX.

Gebruik: py tools/build_eu_map.py
"""
import json
import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, "tools", "cache")
OUT = os.path.join(ROOT, "Resources", "eu_map.png")
LON_MIN, LON_MAX, LAT_MIN, LAT_MAX = -11.0, 31.0, 35.0, 61.0
W, H = 1536, 1536
SS = 2   # supersampling

CITIES = [("Amsterdam", 52.37, 4.90), ("Brussel", 50.85, 4.35), ("Parijs", 48.86, 2.35), ("Madrid", 40.42, -3.70),
          ("Rome", 41.90, 12.50), ("Wenen", 48.21, 16.37), ("Berlijn", 52.52, 13.40), ("Kopenhagen", 55.68, 12.57),
          ("Londen", 51.51, -0.13), ("Lissabon", 38.72, -9.14), ("Barcelona", 41.39, 2.17), ("Milaan", 45.46, 9.19),
          ("Praag", 50.08, 14.44), ("Warschau", 52.23, 21.01), ("Stockholm", 59.33, 18.07), ("Oslo", 59.91, 10.75),
          ("Dublin", 53.35, -6.26), ("Zurich", 47.38, 8.54), ("Munchen", 48.14, 11.58), ("Hamburg", 53.55, 9.99),
          ("Budapest", 47.50, 19.04), ("Athene", 37.98, 23.73), ("Marseille", 43.30, 5.37), ("Lyon", 45.76, 4.84),
          ("Frankfurt", 50.11, 8.68), ("Luxemburg", 49.61, 6.13), ("Bern", 46.95, 7.45), ("Ljubljana", 46.06, 14.51),
          ("Zagreb", 45.81, 15.98), ("Bratislava", 48.15, 17.11), ("Venetie", 45.44, 12.33), ("Napels", 40.85, 14.27),
          ("Sevilla", 37.39, -5.98), ("Porto", 41.15, -8.61), ("Bordeaux", 44.84, -0.58), ("Edinburgh", 55.95, -3.19),
          ("Gdansk", 54.35, 18.65), ("Riga", 56.95, 24.11), ("Vilnius", 54.69, 25.28), ("Helsinki", 60.17, 24.94),
          ("Tallinn", 59.44, 24.75), ("Belgrado", 44.79, 20.45), ("Boekarest", 44.43, 26.10), ("Sofia", 42.70, 23.32)]

LAND = [(126, 166, 98), (150, 170, 102), (170, 168, 112), (118, 152, 96), (160, 156, 104), (136, 160, 112), (176, 176, 120),
        (146, 150, 96), (128, 140, 92)]


def px(lon, lat):
    return ((lon - LON_MIN) / (LON_MAX - LON_MIN) * W * SS, (LAT_MAX - lat) / (LAT_MAX - LAT_MIN) * H * SS)


def polys(geom):
    if geom["type"] == "Polygon":
        return [geom["coordinates"]]
    if geom["type"] == "MultiPolygon":
        return geom["coordinates"]
    return []


def main():
    img = Image.new("RGB", (W * SS, H * SS), (46, 92, 150))
    dr = ImageDraw.Draw(img)
    # zee: iets lichter langs de kust komt later via een vervaagd landmasker
    countries = json.load(open(os.path.join(CACHE, "ne_50m_admin_0_countries.geojson"), encoding="utf-8"))["features"]
    mask = Image.new("L", (W * SS, H * SS), 0)
    md = ImageDraw.Draw(mask)
    for f in countries:
        c = LAND[int(f["properties"].get("MAPCOLOR9", 1) or 1) % len(LAND)]
        for poly in polys(f["geometry"]):
            ring = [px(x, y) for x, y in poly[0]]
            if len(ring) >= 3:
                dr.polygon(ring, fill=c)
                md.polygon(ring, fill=255)
    # ondiepe zee langs de kust
    shelf = mask.filter(ImageFilter.GaussianBlur(18 * SS))
    sea = Image.new("RGB", img.size, (78, 140, 190))
    base = Image.new("RGB", img.size, (46, 92, 150))
    sea_mix = Image.composite(sea, base, shelf)
    img = Image.composite(img, sea_mix, mask)
    dr = ImageDraw.Draw(img)
    # reliëf-ruis op het land (lichte vlekken)
    rnd = random.Random(7)
    noise = Image.new("L", (W // 8, H // 8))
    noise.putdata([rnd.randint(0, 255) for _ in range((W // 8) * (H // 8))])
    noise = noise.resize(img.size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(6 * SS))
    dark = Image.new("RGB", img.size, (92, 120, 74))
    land_n = Image.composite(dark, img, noise.point(lambda v: int(max(0, v - 128) * 0.55)))
    img = Image.composite(land_n, img, mask)
    dr = ImageDraw.Draw(img)
    for f in json.load(open(os.path.join(CACHE, "ne_50m_lakes.geojson"), encoding="utf-8"))["features"]:
        for poly in polys(f["geometry"]):
            ring = [px(x, y) for x, y in poly[0]]
            if len(ring) >= 3:
                dr.polygon(ring, fill=(70, 128, 184))
    for f in json.load(open(os.path.join(CACHE, "ne_50m_rivers.geojson"), encoding="utf-8"))["features"]:
        g = f["geometry"]
        lines = [g["coordinates"]] if g["type"] == "LineString" else (g["coordinates"] if g["type"] == "MultiLineString" else [])
        for ln in lines:
            dr.line([px(x, y) for x, y in ln], fill=(74, 132, 186), width=2 * SS)
    # landsgrenzen
    for f in countries:
        for poly in polys(f["geometry"]):
            ring = [px(x, y) for x, y in poly[0]]
            if len(ring) >= 3:
                dr.line(ring + [ring[0]], fill=(70, 70, 64), width=SS)
    # steden
    try:
        font = ImageFont.truetype("arialbd.ttf", 12 * SS)
    except OSError:
        font = ImageFont.load_default()
    for nm, la, lo in CITIES:
        x, y = px(lo, la)
        r = 3 * SS
        dr.ellipse([x - r, y - r, x + r, y + r], fill=(250, 250, 245), outline=(30, 30, 30), width=SS)
        dr.text((x + 7 * SS, y - 9 * SS), nm, font=font, fill=(255, 255, 255), stroke_width=2 * SS, stroke_fill=(30, 30, 30))
    img = img.resize((W, H), Image.LANCZOS)
    img.save(OUT, optimize=True)
    print("%s %dx%d %.1f MB" % (OUT, W, H, os.path.getsize(OUT) / 1048576))


main()
