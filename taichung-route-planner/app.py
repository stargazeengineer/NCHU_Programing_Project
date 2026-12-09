import json
import streamlit as st
import pandas as pd
import plotly.graph_objects as go
from backend import Engine
from locations import GEO, LANDMARKS, ALIASES, nearest_spot, parse_coordinates
from map_view import route_map
import subprocess

st.set_page_config(page_title='台中行程最佳化', page_icon='🧭', layout='wide')
st.markdown('''<style>
.block-container {max-width: 1220px; padding-top: 2rem; padding-bottom: 3rem;}
[data-testid="stMetric"] {border:1px solid #DCE9E9; border-radius:14px; padding:16px; background:#F7FAFA !important; color:#183139 !important;}
[data-testid="stMetricLabel"], [data-testid="stMetricLabel"] *,
[data-testid="stMetricValue"], [data-testid="stMetricValue"] * {color:#183139 !important; opacity:1 !important; -webkit-text-fill-color:#183139 !important;}
[data-testid="stMetricLabel"], [data-testid="stMetricLabel"] * {font-weight:600;}
[data-testid="stMetricDelta"] {font-weight:600;}
.hero {background:linear-gradient(115deg,#103B48,#087F8C); border-radius:20px; padding:28px 32px; color:#fff; margin-bottom:20px;}
.hero h1 {font-size:2rem; color:#fff; margin:5px 0; padding:0;}
.hero p {margin:7px 0 0; color:#D6F0EE;}
.hero small {color:#BCE5DF; letter-spacing:2px;}
</style><div class="hero"><small>TAICHUNG / ROUTE OPTIMIZATION LAB</small><h1>台中行程最佳化</h1><p>DFS + Branch &amp; Bound · C++ 搜尋引擎 · 互動式行程分析</p></div>''', unsafe_allow_html=True)

NAMES={0:'宮原眼科',3:'一中街',6:'審計新村',7:'國立臺灣美術館',16:'逢甲夜市',17:'臺中國家歌劇院',22:'彩虹眷村',35:'高美濕地',41:'后豐鐵馬道',48:'台中公園',52:'草悟道',55:'第二市場',61:'麗寶樂園',64:'大甲鎮瀾宮',68:'新社古堡',72:'東豐自行車綠廊',77:'中社觀光花市',83:'Lu Tung Night Market',88:'台中車站',91:'中友百貨',95:'勤美誠品綠園道',99:'Dihua Street Taichung',104:'霧峰林家宅園',108:'亞洲大學現代美術館',112:'梧棲漁港',116:'Qingshui Cliff Park',120:'Dacun Orchard Trail',125:'谷關溫泉'}
COLORS=['#087F8C','#D97742','#5375BD','#9568A8','#63964A','#B45571','#687987']

def clock(n):
    return f'{n//60:02d}:{n%60:02d}'

@st.cache_resource
def get_engine():
    return Engine()

try:
    with st.spinner('初始化 C++ 搜尋引擎…'):
        engine=get_engine()
except (RuntimeError, OSError, subprocess.SubprocessError) as e:
    st.error('C++ 引擎初始化失敗。請確認 g++ 已安裝並可在 PATH 找到。')
    st.code(getattr(e,'stderr',None) or str(e)); st.stop()
spots={s['id']:s for s in engine.spots}
ids=list(spots)
def name(i): return NAMES.get(i,spots[i]['name'].replace('_',' '))
def label(i): return f'{name(i)}  ·  ID {i}'

def frame(plan):
    return pd.DataFrame([{'天數':p['day'],'景點':name(p['id']),'ID':p['id'],'抵達':clock(p['arrival']),'開始':clock(p['start']),'結束':clock(p['end']),'距離 (km)':p['distance'],'人潮':p['crowd'],'成本':p['cost']} for p in plan['steps']], columns=['天數','景點','ID','抵達','開始','結束','距離 (km)','人潮','成本'])

def timeline(plan, days):
    fig=go.Figure()
    for d in range(1,days+1):
        for p in [x for x in plan['steps'] if x['day']==d]:
            fig.add_trace(go.Bar(x=[p['end']-p['start']],base=[p['start']],y=[f'Day {d}'],orientation='h',marker_color=COLORS[(d-1)%len(COLORS)],text=[name(p['id'])],textposition='inside',showlegend=False,customdata=[[clock(p['start']),clock(p['end']),p['cost']]],hovertemplate='%{text}<br>%{customdata[0]}–%{customdata[1]}<br>成本 %{customdata[2]:.1f}<extra></extra>'))
    fig.update_layout(barmode='overlay',height=max(230,90+days*66),margin=dict(l=10,r=10,t=10,b=40),xaxis=dict(range=[540,1290],tickvals=list(range(540,1291,120)),ticktext=[clock(x) for x in range(540,1291,120)],title='時間'),yaxis=dict(categoryorder='array',categoryarray=[f'Day {d}' for d in range(days,0,-1)]),font=dict(size=12))
    return fig

def start_label(i):
    p=spots[i]
    aliases=ALIASES.get(i,'')
    return f"{name(i)} / {p['name'].replace('_',' ')} {aliases} · ({p['x']}, {p['y']})"

with st.sidebar:
    st.header('01 / 行程設定')
    st.caption('預設值與你的 C++ 版本相同')
    preset=st.radio('景點選擇模式', ['全部 28 個景點','自訂景點','10 景點實驗組'],key='preset')
    days=st.number_input('旅遊天數',1,7,4 if preset=='10 景點實驗組' else 2,key=f'days_{preset}')
    if preset=='自訂景點':
        picked=st.multiselect('想造訪的景點',ids,default=[0,6,48,17,16],format_func=label)
    elif preset=='10 景點實驗組':
        picked=[0,6,83,48,77,72,125,17,16,108]
        st.caption('已選取原本的 10 景點實驗組。')
    else:
        picked=ids
    with st.expander('起點與成本設定',expanded=True):
        mode=st.radio('起點設定方式',['搜尋地點名稱','輸入地理經緯度','手動模型 X / Y'])
        start_id=None; requested_point=None; start_request=''; valid_start=True
        if mode=='搜尋地點名稱':
            options=ids+list(LANDMARKS)
            selected=st.selectbox('出發地名稱（可輸入關鍵字搜尋）',options,index=options.index(0),format_func=lambda i: start_label(i) if isinstance(i,int) else i,key='start_place')
            if isinstance(selected,int):
                start_id=selected; start_request=name(selected)
            else:
                start_request=selected; requested_point=LANDMARKS[selected]
                start_id, dist=nearest_spot(requested_point,spots)
                st.caption(f'最近資料庫景點：{name(start_id)} · 直線約 {dist:.2f} km')
            x,y=spots[start_id]['x'],spots[start_id]['y']
            st.caption('可搜尋資料庫 28 個景點與內建常用地標；其他地點請使用經緯度模式。')
        elif mode=='輸入地理經緯度':
            st.caption('可在地圖網站點選公共地標並複製「緯度, 經度」，自動尋找最近的資料庫景點。')
            raw=st.text_input('緯度, 經度',value='24.137, 120.687',key='geo_input')
            try:
                requested_point=parse_coordinates(raw)
                start_id,dist=nearest_spot(requested_point,spots)
                start_request='自訂地理座標'
                x,y=spots[start_id]['x'],spots[start_id]['y']
                st.caption(f'最近資料庫景點：{name(start_id)} · 直線約 {dist:.2f} km')
            except ValueError as exc:
                valid_start=False; x,y=9,11
                st.warning(str(exc))
        else:
            a,b=st.columns(2)
            x=a.number_input('起點 X',0,30,9,key='manual_x')
            y=b.number_input('起點 Y',0,30,11,key='manual_y')
            matches=[i for i in ids if (spots[i]['x'],spots[i]['y'])==(x,y)]
            if matches:
                start_id=st.selectbox('此座標對應的景點（地圖顯示用）',matches,format_func=label,key=f'manual_match_{x}_{y}')
                start_request=name(start_id)
            else:
                start_request='自訂模型座標'
                st.caption('此模型座標沒有已知地理對應點，仍可求解，但地圖不顯示起點。')
        if valid_start:
            st.success(f"實際求解起點：{name(start_id) if start_id is not None else '自訂座標'}\n\nX = {x}　 Y = {y}")
            if start_id is not None and start_id not in GEO:
                st.caption('此景點有模型座標，但實際地理位置尚未確認。')
            same_grid=[i for i in ids if i!=start_id and (spots[i]['x'],spots[i]['y'])==(x,y)]
            if start_id is not None and same_grid:
                st.caption('共用模型座標：'+'、'.join(name(i) for i in same_grid)+'。C++ 對這些起點的計算相同。')
        st.caption('地理距離僅用來選起點；求解仍使用原 C++ 的模型距離。')
        budget=st.number_input('成本上限（0 = 不限制）',0.0,100000.0,0.0,step=50.0)
    submitted=st.button('開始最佳化',type='primary',use_container_width=True,disabled=not valid_start or not picked)
    st.divider()
    st.caption('每天 09:00–21:30｜4 分鐘 / km｜距離權重 3.0｜搜尋上限約 5 秒')
    st.caption('模型目標：先最大化景點數，再最小化成本。')

if submitted:
    if not picked:
        st.warning('請至少選擇一個景點。')
    else:
        config={'days':int(days),'x':int(x),'y':int(y),'budget':float(budget),'ids':list(picked)}
        try:
            with st.spinner('正在執行 DFS + Branch & Bound…'):
                result=engine.solve(**config)
            config.update(start_id=start_id,start_request=start_request,requested_point=requested_point)
            st.session_state['run']=(config,result)
        except (RuntimeError,ValueError,OSError,subprocess.SubprocessError) as e:
            st.error('求解失敗；請檢查輸入或伺服器資源。')
            st.code(getattr(e,'stderr',None) or str(e))

if 'run' not in st.session_state:
    st.subheader('02 / 規劃你的行程')
    st.info('從左側選擇旅遊天數與景點，按下「開始最佳化」即可產生行程。')
    a,b,c=st.columns(3)
    a.metric('景點資料庫',len(spots)); b.metric('預設旅遊天數','2 天'); c.metric('DFS 搜尋上限','5 秒')
    st.subheader('景點資料庫')
    st.dataframe(pd.DataFrame([{'ID':i,'景點':name(i),'原始名稱':s['name'],'座標':f"({s['x']}, {s['y']})",'地圖定位':'已對應' if i in GEO else '待確認','停留 (min)':s['duration'],'營業時間':f"{s['open']:02d}:00–{s['close']:02d}:00"} for i,s in spots.items()]),hide_index=True,use_container_width=True)
    st.caption('以上為專題原始模擬資料；地圖使用另建的概略經緯度對照，不代表即時營業資訊。')
    st.stop()

config,result=st.session_state['run']; dfs=result['dfs']; greedy=result['greedy']; requested=result['requested']
st.subheader('02 / 最佳化結果')
st.caption(f"上次執行設定：{config['days']} 天 · {requested} 個景點 · 起點 {name(config['start_id']) if config.get('start_id') is not None else '自訂模型座標'} ({config['x']}, {config['y']}) · 成本上限：{config['budget'] if config['budget']>0 else '不限'}")
if result['timed_out']:
    st.warning('TIME LIMIT｜已達搜尋時間上限，顯示目前找到的最佳可行解，尚未證明全域最優。')
else:
    st.success('COMPLETE｜搜尋完成，依目前模型、目標與數值容差取得最優解。')
metrics=st.columns(4)
metrics[0].metric('景點完成數',f"{dfs['visited']} / {requested}",f"{dfs['visited']-greedy['visited']:+d} vs Greedy")
metrics[1].metric('總成本',f"{dfs['cost']:.1f}")
metrics[2].metric('總距離',f"{dfs['distance']:.1f} km")
metrics[3].metric('總人潮',f"{dfs['crowd']}")
st.progress(dfs['visited']/requested,text=f"景點完成率 {dfs['visited']/requested:.1%}")

itinerary_tab,route_tab,comparison_tab,stats_tab=st.tabs(['每日行程','路線視覺化','演算法比較','搜尋效能'])
with itinerary_tab:
    choice=st.radio('顯示行程',['DFS + Branch & Bound','Greedy 初始解'],horizontal=True,key='plan_choice')
    plan=dfs if choice.startswith('DFS') else greedy
    st.plotly_chart(timeline(plan,config['days']),use_container_width=True,key='timeline')
    df=frame(plan)
    for d in range(1,config['days']+1):
        daydf=df[df['天數']==d]
        st.markdown(f'#### Day {d} · {len(daydf)} 個景點')
        if daydf.empty: st.caption('本日無安排景點。')
        else: st.dataframe(daydf.drop(columns='天數'),hide_index=True,use_container_width=True)
    missing=[label(i) for i in config['ids'] if i not in {p['id'] for p in plan['steps']}]
    with st.expander(f'未安排景點（{len(missing)}）'):
        st.write('、'.join(missing) if missing else '所有選取景點皆已安排。')
    st.download_button('下載行程 CSV',df.to_csv(index=False).encode('utf-8-sig'),file_name='itinerary.csv',mime='text/csv')
with route_tab:
    st.caption('真實台中地圖｜每日不同顏色、滑鼠移到景點可查看走訪順序與時間。只標概略位置，不代表道路導航；成本與距離仍沿用 C++ 模型。')
    route_choice=st.radio('路線來源',['DFS + Branch & Bound','Greedy 初始解'],horizontal=True,key='route_choice')
    map_plan=dfs if route_choice.startswith('DFS') else greedy
    fig,missing,has_start=route_map(map_plan,config,spots,name,COLORS,clock)
    st.plotly_chart(fig,use_container_width=True,key='route')
    if not has_start:
        st.caption('此模型起點尚無可靠地理座標，未在地圖上標示。')
    if missing:
        placed_in_plan={p['id'] for p in map_plan['steps']}
        with st.expander(f'尚未確認地理位置的景點（{len(missing)}）',expanded=any(i in placed_in_plan for i in missing)):
            st.write('、'.join(f'{name(i)}（ID {i}'+('，已排入行程' if i in placed_in_plan else '，未安排')+'）' for i in missing))
            st.caption('保留原 C++ 景點及結果，不任意指定地理位置。')
    st.caption('底圖 © OpenStreetMap contributors；經緯度為公開地標的概略位置。')
with comparison_tab:
    st.caption('同一組輸入下，比較 C++ 求解器的 Greedy 初始化結果與 DFS 最終結果。先比較景點數，相同時才比較總成本。')
    def per(p,k): return f"{p[k]/p['visited']:.2f}" if p['visited'] else '—'
    rows=[('景點數',dfs['visited'],greedy['visited']),('完成率',f"{dfs['visited']/requested:.1%}",f"{greedy['visited']/requested:.1%}"),('總成本',f"{dfs['cost']:.1f}",f"{greedy['cost']:.1f}"),('總距離 (km)',f"{dfs['distance']:.1f}",f"{greedy['distance']:.1f}"),('總人潮',dfs['crowd'],greedy['crowd']),('平均成本 / 景點',per(dfs,'cost'),per(greedy,'cost')),('平均距離 / 景點',per(dfs,'distance'),per(greedy,'distance')),('平均人潮 / 景點',per(dfs,'crowd'),per(greedy,'crowd')),('執行時間 (ms)',f"{dfs['elapsed_ms']:.6f}",f"{greedy['elapsed_ms']:.6f}")]
    st.dataframe(pd.DataFrame(rows,columns=['指標','DFS + B&B','Greedy']).astype(str),hide_index=True,use_container_width=True)
    a,b=st.columns(2)
    for col,key,title in [(a,'visited','景點數'),(b,'distance','總距離 (km)')]:
        fig=go.Figure(go.Bar(x=['DFS + B&B','Greedy'],y=[dfs[key],greedy[key]],marker_color=['#087F8C','#D97742'],text=[dfs[key],greedy[key]],textposition='auto'))
        fig.update_layout(title=title,height=300,margin=dict(l=15,r=15,t=45,b=15),yaxis=dict(rangemode='tozero'))
        col.plotly_chart(fig,use_container_width=True,key=key)
    st.caption('DFS 計時包含初始化與 Greedy seed；Greedy 計時僅包含 seed 函式。兩者都不含 C++ 編譯及網頁渲染。若要正式微秒級效能實驗，請多次重複測量。')
with stats_tab:
    a,b,c=st.columns(3)
    a.metric('Nodes Explored',f"{result['nodes']:,}"); b.metric('Branches Pruned',f"{result['pruned']:,}"); c.metric('Elapsed',f"{dfs['elapsed_ms']:,.3f} ms")
    st.progress(result['memo']/result['memo_cap'],text=f"Memoization：{result['memo']:,} / {result['memo_cap']:,}")
    if result['nodes']:
        st.metric('剪枝比例（含 memo 命中）',f"{result['pruned']/result['nodes']:.2%}")
    st.caption('剪枝數為原始 DFS 計數器，含狀態重複及上下界剪枝；不代表整棵理論搜尋樹的比例。')
    st.download_button('下載完整實驗 JSON',json.dumps({'config':config,'result':result},ensure_ascii=False,indent=2),file_name='experiment.json',mime='application/json')
    with st.expander('演算法與限制'):
        st.markdown('**目標：** 最大化造訪景點數，平手時最小化 cost = crowd + 3 × distance。\n\n**限制：** 每日營業時段、停留時間、旅行時間、總成本上限、景點不可重複。\n\n**方法：** Greedy seed → DFS → Branch & Bound → Memoization。\n\n**搜尋上限：** 約 5 秒，快取最多 500,000 個狀態。')
st.divider()
st.caption('專題模擬資料 · 成本為模型分數（非新台幣） · 人潮為固定分數（非即時人數） · 不包含每日返回起點的路程')
