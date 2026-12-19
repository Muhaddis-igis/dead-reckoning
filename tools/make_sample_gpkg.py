"""Build samples/nust_h12.gpkg from OpenStreetMap data.

Downloads building and road ways for a small area around NUST H-12,
Islamabad, from the Overpass API and writes a GeoPackage with two layers:

  buildings  polygons  osm_id, name, building, amenity, healthcare, emergency,
                       power, man_made, office, shop, building_levels, height
  roads      lines     osm_id, name, highway, lanes, oneway

Coordinates stay in WGS84 (EPSG:4326), as exported by most GIS tools.
The application itself never goes online: this script only prepares the
sample file. Data (c) OpenStreetMap contributors, ODbL 1.0.

Usage:  python tools/make_sample_gpkg.py [--cache osm.json] [--out samples/nust_h12.gpkg]
Needs:  requests, geopandas (with pyogrio), shapely
"""

import argparse
import json
import os

import geopandas as gpd
import requests
from shapely.geometry import LineString, Polygon

BBOX = (33.637, 72.982, 33.650, 72.998)  # south, west, north, east
QUERY = """[out:json][timeout:90];
(way["building"]({s},{w},{n},{e});way["highway"]({s},{w},{n},{e}););
out tags geom;"""
ENDPOINTS = ["https://overpass-api.de/api/interpreter", "https://overpass.kumi.systems/api/interpreter"]

BUILDING_TAGS = ["name", "building", "amenity", "healthcare", "emergency", "power", "man_made",
                 "office", "shop", "building:levels", "height"]
ROAD_TAGS = ["name", "highway", "lanes", "oneway"]


def download(cache):
    if cache and os.path.exists(cache):
        with open(cache, "rb") as f:
            return json.load(f)
    s, w, n, e = BBOX
    query = QUERY.format(s=s, w=w, n=n, e=e)
    last = None
    for url in ENDPOINTS:
        try:
            r = requests.post(url, data={"data": query}, timeout=150,
                              headers={"User-Agent": "DeadReckoning-sample/1.0 (university project)"})
            r.raise_for_status()
            if cache:
                os.makedirs(os.path.dirname(os.path.abspath(cache)), exist_ok=True)
                with open(cache, "wb") as f:
                    f.write(r.content)
            return r.json()
        except requests.RequestException as ex:  # try the next mirror
            last = ex
    raise SystemExit(f"Overpass download failed: {last}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cache", default=None, help="read/write the raw Overpass JSON here")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "samples", "nust_h12.gpkg"))
    args = ap.parse_args()

    data = download(args.cache)
    buildings, roads = [], []
    for el in data.get("elements", []):
        if el.get("type") != "way" or "geometry" not in el:
            continue
        tags = el.get("tags", {})
        pts = [(g["lon"], g["lat"]) for g in el["geometry"]]
        if "building" in tags and len(pts) >= 4 and pts[0] == pts[-1]:
            poly = Polygon(pts)
            if not poly.is_valid or poly.area == 0:
                continue
            row = {"osm_id": el["id"], "geometry": poly}
            for t in BUILDING_TAGS:
                row[t.replace(":", "_")] = tags.get(t)
            buildings.append(row)
        elif "highway" in tags and len(pts) >= 2:
            row = {"osm_id": el["id"], "geometry": LineString(pts)}
            for t in ROAD_TAGS:
                row[t] = tags.get(t)
            roads.append(row)

    out = os.path.abspath(args.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if os.path.exists(out):
        os.remove(out)
    gpd.GeoDataFrame(buildings, crs="EPSG:4326").to_file(out, layer="buildings", driver="GPKG", engine="pyogrio")
    gpd.GeoDataFrame(roads, crs="EPSG:4326").to_file(out, layer="roads", driver="GPKG", engine="pyogrio")
    print(f"wrote {out}: {len(buildings)} buildings, {len(roads)} roads")


if __name__ == "__main__":
    main()
