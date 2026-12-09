"""Interactive public basemap; approximate markers only, no road routing."""
import plotly.graph_objects as go
from locations import GEO


def route_map(plan, config, spots, name, colors, clock):
    fig = go.Figure()
    visited = {p['id'] for p in plan['steps']}
    visible = []
    missing = [i for i in config['ids'] if i not in GEO]

    def points_trace(points, title, color, size, texts, hover, **kwargs):
        if not points:
            return
        visible.extend(points)
        fig.add_trace(go.Scattermap(lat=[p[0] for p in points], lon=[p[1] for p in points],
            mode='markers', name=title, marker=dict(color=color, size=size),
            text=texts, customdata=hover, hovertemplate='%{text}<br>%{customdata}<extra></extra>', **kwargs))

    remaining = [i for i in config['ids'] if i not in visited and i in GEO]
    points_trace([GEO[i] for i in remaining], '未安排', '#8696A0', 9,
        [name(i) for i in remaining], [f"模型 ({spots[i]['x']}, {spots[i]['y']})" for i in remaining])
    for d in range(1, config['days']+1):
        steps = [(n, p) for n,p in enumerate((p for p in plan['steps'] if p['day']==d),1) if p['id'] in GEO]
        points_trace([GEO[p['id']] for _,p in steps], f'Day {d}', colors[(d-1)%len(colors)], 15,
            [f'{n}. {name(p["id"])}' for n,p in steps],
            [f"{clock(p['start'])}–{clock(p['end'])} · 模型 ({spots[p['id']]['x']}, {spots[p['id']]['y']})" for _,p in steps])
    start_id = config.get('start_id')
    # Backward compatibility with older session data: exact grid match only.
    if 'start_id' not in config:
        start_id = next((i for i,s in spots.items() if i in GEO and (s['x'],s['y'])==(config['x'],config['y'])), None)
    if start_id in GEO:
        points_trace([GEO[start_id]], '模型起點', '#243B53', 21,
            [f'起點：{name(start_id)}'], [f"模型 ({config['x']}, {config['y']})"])
        # Smaller white inner dot leaves a distinctive outline around the marker.
        fig.add_trace(go.Scattermap(lat=[GEO[start_id][0]],lon=[GEO[start_id][1]],mode='markers',marker=dict(color='#FFFFFF',size=7),showlegend=False,hoverinfo='skip'))
    requested_point = config.get('requested_point')
    if requested_point and (start_id not in GEO or tuple(requested_point)!=GEO[start_id]):
        points_trace([requested_point], '原始出發地', '#A33C89', 13,
            [config.get('start_request','自訂地理座標')], ['僅供定位參考，求解使用最近資料庫景點'])
    if visible:
        lats,lons = zip(*visible)
        center=dict(lat=(min(lats)+max(lats))/2,lon=(min(lons)+max(lons))/2)
        span=max(max(lats)-min(lats),max(lons)-min(lons))
        zoom=10 if span>0.30 else 11 if span>0.14 else 12 if span>0.065 else 13 if span>0.025 else 14
    else:
        center=dict(lat=24.18,lon=120.68); zoom=10
    fig.update_layout(map=dict(style='open-street-map',center=center,zoom=zoom),height=520,
        margin=dict(l=0,r=0,t=10,b=0),legend=dict(orientation='h',y=1.02),showlegend=True)
    return fig, missing, start_id in GEO
