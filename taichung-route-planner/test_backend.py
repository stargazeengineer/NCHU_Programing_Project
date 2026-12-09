from backend import Engine
from math import isclose

def check(r, e, days, budget, ids):
    data={s['id']:s for s in e.spots}
    for p in (r['dfs'],r['greedy']):
        steps=p['steps']; assert len(steps)==p['visited']
        assert len({s['id'] for s in steps})==len(steps)
        assert isclose(sum(s['cost'] for s in steps),p['cost'],abs_tol=1e-7)
        assert isclose(sum(s['distance'] for s in steps),p['distance'],abs_tol=1e-7)
        assert sum(s['crowd'] for s in steps)==p['crowd']
        assert budget<=0 or p['cost']<=budget+1e-7
        previous={}
        for s in steps:
            a=data[s['id']]; d=s['day']
            assert s['id'] in ids and 1<=d<=days
            assert previous.get(d,540)<=s['arrival']<=s['start']<s['end']<=1290
            assert s['start']>=a['open']*60 and s['end']<=a['close']*60
            assert s['end']-s['start']==a['duration']
            assert isclose(s['cost'],s['crowd']+3*s['distance'],abs_tol=1e-7)
            previous[d]=s['end']
    a,b=r['dfs'],r['greedy']
    assert a['visited']>b['visited'] or (a['visited']==b['visited'] and a['cost']<=b['cost']+1e-7)

if __name__=='__main__':
    e=Engine(); ids=[s['id'] for s in e.spots]; assert len(ids)==28
    for days,budget,chosen in [(2,0,ids),(4,0,[0,6,83,48,77,72,125,17,16,108]),(1,1,[0,6]),(1,40,[0,6,48])]:
        r=e.solve(days,9,11,budget,chosen); check(r,e,days,budget,chosen)
        if len(chosen)==28:
            assert r['greedy']['visited']==7 and isclose(r['greedy']['cost'],323.1)
        if len(chosen)==10:
            assert r['dfs']['visited']==10 and isclose(r['dfs']['cost'],659.4) and not r['timed_out']
        if budget==1: assert r['dfs']['visited']==0
        print('PASS', days,budget,len(chosen),'DFS:',r['dfs']['visited'],r['dfs']['cost'],'Greedy:',r['greedy']['visited'],r['greedy']['cost'])
