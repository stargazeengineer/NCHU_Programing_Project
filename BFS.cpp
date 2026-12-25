#include<bits/stdc++.h>
using namespace std;

const int MAXN = 100;
const double MIN_PER_KM = 4.0;
const int DAY_START = 9 * 60;
const int DAY_END = 21 * 60 + 30;
const double DIST_WEIGHT = 3.0;
const double GRID_TO_KM = 2.5;
const double SEARCH_LIMIT_MS = 0.0;
const size_t SEARCH_STATE_LIMIT = 0;
const size_t MAX_MEMO_STATES = 500000;

struct SearchBudget {
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    double timeLimitMs = SEARCH_LIMIT_MS;
    size_t stateLimit = SEARCH_STATE_LIMIT;
    size_t generated = 0;
    bool timedOut = false, stateLimitReached = false, memoryExhausted = false;
    bool stopped() const { return timedOut || stateLimitReached || memoryExhausted; }
    bool checkTime() {
        if (stopped()) return false;
        if (timeLimitMs > 0 && chrono::duration<double, milli>(
                chrono::steady_clock::now() - start).count() >= timeLimitMs) {
            timedOut = true;
            return false;
        }
        return true;
    }
    bool admit() {
        if (!checkTime()) return false;
        if (stateLimit > 0 && generated >= stateLimit) {
            stateLimitReached = true;
            return false;
        }
        ++generated;
        return true;
    }
    string status(bool heuristic = false) const {
        if (memoryExhausted) return "MEMORY EXHAUSTED";
        if (timedOut) return "TIME LIMIT";
        if (stateLimitReached) return "STATE LIMIT";
        return heuristic ? "FINISHED (heuristic)" : "COMPLETE";
    }
};

struct Spot {
    int id;
    string name;
    string cname;
    int x, y;
    int dur;
    int openH, closeH;
    int mCrowd, aCrowd, eCrowd;
};

struct PlanStep {
    int day;
    int spotIdx;
    int arrMin, startMin, depMin;
    double distKm;
    int crowd;
    double cost;
};

struct UserConfig {
    int days = 2;
    int startX = 9;
    int startY = 11;
    double maxBudget = -1.0;
    vector<int> wantIds;
};

Spot spots[MAXN];
int spotCnt = 0;
double distKmGraph[MAXN][MAXN];
bool hasExplicitEdge[MAXN][MAXN];

double calcApproxKm( int x1, int y1, int x2, int y2 ){
    return ( abs( x1 - x2 ) + abs( y1 - y2 ) ) * GRID_TO_KM;
}

void setSpotDistKm( int fromIdx, int toIdx, double km ){
    if( fromIdx < 0 || fromIdx >= spotCnt || toIdx < 0 || toIdx >= spotCnt ) return;
    if( fromIdx == toIdx ){
        distKmGraph[fromIdx][toIdx] = 0.0;
        hasExplicitEdge[fromIdx][toIdx] = true;
        return;
    }
    distKmGraph[fromIdx][toIdx] = max( 0.0, km );
    hasExplicitEdge[fromIdx][toIdx] = true;
}

void setSpotDistSymmetricKm( int idxA, int idxB, double km ){
    setSpotDistKm( idxA, idxB, km );
    setSpotDistKm( idxB, idxA, km );
}

void initDefaultSpots(){
    spotCnt = 0;
    spots[spotCnt++] = { 0, "Miyahara", "Miyahara", 9, 11, 60, 10, 21, 30, 85, 65 };
    spots[spotCnt++] = { 3, "Yizhong_Street", "Yizhong_Street", 10, 10, 120, 11, 23, 20, 75, 95 };
    spots[spotCnt++] = { 6, "Shenji_New_Village", "Shenji_New_Village", 7, 11, 90, 10, 21, 25, 85, 70 };
    spots[spotCnt++] = { 7, "NTMoFA", "NTMoFA", 7, 12, 120, 9, 18, 45, 70, 15 };
    spots[spotCnt++] = { 16, "Fengchia_Night_Market", "Fengchia_Night_Market", 6, 8, 120, 16, 25, 5, 25, 95 };
    spots[spotCnt++] = { 17, "National_Taichung_Theater", "National_Taichung_Theater", 6, 9, 120, 11, 21, 25, 65, 50 };
    spots[spotCnt++] = { 22, "Rainbow_Village", "Rainbow_Village", 5, 11, 60, 9, 17, 75, 65, 10 };
    spots[spotCnt++] = { 35, "Gaomei_Wetlands", "Gaomei_Wetlands", 1, 5, 90, 0, 24, 20, 85, 40 };
    spots[spotCnt++] = { 41, "Houfeng_Bikeway", "Houfeng_Bikeway", 9, 3, 150, 6, 19, 65, 60, 10 };
    spots[spotCnt++] = { 48, "Taichung_Park", "Taichung_Park", 9, 10, 90, 6, 22, 40, 65, 55 };
    spots[spotCnt++] = { 52, "Calligraphy_Greenway", "Calligraphy_Greenway", 8, 11, 90, 0, 24, 30, 80, 60 };
    spots[spotCnt++] = { 55, "Second_Market", "Second_Market", 9, 11, 90, 7, 20, 55, 70, 25 };
    spots[spotCnt++] = { 61, "Lihpao_Resort", "Lihpao_Resort", 8, 2, 180, 9, 21, 35, 80, 50 };
    spots[spotCnt++] = { 64, "Dajia_Jenn_Lan_Temple", "Dajia_Jenn_Lan_Temple", 3, 3, 90, 5, 22, 45, 75, 60 };
    spots[spotCnt++] = { 68, "Xinshe_Castle", "Xinshe_Castle", 14, 7, 120, 9, 17, 30, 75, 15 };
    spots[spotCnt++] = { 72, "Dongfeng_Green_Way", "Dongfeng_Green_Way", 12, 5, 120, 6, 19, 55, 65, 15 };
    spots[spotCnt++] = { 77, "Zhongshe_Flower_Market", "Zhongshe_Flower_Market", 8, 4, 90, 8, 18, 35, 70, 20 };
    spots[spotCnt++] = { 83, "Lu_Tung_Night_Market", "Lu_Tung_Night_Market", 4, 12, 120, 16, 24, 5, 20, 85 };
    spots[spotCnt++] = { 88, "Taichung_Station", "Taichung_Station", 10, 11, 45, 0, 24, 55, 70, 65 };
    spots[spotCnt++] = { 91, "Chung_Yo_Dept_Store", "Chung_Yo_Dept_Store", 9, 9, 120, 11, 22, 20, 65, 80 };
    spots[spotCnt++] = { 95, "Park_Lane_By_CMP", "Park_Lane_By_CMP", 8, 11, 90, 10, 22, 30, 80, 75 };
    spots[spotCnt++] = { 99, "Dihua_Street_Taichung", "Dihua_Street_Taichung", 5, 7, 90, 9, 21, 35, 65, 55 };
    spots[spotCnt++] = { 104, "Wufeng_Lin_Family_Mansion", "Wufeng_Lin_Family_Mansion", 11, 15, 120, 9, 17, 45, 65, 15 };
    spots[spotCnt++] = { 108, "Asia_Museum_Of_Modern_Art", "Asia_Museum_Of_Modern_Art", 11, 16, 120, 9, 17, 35, 60, 10 };
    spots[spotCnt++] = { 112, "Wuqi_Fishing_Port", "Wuqi_Fishing_Port", 2, 6, 120, 8, 21, 25, 75, 60 };
    spots[spotCnt++] = { 116, "Qingshui_Cliff_Park", "Qingshui_Cliff_Park", 3, 5, 90, 0, 24, 30, 65, 25 };
    spots[spotCnt++] = { 120, "Dacun_Orchard_Trail", "Dacun_Orchard_Trail", 13, 6, 120, 6, 18, 50, 55, 15 };
    spots[spotCnt++] = { 125, "Guguan_Hot_Spring", "Guguan_Hot_Spring", 18, 4, 180, 7, 22, 30, 55, 45 };
    spots[spotCnt++] = { 130, "National_Chung_Hsing_University", "National_Chung_Hsing_University", 9, 12, 90, 8, 21, 20, 45, 25 }; // optional simulated extension
}

void initSpotDistGraph(){
    for( int i = 0; i < spotCnt; i++ ){
        for( int j = 0; j < spotCnt; j++ ){
            hasExplicitEdge[i][j] = false;
            if( i == j ){
                distKmGraph[i][j] = 0.0;
            } else {
                distKmGraph[i][j] = calcApproxKm( spots[i].x, spots[i].y, spots[j].x, spots[j].y );
            }
        }
    }

    setSpotDistKm( 0, 1, 1.4 );  setSpotDistKm( 1, 0, 1.5 );
    setSpotDistKm( 0, 2, 2.5 );  setSpotDistKm( 2, 0, 2.6 );
    setSpotDistKm( 2, 3, 1.2 );  setSpotDistKm( 3, 2, 1.2 );
    setSpotDistKm( 4, 5, 2.0 );  setSpotDistKm( 5, 4, 2.2 );
    setSpotDistKm( 0, 9, 1.1 );  setSpotDistKm( 9, 0, 1.2 );
    setSpotDistKm( 0, 11, 0.8 ); setSpotDistKm( 11, 0, 0.9 );
    setSpotDistKm( 2, 10, 1.3 ); setSpotDistKm( 10, 2, 1.4 );
    setSpotDistKm( 8, 12, 3.5 ); setSpotDistKm( 12, 8, 3.8 );
    setSpotDistKm( 8, 15, 7.2 ); setSpotDistKm( 15, 8, 7.5 );
    setSpotDistKm( 0, 18, 0.7 ); setSpotDistKm( 18, 0, 0.8 );
    setSpotDistKm( 1, 19, 1.2 ); setSpotDistKm( 19, 1, 1.3 );
    setSpotDistKm( 2, 20, 1.0 ); setSpotDistKm( 20, 2, 1.1 );
    setSpotDistKm( 4, 21, 2.4 ); setSpotDistKm( 21, 4, 2.6 );
    setSpotDistKm( 22, 23, 2.2 ); setSpotDistKm( 23, 22, 2.3 );
    setSpotDistKm( 7, 24, 18.5 ); setSpotDistKm( 24, 7, 19.4 );
    setSpotDistKm( 24, 25, 6.5 ); setSpotDistKm( 25, 24, 7.0 );

    setSpotDistKm( 1, 4, 6.8 );  setSpotDistKm( 4, 1, 7.6 );
    setSpotDistKm( 5, 6, 7.5 );  setSpotDistKm( 6, 5, 8.4 );
    setSpotDistKm( 2, 6, 6.2 );  setSpotDistKm( 6, 2, 6.5 );
    setSpotDistKm( 4, 7, 21.0 ); setSpotDistKm( 7, 4, 22.5 );
    setSpotDistKm( 0, 8, 26.5 ); setSpotDistKm( 8, 0, 27.8 );
    setSpotDistKm( 7, 8, 24.0 ); setSpotDistKm( 8, 7, 25.2 );
    setSpotDistKm( 1, 14, 18.5 ); setSpotDistKm( 14, 1, 19.8 );
    setSpotDistKm( 14, 15, 9.5 ); setSpotDistKm( 15, 14, 10.2 );
    setSpotDistKm( 8, 16, 5.4 ); setSpotDistKm( 16, 8, 5.9 );
    setSpotDistKm( 7, 13, 14.5 ); setSpotDistKm( 13, 7, 15.2 );
    setSpotDistKm( 3, 17, 11.0 ); setSpotDistKm( 17, 3, 12.1 );
    setSpotDistKm( 18, 22, 13.5 ); setSpotDistKm( 22, 18, 14.4 );
    setSpotDistKm( 14, 26, 6.8 ); setSpotDistKm( 26, 14, 7.3 );
    setSpotDistKm( 15, 27, 29.0 ); setSpotDistKm( 27, 15, 31.2 );

    for( int i = 0; i < spotCnt; i++ ){
        for( int j = 0; j < spotCnt; j++ ){
            if( i != j && !hasExplicitEdge[i][j] ){
                distKmGraph[i][j] = calcApproxKm( spots[i].x, spots[i].y, spots[j].x, spots[j].y );
            }
        }
    }
}

int findSpotIdxById( int id ){
    for( int i = 0; i < spotCnt; i++ ){
        if( spots[i].id == id ) return i;
    }
    return -1;
}

int findSpotIdxByPos( int x, int y ){
    for( int i = 0; i < spotCnt; i++ ){
        if( spots[i].x == x && spots[i].y == y ) return i;
    }
    return -1;
}

double calcDist( int x1, int y1, int x2, int y2 ){
    if( x1 == x2 && y1 == y2 ) return 0.0;

    int fromIdx = findSpotIdxByPos( x1, y1 );
    int toIdx = findSpotIdxByPos( x2, y2 );
    if( fromIdx != -1 && toIdx != -1 ){
        return distKmGraph[fromIdx][toIdx];
    }

    if( toIdx != -1 ){
        double best = calcApproxKm( x1, y1, x2, y2 );
        for( int i = 0; i < spotCnt; i++ ){
            if( spots[i].x == x1 && spots[i].y == y1 ){
                best = min( best, distKmGraph[i][toIdx] );
            }
        }
        return best;
    }

    return calcApproxKm( x1, y1, x2, y2 );
}

int getCrowd( const Spot& s, int mins ){
    int hr = ( mins / 60 ) % 24;
    if( hr >= 6 && hr < 12 ) return s.mCrowd;
    if( hr >= 12 && hr < 18 ) return s.aCrowd;
    return s.eCrowd;
}

string fmtTime( int mins ){
    int hr = ( mins / 60 ) % 24;
    int mm = mins % 60;
    string hStr = ( hr < 10 ? "0" : "" ) + to_string( hr );
    string mStr = ( mm < 10 ? "0" : "" ) + to_string( mm );
    return hStr + ":" + mStr;
}

bool tryVisit( int cx, int cy, int cMin, int idx, int& arr, int& st, int& dep, double& distKm, int& crowd, double& cost ){
    const Spot& s = spots[idx];
    distKm = calcDist( cx, cy, s.x, s.y );
    arr = cMin + static_cast<int>( round( distKm * MIN_PER_KM ) );

    int openMin = s.openH * 60;
    int closeMin = s.closeH * 60;
    if( arr >= closeMin ) return false;

    st = max( arr, openMin );
    dep = st + s.dur;
    if( dep > closeMin || dep > DAY_END ) return false;

    crowd = getCrowd( s, st );
    cost = crowd + distKm * DIST_WEIGHT;
    return true;
}

using BfsMask = bitset<MAXN>;
struct DayKey {
    BfsMask used;
    int last, time;
    bool operator==(const DayKey& b) const {return used==b.used && last==b.last && time==b.time;}
};
struct DayKeyHash {
    size_t operator()(const DayKey& k) const {
        size_t h=hash<BfsMask>{}(k.used);
        for(int v:{k.last,k.time}) h ^= hash<int>{}(v)+size_t(0x9e3779b9)+(h<<6)+(h>>2);
        return h;
    }
};
struct DailyRoute {
    double cost=0;
    int count=0;
    array<uint8_t,MAXN> order{};
};
struct BFSSolver {
    UserConfig cfg;
    vector<int> candIdx;
    vector<PlanStep> bestPlan;
    double bestCost=0;
    size_t peakQueue=0, storedStates=0;
    long long nodesExplored=0,nodesPruned=0,candidatesChecked=0,candidatesRejected=0;
    SearchBudget& budget;
    string solutionSource="No feasible visits yet";
    bool exactComplete=false;
    bool useBounds=true;
    function<void(const BFSSolver&)> onProgress;
    chrono::steady_clock::time_point lastPublish{};
    unordered_map<BfsMask,DailyRoute> daily;
    struct RouteRef { BfsMask mask; const DailyRoute* route; };
    vector<RouteRef> routes;
    vector<int> minMinutes, timeOrder, costOrder;
    vector<double> minCosts;
    vector<array<double,MAXN>> travel = vector<array<double,MAXN>>(MAXN+1);
    vector<array<int,MAXN>> travelMin = vector<array<int,MAXN>>(MAXN+1);
    static constexpr int START=MAXN;

    BFSSolver(const UserConfig& c,SearchBudget& b,bool bounds=true):cfg(c),budget(b),useBounds(bounds){
        BfsMask seen;
        for(int id:c.wantIds){int i=findSpotIdxById(id);if(i>=0&&!seen.test(i)){seen.set(i);candIdx.push_back(i);}}
        const int n=(int)candIdx.size();
        minMinutes.resize(n);minCosts.resize(n);timeOrder.resize(n);costOrder.resize(n);
        iota(timeOrder.begin(),timeOrder.end(),0);iota(costOrder.begin(),costOrder.end(),0);
        for(int k=0;k<n;k++){
            const auto& s=spots[candIdx[k]];
            double lo=calcDist(c.startX,c.startY,s.x,s.y);
            for(int j=0;j<=n;j++){
                int from=j==n?START:j;
                int x=j==n?c.startX:spots[candIdx[j]].x;
                int y=j==n?c.startY:spots[candIdx[j]].y;
                double km=calcDist(x,y,s.x,s.y);
                travel[from][k]=km;travelMin[from][k]=(int)round(km*MIN_PER_KM);
                if(j!=k)lo=min(lo,km);
            }
            minMinutes[k]=s.dur+(int)round(lo*MIN_PER_KM);
            minCosts[k]=min({s.mCrowd,s.aCrowd,s.eCrowd})+DIST_WEIGHT*lo;
        }
        sort(timeOrder.begin(),timeOrder.end(),[&](int a,int b){return minMinutes[a]<minMinutes[b];});
        sort(costOrder.begin(),costOrder.end(),[&](int a,int b){return minCosts[a]<minCosts[b];});
        bestPlan.reserve(n);
    }
    void publish(bool force=false){
        if(!onProgress)return;
        auto now=chrono::steady_clock::now();
        if(force||now-lastPublish>=chrono::milliseconds(500)){lastPublish=now;onProgress(*this);}
    }
    bool visit(int from,int time,int k,int day,PlanStep& step)const{
        int idx=candIdx[k];const auto&s=spots[idx];
        int arr=time+travelMin[from][k],st=max(arr,s.openH*60),dep=st+s.dur;
        if(dep>s.closeH*60||dep>DAY_END||arr>=s.closeH*60)return false;
        int crowd=getCrowd(s,st);double km=travel[from][k];
        step={day,idx,arr,st,dep,km,crowd,crowd+DIST_WEIGHT*km};return true;
    }
    bool better(size_t count,double cost)const{
        return count>bestPlan.size()||(count==bestPlan.size()&&cost<bestCost-1e-9);
    }
    template<class It> void consider(It begin,It end,const string& source){
        size_t count=0;double cost=0;for(auto i=begin;i!=end;++i){count+=(*i)->count;cost+=(*i)->cost;}
        if(!better(count,cost))return;
        vector<PlanStep> p;p.reserve(count);int day=0;
        BfsMask used;
        for(auto i=begin;i!=end;++i){++day;int from=START,t=DAY_START;const auto&r=**i;
            for(int j=0;j<r.count;j++){int k=r.order[j];PlanStep step;
                if(used.test(k)||!visit(from,t,k,day,step))throw logic_error("BFS route reconstruction failed");
                used.set(k);p.push_back(step);from=k;t=step.depMin;
            }
        }
        double actual=0;for(auto&s:p)actual+=s.cost;
        if(abs(actual-cost)>1e-7||(cfg.maxBudget>0&&actual>cfg.maxBudget+1e-9)||day>cfg.days)throw logic_error("BFS totals invalid");
        bestPlan=move(p);bestCost=actual;solutionSource=source;
    }
    void remember(const BfsMask& mask,const DailyRoute& r){
        auto it=daily.find(mask);
        if(it==daily.end())daily.emplace(mask,r);
        else if(r.cost<it->second.cost-1e-9)it->second=r;
        if(better(r.count,r.cost)){
            const DailyRoute* one[]={&r};consider(begin(one),end(one),"BFS single-day search");
        }
    }
    void enumerateDays(){
        using Layer=unordered_map<DayKey,DailyRoute,DayKeyHash>;
        Layer current,next;
        if(!budget.admit())return;
        current.emplace(DayKey{BfsMask{},START,DAY_START},DailyRoute{});
        while(!current.empty()&&!budget.stopped()){
            peakQueue=max(peakQueue,current.size());
            for(const auto& kv:current){
                if(!budget.checkTime())return;
                const auto& key=kv.first;const auto& path=kv.second;++nodesExplored;
                for(int k=0;k<(int)candIdx.size();k++){
                    if(key.used.test(k))continue;
                    ++candidatesChecked;PlanStep s;
                    if(!visit(key.last,key.time,k,1,s)||(cfg.maxBudget>0&&path.cost+s.cost>cfg.maxBudget+1e-9)){++candidatesRejected;continue;}
                    if(!budget.admit())return;
                    DayKey nk{key.used,k,s.depMin};nk.used.set(k);
                    DailyRoute child=path;child.order[child.count++]=(uint8_t)k;child.cost+=s.cost;
                    remember(nk.used,child);
                    auto it=next.find(nk);
                    if(it==next.end())next.emplace(nk,child);
                    else{++nodesPruned;if(child.cost<it->second.cost-1e-9)it->second=child;}
                    peakQueue=max(peakQueue,current.size()+next.size());
                    storedStates=max(storedStates,current.size()+next.size()+daily.size());
                }
            }
            storedStates=max(storedStates,current.size()+next.size()+daily.size());
            current.swap(next);next.clear();
        }
    }
    void prepareRoutes(){
        routes.reserve(daily.size());for(const auto& kv:daily)routes.push_back({kv.first,&kv.second});
        sort(routes.begin(),routes.end(),[](const RouteRef&a,const RouteRef&b){
            if(a.route->count!=b.route->count)return a.route->count>b.route->count;
            if(a.route->cost!=b.route->cost)return a.route->cost<b.route->cost;
            return lexicographical_compare(a.route->order.begin(),a.route->order.begin()+a.route->count,b.route->order.begin(),b.route->order.begin()+b.route->count);
        });
        BfsMask used;double cost=0;vector<const DailyRoute*> p;p.reserve(cfg.days);
        for(int day=0;day<cfg.days;day++){
            auto it=find_if(routes.begin(),routes.end(),[&](const RouteRef&r){return (r.mask&used).none()&&(cfg.maxBudget<=0||cost+r.route->cost<=cfg.maxBudget+1e-9);});
            if(it==routes.end())break;
            used|=it->mask;cost+=it->route->cost;p.push_back(it->route);
        }
        consider(p.begin(),p.end(),"BFS daily routes + heuristic combination");
    }
    int upper(const BfsMask& used,int days,double cost)const{
        long long mins=1LL*days*(DAY_END-DAY_START);int n=0;
        for(int k:timeOrder)if(!used.test(k)){if(minMinutes[k]>mins)break;mins-=minMinutes[k];++n;}
        if(cfg.maxBudget<=0)return n;
        double rem=cfg.maxBudget-cost;int m=0;
        for(int k:costOrder)if(!used.test(k)){if(minCosts[k]>rem+1e-9)break;rem-=minCosts[k];++m;}
        return min(n,m);
    }
    double lower(const BfsMask& used,int needed)const{
        double x=0;for(int k:costOrder)if(needed>0&&!used.test(k)){x+=minCosts[k];--needed;}
        return needed>0?1e100:x;
    }
    struct Multi {
        double cost=0;
        vector<const DailyRoute*> path;
    };
    void combineDays(){
        unordered_map<BfsMask,Multi> current,next;
        if(!budget.admit())return;
        current.emplace(BfsMask{},Multi{});
        for(int day=0;day<cfg.days&&!current.empty()&&!budget.stopped();day++){
            for(const auto& kv:current){
                if(!budget.checkTime())return;
                ++nodesExplored;const auto& used=kv.first;const auto& parent=kv.second;
                int cnt=(int)used.count(),maxCnt=useBounds?cnt+upper(used,cfg.days-day,parent.cost):cnt;
                if(useBounds&&(maxCnt<(int)bestPlan.size()||(maxCnt==(int)bestPlan.size()&&parent.cost+lower(used,maxCnt-cnt)>=bestCost-1e-9))){++nodesPruned;continue;}
                for(const auto& r:routes){
                    if(!budget.checkTime())return;
                    if(useBounds&&cnt+r.route->count+(cfg.days-day-1)*routes.front().route->count<(int)bestPlan.size())break;
                    ++candidatesChecked;
                    if((used&r.mask).any()||(cfg.maxBudget>0&&parent.cost+r.route->cost>cfg.maxBudget+1e-9)){++candidatesRejected;continue;}
                    if(!budget.admit())return;
                    BfsMask mask=used|r.mask;double cost=parent.cost+r.route->cost;
                    int count=(int)mask.count();
                    int maxChild=useBounds?count+upper(mask,cfg.days-day-1,cost):count;
                    bool improves=better(count,cost);
                    if(useBounds&&!improves&&(maxChild<(int)bestPlan.size()||(maxChild==(int)bestPlan.size()&&cost+lower(mask,maxChild-count)>=bestCost-1e-9))){++nodesPruned;continue;}
                    Multi child=parent;child.cost=cost;child.path.push_back(r.route);
                    if(improves){consider(child.path.begin(),child.path.end(),"BFS multi-day search");publish();}
                    if(day+1==cfg.days||count==(int)candIdx.size())continue;
                    auto it=next.find(mask);
                    if(it==next.end())next.emplace(mask,move(child));
                    else{++nodesPruned;if(cost<it->second.cost-1e-9)it->second=move(child);}
                    peakQueue=max(peakQueue,current.size()+next.size());
                    storedStates=max(storedStates,current.size()+next.size()+daily.size());
                }
            }
            storedStates=max(storedStates,current.size()+next.size()+daily.size());current.swap(next);next.clear();
        }
    }
    void solve(){
        try{enumerateDays();}catch(const bad_alloc&){budget.memoryExhausted=true;}
        try{
            prepareRoutes();
            if(!budget.stopped()&&cfg.days>1&&!routes.empty())publish(true);
            if(!budget.stopped()&&cfg.days>1&&!routes.empty())combineDays();
        }catch(const bad_alloc&){budget.memoryExhausted=true;}
        storedStates=max(storedStates,daily.size());
        exactComplete=!budget.stopped();
        if(exactComplete)solutionSource="BFS exact search (daily decomposition)";
    }
};

void printAvailableSpots() {
    cout << "=== Available Spots ===\n";
    for (int i=0;i<spotCnt;++i) {
        const auto& s=spots[i];
        cout << "ID: " << setw(3) << s.id << " | Name: " << s.cname
             << " | Pos: (" << s.x << "," << s.y << ")"
             << " | Dur: " << s.dur << "m | Open: " << s.openH << "-" << s.closeH << '\n';
    }
    cout << '\n';
}

UserConfig configureFromUser() {
    UserConfig cfg;
    for(int i=0;i<spotCnt;++i) if(spots[i].id!=130) cfg.wantIds.push_back(spots[i].id);
    printAvailableSpots();
    cout << "Use default settings? (1 = custom, 0 = default): ";
    int mode;
    if(!(cin>>mode) || (mode!=0 && mode!=1)) throw invalid_argument("Enter 0 or 1.");
    if(mode==0) {
        cout << "Using default configuration (days=2, start=(9,11), original 28 spots, no budget cap).\n";
        return cfg;
    }
    cout << "Enter number of days: ";
    if(!(cin>>cfg.days) || cfg.days<1) throw invalid_argument("Days must be positive.");
    cout << "Enter start coordinates X Y (or -1 -1 for default 9 11): ";
    int x,y;
    if(!(cin>>x>>y)) throw invalid_argument("Invalid coordinates.");
    if(x>=0 && y>=0) { cfg.startX=x; cfg.startY=y; }
    else if(x!=-1 || y!=-1) throw invalid_argument("Invalid coordinates.");
    cout << "Enter max total cost budget (<= 0 for unlimited): ";
    if(!(cin>>cfg.maxBudget) || !isfinite(cfg.maxBudget)) throw invalid_argument("Invalid budget.");
    cout << "How many spots do you want to visit? (0 = original 28 spots): ";
    int count;
    if(!(cin>>count) || count<0 || count>spotCnt) throw invalid_argument("Invalid spot count.");
    if(count>0) {
        cfg.wantIds.clear(); set<int> seen;
        cout << "Enter " << count << " spot IDs separated by space (130 = NCHU): ";
        for(int i=0;i<count;++i) {
            int id;
            if(!(cin>>id) || findSpotIdxById(id)<0) throw invalid_argument("Unknown spot ID.");
            if(seen.insert(id).second) cfg.wantIds.push_back(id);
            else cout << "Duplicate ID " << id << " ignored.\n";
        }
    }
    return cfg;
}

void runBFS(const UserConfig& cfg) {
    int mode;
    cout << "BFS mode (1 = Memo + Branch and Bound, 0 = Memo only): ";
    if(!(cin>>mode) || (mode!=0 && mode!=1)) throw invalid_argument("Enter 0 or 1.");
    double seconds;
    cout << "Optional time limit in seconds (0 = unlimited): ";
    if(!(cin>>seconds) || !isfinite(seconds) || seconds<0 || !isfinite(seconds*1000.0))
        throw invalid_argument("Invalid time limit.");
    if(cfg.wantIds.size()>12 && seconds==0)
        cout << "Warning: unlimited BFS may take a very long time or exhaust memory.\n";
    cout << "Searching...\n" << flush;
    SearchBudget budget;
    budget.timeLimitMs=seconds*1000.0;
    budget.stateLimit=0;
    BFSSolver solver(cfg,budget,mode==1);
    solver.onProgress=[](const BFSSolver& s){
        cerr << "[Progress] Best visited: " << s.bestPlan.size()
             << " | Cost: " << fixed << setprecision(1) << s.bestCost
             << " | Generated: " << s.budget.generated << '\n';
    };
    solver.solve();
    double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-budget.start).count();
    double dist=0;int crowd=0;
    cout << "\n=== BFS Itinerary Result ===\n";
    for(const auto& p:solver.bestPlan) {
        const auto& s=spots[p.spotIdx];
        dist+=p.distKm;crowd+=p.crowd;
        cout << "Day " << p.day << " | " << fmtTime(p.startMin) << "-" << fmtTime(p.depMin)
             << " | " << s.cname << " (ID:" << s.id << ", dist:" << fixed << setprecision(1)
             << p.distKm << "km, crowd:" << p.crowd << ", cost:" << p.cost << ")\n";
    }
    cout << "----------------------------\n";
    cout << "Spots Visited: " << solver.bestPlan.size() << " / " << solver.candIdx.size()
         << " | Total Cost: " << fixed << setprecision(1) << solver.bestCost;
    if(cfg.maxBudget>0) cout << " / Budget: " << cfg.maxBudget;
    cout << " | Total Dist: " << dist << "km | Total Crowd: " << crowd << '\n';
    cout << "Nodes Explored: " << solver.nodesExplored
         << " | Branches Pruned: " << solver.nodesPruned
         << " | Elapsed: " << setprecision(3) << ms << " ms\n";
    cout << "Candidates Checked: " << solver.candidatesChecked
         << " | Candidates Rejected: " << solver.candidatesRejected << '\n';
    cout << "States Generated: " << budget.generated
         << " | Peak Retained Frontier: " << solver.peakQueue
         << " | Peak Stored States (estimate): " << solver.storedStates << '\n';
    cout << "Mode: " << (mode==1?"BFS + Memo + B&B (daily)":"BFS + Memo (daily, no B&B)") << '\n';
    cout << "Search Status: " << budget.status() << '\n';
    cout << "Solution Source: " << solver.solutionSource << '\n';
    cout << "Optimality Proven: " << (solver.exactComplete?"Yes":"No") << '\n';
    cout << "Note: Branches Pruned includes duplicate-state elimination.\n";
}

int main() {
    try {
        initDefaultSpots();initSpotDistGraph();
        UserConfig cfg=configureFromUser();runBFS(cfg);
    } catch(const bad_alloc&) {
        cerr << "Memory allocation failed before a result could be returned.\n";return 1;
    } catch(const exception& e) {
        cerr << "Error: " << e.what() << '\n';return 1;
    }
    return 0;
}
