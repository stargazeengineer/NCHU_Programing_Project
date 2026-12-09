"""Display-only WGS84 reference points (latitude, longitude), not solver distances.
Unidentified model names intentionally have no geographic coordinates.
"""
from math import radians, sin, cos, asin, sqrt, isfinite
import re

# Approximate representative public points. Source notes in README.md.
GEO = {
    0: (24.13781, 120.68336),  # Miyahara
    3: (24.15058, 120.68553),  # Yizhong shopping district
    6: (24.14469, 120.66263),
    7: (24.14119, 120.66331),
    16: (24.17951, 120.64632),
    17: (24.16293, 120.64050),
    22: (24.13368, 120.60983),
    35: (24.30569, 120.54764),
    41: (24.27231, 120.74082),  # representative bike path point
    48: (24.14431, 120.68571),
    52: (24.14841, 120.66478),
    55: (24.14236, 120.67882),
    61: (24.32394, 120.69650),  # resort area
    64: (24.34489, 120.62381),
    68: (24.18972, 120.81244),
    72: (24.27604, 120.77887),  # representative bike path point
    77: (24.33222, 120.72972),
    88: (24.13700, 120.68680),
    91: (24.15240, 120.68486),
    95: (24.15124, 120.66385),
    104: (24.06306, 120.70078),
    108: (24.04710, 120.68822),
    112: (24.29341, 120.52122),
    125: (24.20333, 121.00916),
}
# These references can be starting locations, but are NOT added to the solver's 28 spots.
LANDMARKS = {
    '高鐵台中站（高鐵烏日站 / THSR Taichung）': (24.11170, 120.61610),
    '國立自然科學博物館（科博館 / NMNS）': (24.15723, 120.66606),
    '台中國際機場（清泉崗 / Taichung Airport）': (24.26500, 120.62083),
    '秋紅谷廣場（秋紅谷 / Maple Garden）': (24.16720, 120.63863),
    '國立中興大學（中興大學 / 興大 / NCHU）': (24.12408, 120.67506),
}
ALIASES = {88:'台中火車站 臺中車站 台鐵 TRA', 7:'國美館', 16:'逢甲商圈', 17:'台中歌劇院', 95:'勤美 CMP', 0:'日出', 41:'后里鐵馬道', 52:'經國綠園道'}


def distance_km(a, b):
    """Haversine great-circle distance between two (lat, lon) pairs."""
    lat1, lon1 = map(radians, a)
    lat2, lon2 = map(radians, b)
    h = sin((lat2-lat1)/2)**2 + cos(lat1)*cos(lat2)*sin((lon2-lon1)/2)**2
    return 6371.0088 * 2 * asin(sqrt(min(1.0, max(0.0, h))))


def nearest_spot(point, spots):
    """Return (spot ID, geographic distance km) among geolocated database spots."""
    choices = [(distance_km(point, coord), i) for i, coord in GEO.items() if i in spots]
    if not choices:
        raise ValueError('沒有可供比對的地理座標。')
    dist, i = min(choices)
    return i, dist


def parse_coordinates(text):
    parts = re.split(r'[,，\s]+', text.strip())
    if len(parts) != 2:
        raise ValueError('請輸入緯度、經度，例如 24.137, 120.687。')
    try:
        lat, lon = map(float, parts)
    except ValueError:
        raise ValueError('緯度與經度必須是數字。') from None
    if not (isfinite(lat) and isfinite(lon) and 23.9 <= lat <= 24.6 and 120.3 <= lon <= 121.5):
        raise ValueError('請輸入台中及鄰近區域的座標（緯度在前、經度在後）。')
    return lat, lon
