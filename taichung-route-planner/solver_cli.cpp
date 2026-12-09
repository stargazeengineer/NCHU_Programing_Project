// Web adapter: preserves the original C++ solver and console entry point.
#define main original_console_main
#include "dfs_branch_and_bound_fixed.cpp"
#undef main

void emitPlan(const vector<PlanStep>& plan, double cost, double ms) {
    double dist=0; int crowd=0;
    for (const auto& p : plan) { dist+=p.distKm; crowd+=p.crowd; }
    cout << "{\"visited\":" << plan.size() << ",\"cost\":" << cost
         << ",\"distance\":" << dist << ",\"crowd\":" << crowd
         << ",\"elapsed_ms\":" << ms << ",\"steps\":[";
    bool first=true;
    for (const auto& p : plan) {
        if (!first) cout << ','; first=false;
        const auto& s=spots[p.spotIdx];
        cout << "{\"day\":" << p.day << ",\"id\":" << s.id
             << ",\"arrival\":" << p.arrMin << ",\"start\":" << p.startMin
             << ",\"end\":" << p.depMin << ",\"distance\":" << p.distKm
             << ",\"crowd\":" << p.crowd << ",\"cost\":" << p.cost << '}';
    }
    cout << "]}";
}
int main(int argc,char** argv) {
    initDefaultSpots(); initSpotDistGraph();
    cout << setprecision(15);
    if (argc==2 && string(argv[1])=="--spots") {
        cout << '[';
        for (int i=0;i<spotCnt;i++) {
            if(i) cout << ',';
            const auto& s=spots[i];
            cout << "{\"id\":" << s.id << ",\"name\":" << quoted(s.name)
                 << ",\"x\":" << s.x << ",\"y\":" << s.y << ",\"duration\":" << s.dur
                 << ",\"open\":" << s.openH << ",\"close\":" << s.closeH
                 << ",\"morning\":" << s.mCrowd << ",\"afternoon\":" << s.aCrowd
                 << ",\"evening\":" << s.eCrowd << '}';
        }
        cout << "]\n"; return 0;
    }
    UserConfig cfg; int n;
    if (!(cin >> cfg.days >> cfg.startX >> cfg.startY >> cfg.maxBudget >> n)
        || cfg.days<1 || cfg.days>7 || cfg.startX<0 || cfg.startX>30
        || cfg.startY<0 || cfg.startY>30 || !isfinite(cfg.maxBudget)
        || n<1 || n>spotCnt) { cerr << "Invalid configuration\n"; return 2; }
    set<int> seen;
    for(int i=0,id;i<n;i++) {
        if (!(cin>>id) || findSpotIdxById(id)<0 || !seen.insert(id).second) {
            cerr << "Invalid or duplicate spot ID\n"; return 2;
        }
        cfg.wantIds.push_back(id);
    }
    auto t0=chrono::steady_clock::now();
    BnBSolver solver(cfg); solver.searchStart=t0;
    auto g0=chrono::steady_clock::now(); solver.seedWithGreedy();
    auto g1=chrono::steady_clock::now();
    vector<PlanStep> greedy=solver.bestPlan; double greedyCost=solver.bestCost;
    solver.dfs(1,cfg.startX,cfg.startY,DAY_START,0.0);
    auto t1=chrono::steady_clock::now();
    double ms=chrono::duration<double,milli>(t1-t0).count();
    double gms=chrono::duration<double,milli>(g1-g0).count();
    cout << "{\"requested\":" << n << ",\"timed_out\":" << (solver.timedOut?"true":"false")
         << ",\"nodes\":" << solver.nodesExplored << ",\"pruned\":" << solver.nodesPruned
         << ",\"memo\":" << solver.memo.size() << ",\"memo_cap\":" << MAX_MEMO_STATES
         << ",\"limit_ms\":" << SEARCH_LIMIT_MS << ",\"dfs\":";
    emitPlan(solver.bestPlan,solver.bestCost,ms);
    cout << ",\"greedy\":"; emitPlan(greedy,greedyCost,gms); cout << "}\n";
}
