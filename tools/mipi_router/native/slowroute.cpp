// Negotiated-congestion grid router for the slow nets (PathFinder style).
// Nets may overlap at first; contested cells get dearer each round until every net has its own copper.
// Input/output are plain text written and read by mipi_router.slow.
//   g++ -O2 -std=c++17 -pthread -o slowroute slowroute.cpp && ./slowroute in.txt out.txt [rounds] [seconds] [greed] [threads] [previous out.txt] [pressure]
// With a previous result only its contested or illegal nets are routed again.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <queue>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>
using namespace std;
typedef vector<pair<double, double>> Poly;
struct Shape { int layer, net; double margin[3]; double cost; Poly p; double x0, y0, x1, y1; };  // layer 0..2, -1 all
struct Net { string name; int cls; double hw; bool plane; int own; vector<vector<int>> comps; vector<int> sink; };  // plane: every pad only needs a via (or a piece that has one)
static double G, X0, Y0, CLR, VR;
static int NX, NY, NC;
static const int L = 3;
static inline int id(int l, int i, int j) { return (l * NY + j) * NX + i; }

// static ownership: -1 free, -2 blocked, k only net k
static void own(vector<int>& m, int c, int net) { if (m[c] == -1) m[c] = net; else if (m[c] != net) m[c] = -2; }

int main(int argc, char** argv) {
    ifstream in(argv[1]);
    int rounds = argc > 3 ? atoi(argv[3]) : 60; double limit = argc > 4 ? atof(argv[4]) : 240;
    double w, h; int nn, ns;
    in >> G >> X0 >> Y0 >> w >> h >> CLR >> VR >> nn;
    NX = int(w / G) + 1; NY = int(h / G) + 1; NC = NX * NY * L;
    vector<Net> nets(nn);
    for (auto& n : nets) in >> n.name >> n.cls >> n.hw, n.plane = n.name == "GND";
    for (int n = 0; n < nn; n++) nets[n].own = n;
    in >> ns;
    vector<int> stat[2], sv(NX * NY, -1);          // track ownership per width class, via ownership
    stat[0].assign(NC, -1); stat[1].assign(NC, -1);
    vector<int> pour(NC, -1);  // net whose pour covers a cell: free for that net, dear for the others
    vector<float> base(NC, 1.f), hist(NC, 0.f), vhist(NX * NY, 0.f);
    double hw[2] = {0, 0};
    for (auto& n : nets) hw[n.cls] = max(hw[n.cls], n.hw);
    for (int s = 0; s < ns; s++) {
        // kind: C copper (layer net clr viaclr isPad), P pour (layer net cost), K keepout tracks (layer), V keepout vias
        string k; int layer, net, np; double c1, c2; in >> k >> layer >> net >> c1 >> c2 >> np;
        Poly p(np); double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
        for (auto& q : p) { in >> q.first >> q.second; x0 = min(x0, q.first); x1 = max(x1, q.first); y0 = min(y0, q.second); y1 = max(y1, q.second); }
        double reach = 0.7;
        int i0 = max(0, int((x0 - reach - X0) / G)), i1 = min(NX - 1, int((x1 + reach - X0) / G) + 1);
        int j0 = max(0, int((y0 - reach - Y0) / G)), j1 = min(NY - 1, int((y1 + reach - Y0) / G) + 1);
        vector<int> inside;
        // long outlines: distance only matters near an edge, so work it out per row against nearby edges
        for (int j = j0; j <= j1; j++) {
          double y = Y0 + j * G; vector<array<double, 4>> near; vector<double> cross;
          for (size_t a = 0, b = p.size() - 1; a < p.size(); b = a++) {
              double xa = p[a].first, ya = p[a].second, xb = p[b].first, yb = p[b].second;
              if (max(ya, yb) > y - reach && min(ya, yb) < y + reach) near.push_back({xa, ya, xb, yb});
              if ((ya > y) != (yb > y)) cross.push_back((xb - xa) * (y - ya) / (yb - ya) + xa);
          }
          for (int i = i0; i <= i1; i++) {
            double x = X0 + i * G, d = 1e9; bool in = false; for (double q : cross) in ^= x < q;
            if (in) d = 0; else for (auto& e : near) {
                double dx = e[2] - e[0], dy = e[3] - e[1], q = dx * dx + dy * dy, u = q == 0 ? 0 : max(0.0, min(1.0, ((x - e[0]) * dx + (y - e[1]) * dy) / q));
                d = min(d, hypot(x - e[0] - u * dx, y - e[1] - u * dy));
            }
            for (int l = 0; l < L; l++) {
                if (layer != -1 && l != layer) continue;
                int c = id(l, i, j);
                if (k == "C") for (int q = 0; q < 2; q++) if (d < hw[q] + c1 - 1e-6) own(stat[q], c, net);
                if (k == "K") for (int q = 0; q < 2; q++) if (d < hw[q] + c1) stat[q][c] = -2;
                if (k == "P" && d <= 0) { base[c] = max(base[c], float(c1)); if (net >= 0) pour[c] = net; }
                if ((k == "C" || k == "P") && net >= 0 && d <= 0 && c2 >= 0) inside.push_back(c);
            }
            int v = j * NX + i;
            if (k == "C") { if (d < VR + fabs(c2) - 1e-6) { if (c1 > 0 && layer != -3) own(sv, v, net); } if (c2 < 0 && d < VR - c2 - 1e-6) sv[v] = -2; }
            if (k == "D" && d < VR + c1) sv[v] = -2;  // dam: no via near any pad, own net included
            if (k == "V" && d < VR) sv[v] = -2;
          }
        }
        if (!inside.empty() && net >= 0) { nets[net].comps.push_back(inside); if (nets[net].plane && layer == -1) nets[net].sink.insert(nets[net].sink.end(), inside.begin(), inside.end()); }
    }
    // merge components that share cells (pad on its pour, via through layers)
    for (auto& n : nets) {
        vector<int> tag(NC, -1); auto& C = n.comps; vector<int> f(C.size()); for (size_t a = 0; a < f.size(); a++) f[a] = a;
        auto find = [&](int a) { while (f[a] != a) a = f[a] = f[f[a]]; return a; };
        for (size_t a = 0; a < C.size(); a++) for (int c : C[a]) { if (tag[c] == -1) tag[c] = a; else f[find(a)] = find(tag[c]); }
        vector<vector<int>> R(C.size()), out; for (size_t a = 0; a < C.size(); a++) { auto& r = R[find(a)]; r.insert(r.end(), C[a].begin(), C[a].end()); }
        for (auto& r : R) if (!r.empty()) out.push_back(r);
        C = out;
        if (n.plane) { vector<char> has(NC, 0); for (int c : n.sink) has[c] = 1; C.clear(); for (auto& r : out) { bool hit = false; for (int c : r) hit |= has[c]; if (!hit) C.push_back(r); else n.sink.insert(n.sink.end(), r.begin(), r.end()); } cerr << n.name << ": " << C.size() << " pieces need a via\n"; }
    }
    for (int n = 0, end = nn; n < end; n++) if (nets[n].plane) {  // each ground piece is its own job, so one conflict does not rip up the rest
        vector<vector<int>> pieces; pieces.swap(nets[n].comps);
        for (size_t a = 0; a < pieces.size(); a++) {
            if (!a) { nets[n].comps.push_back(pieces[a]); continue; }
            Net q = nets[n]; q.comps.assign(1, pieces[a]); nets.push_back(q); nn++;
        }
    }
    vector<uint16_t> occ[2], occv(NX * NY, 0); occ[0].assign(NC, 0); occ[1].assign(NC, 0);
    struct Route { vector<vector<int>> paths; vector<int> s0, s1, v; bool ok = true; };
    vector<Route> R(nn);
    auto disc = [&](double r) { vector<pair<int, int>> o; int m = int(r / G) + 1; for (int a = -m; a <= m; a++) for (int b = -m; b <= m; b++) if (hypot(a, b) * G < r - 1e-6) o.push_back({a, b}); return o; };
    vector<pair<int, int>> tt[2][2], tv[2], vt[2], vv = disc(2 * VR + CLR);
    for (int a = 0; a < 2; a++) { for (int b = 0; b < 2; b++) tt[a][b] = disc(hw[a] + hw[b] + CLR); tv[a] = disc(hw[a] + VR + CLR); vt[a] = tv[a]; }
    vector<int> mark(NC, 0); int stamp = 0;
    auto cells = [&](const vector<pair<int, int>>& centres, const vector<pair<int, int>>& d, bool flat, vector<int>& out) {
        stamp++;
        for (auto& q : centres) { int l = q.first, i = q.second % NX, j = q.second / NX; for (auto& o : d) { int a = i + o.first, b = j + o.second; if (a < 0 || b < 0 || a >= NX || b >= NY) continue; int c = flat ? b * NX + a : id(l, a, b); if (mark[c] != stamp) { mark[c] = stamp; out.push_back(c); } } }
    };
    auto commit = [&](int n, int sign) {
        auto& r = R[n];
        if (sign > 0) {
            r.s0.clear(); r.s1.clear(); r.v.clear();
            vector<pair<int, int>> tk, vs;
            for (auto& p : r.paths) for (size_t a = 0; a < p.size(); a++) { int l = p[a] / (NX * NY), c = p[a] % (NX * NY); tk.push_back({l, c}); if (a && p[a - 1] / (NX * NY) != l) for (int z = 0; z < L; z++) vs.push_back({z, c}); }
            int k = nets[n].cls; vector<int> a0, b0;
            cells(tk, tt[k][0], false, a0); cells(vs, vt[0], false, b0); { stamp++; for (auto* q : {&a0, &b0}) for (int c : *q) if (mark[c] != stamp) { mark[c] = stamp; r.s0.push_back(c); } }
            a0.clear(); b0.clear();
            cells(tk, tt[k][1], false, a0); cells(vs, vt[1], false, b0); { stamp++; for (auto* q : {&a0, &b0}) for (int c : *q) if (mark[c] != stamp) { mark[c] = stamp; r.s1.push_back(c); } }
            a0.clear(); b0.clear();
            cells(tk, tv[k], true, a0); cells(vs, vv, true, b0); { stamp++; for (auto* q : {&a0, &b0}) for (int c : *q) if (mark[c] != stamp) { mark[c] = stamp; r.v.push_back(c); } }
        }
        for (int c : r.s0) occ[0][c] += sign; for (int c : r.s1) occ[1][c] += sign; for (int c : r.v) occv[c] += sign;
    };
    struct Work { vector<float> dist; vector<int> prev, seen, closed, goal; int ep = 0, gp = 0;
                  Work() : dist(NC), prev(NC), seen(NC, 0), closed(NC, 0), goal(NC, 0) {} };
    int threads = argc > 6 ? atoi(argv[6]) : max(1, min(8, int(thread::hardware_concurrency()) - 3));
    float greed = argc > 5 ? atof(argv[5]) : 1.0f;  // above 1: faster, slightly longer paths
    vector<Work> work(threads);
    double pres = 0.6; auto t0 = chrono::steady_clock::now();
    auto route = [&](int n, Work& wk) {
        auto& [dist, prev, seen, closed, goal, ep, gp] = wk;
        auto& net = nets[n]; auto& r = R[n]; r.paths.clear(); r.ok = true; int k = net.cls;
        vector<vector<int>> todo = net.comps;
        if (net.plane) { gp++; }
        while (todo.size() > (net.plane ? 0u : 1u)) {  // grow from the smallest piece so large pours are goals, not seeds
            size_t start = 0; for (size_t a = 1; a < todo.size(); a++) if (todo[a].size() < todo[start].size()) start = a;
            vector<int> tree = todo[start]; todo.erase(todo.begin() + start);
            gp++; for (size_t a = 0; a < todo.size(); a++) for (int c : todo[a]) goal[c] = gp;
            if (net.plane) for (int c : net.sink) goal[c] = gp;
            ep++; priority_queue<pair<float, int>, vector<pair<float, int>>, greater<pair<float, int>>> pq;
            int end = -1;
            struct Box { int a, b, c, d; }; vector<Box> gb;
            for (auto& t : todo) { Box q{NX, -1, NY, -1}; for (int c : t) { int f = c % (NX * NY); q.a = min(q.a, f % NX); q.b = max(q.b, f % NX); q.c = min(q.c, f / NX); q.d = max(q.d, f / NX); } gb.push_back(q); }
            auto est = [&](int i, int j) { if (net.plane) return 0.f; float best = 1e9f; for (auto& q : gb) { int dx = max(0, max(q.a - i, i - q.b)), dy = max(0, max(q.c - j, j - q.d)); best = min(best, float(max(dx, dy)) + 0.4142f * min(dx, dy)); } return best * greed; };
            for (int c : tree) { int f = c % (NX * NY); dist[c] = 0; prev[c] = -1; seen[c] = ep; pq.push({est(f % NX, f / NX), c}); }
            while (!pq.empty()) {
                auto [key, c] = pq.top(); pq.pop(); if (closed[c] == ep) continue; closed[c] = ep; float d = dist[c];
                if (goal[c] == gp || (net.plane && prev[c] >= 0 && prev[c] / (NX * NY) != c / (NX * NY))) { end = c; break; }
                int l = c / (NX * NY), f = c % (NX * NY), i = f % NX, j = f / NX;
                int pd = -1; if (prev[c] >= 0 && prev[c] / (NX * NY) == l) { int q = prev[c] % (NX * NY); pd = (i - q % NX + 1) * 3 + (j - q / NX + 1); }
                for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
                    if (!a && !b) continue; int x = i + a, y = j + b; if (x < 0 || y < 0 || x >= NX || y >= NY) continue;
                    int e = id(l, x, y), s = stat[k][e]; if (s != -1 && s != net.own) continue;
                    float nd = d + ((a && b) ? 1.4142f : 1.f) * ((pour[e] == net.own ? 1.f : base[e]) + hist[e]) * (1 + float(pres) * occ[k][e]);
                    if (pd >= 0 && pd != (a + 1) * 3 + (b + 1)) nd += 0.4f;
                    if (seen[e] != ep || nd < dist[e]) { seen[e] = ep; dist[e] = nd; prev[e] = c; pq.push({nd + est(x, y), e}); }
                }
                if (sv[f] == -1 || sv[f] == net.own) for (int z = 0; z < L; z++) {
                    if (z == l) continue; int e = id(z, i, j), s = stat[k][e]; if (s != -1 && s != net.own) continue;
                    float nd = d + (16.f + vhist[f]) * (1 + float(pres) * occv[f]);
                    if (seen[e] != ep || nd < dist[e]) { seen[e] = ep; dist[e] = nd; prev[e] = c; pq.push({nd + est(i, j), e}); }
                }
            }
            if (end < 0) { r.ok = false; int f = tree[tree.size() / 2] % (NX * NY); if (pres < 0.61) fprintf(stderr, "  stuck: %s near %.2f,%.2f\n", net.name.c_str(), X0 + (f % NX) * G, Y0 + (f / NX) * G); if (net.plane) continue; return; }
            vector<int> path; for (int c = end; c >= 0; c = prev[c]) path.push_back(c);
            for (size_t a = 0; a < todo.size(); a++) if (find(todo[a].begin(), todo[a].end(), end) != todo[a].end()) { auto& t = todo[a]; t.insert(t.end(), tree.begin(), tree.end()); t.insert(t.end(), path.begin(), path.end()); break; }
            r.paths.push_back(path);
        }
    };
    vector<int> order(nn); for (int n = 0; n < nn; n++) order[n] = n;
    auto span = [&](int n) { int a = 1e9, b = -1, c = 1e9, d = -1; for (auto& q : nets[n].comps) { int f = q[0] % (NX * NY); a = min(a, f % NX); b = max(b, f % NX); c = min(c, f / NX); d = max(d, f / NX); } return b - a + d - c; };
    sort(order.begin(), order.end(), [&](int a, int b) { return span(a) < span(b); });
    auto area = [&](int n) {
        array<int, 4> q{NX, 0, NY, 0}; int m = int(1.5 / G);
        for (auto& t : nets[n].comps) { int f = t[t.size() / 2] % (NX * NY); q[0] = min(q[0], f % NX - m); q[1] = max(q[1], f % NX + m); q[2] = min(q[2], f / NX - m); q[3] = max(q[3], f / NX + m); }
        return q;
    };
    auto conflicted = [&](int n) { int q = 0; for (auto& p : R[n].paths) for (size_t a = 0; a < p.size(); a++) { if (occ[nets[n].cls][p[a]] > 1) q++; if (a && p[a] / (NX * NY) != p[a - 1] / (NX * NY) && occv[p[a] % (NX * NY)] > 1) q++; } return q; };
    vector<char> redo(nn, 1);
    if (argc > 7) {
        ifstream old(argv[7]); string line;
        while (getline(old, line)) {
            if (line.empty() || line[0] == '#') continue;
            stringstream ss(line); int n; ss >> n; vector<int> p; string q; redo[n] = 0;
            while (ss >> q) { int l; double x, y; sscanf(q.c_str(), "%d,%lf,%lf", &l, &x, &y); p.push_back(id(l, int(lround((x - X0) / G)), int(lround((y - Y0) / G)))); }
            R[n].paths.push_back(p);
        }
        for (int n = 0; n < nn; n++) {  // board changed under an old path: drop the net
            for (auto& p : R[n].paths) for (size_t a = 0; a < p.size(); a++) {
                int s = stat[nets[n].cls][p[a]], v = sv[p[a] % (NX * NY)];
                if ((s != -1 && s != nets[n].own) || (a && p[a] / (NX * NY) != p[a - 1] / (NX * NY) && v != -1 && v != nets[n].own)) redo[n] = 1;
            }
            // ends must still touch every piece
            size_t want = nets[n].comps.size(); if (!nets[n].plane && R[n].paths.size() + 1 != max<size_t>(want, 1)) redo[n] = 1;
            unordered_set<int> ends; for (auto& p : R[n].paths) for (int c : p) ends.insert(c);
            for (auto& t : nets[n].comps) { bool hit = want < 2 && !nets[n].plane; for (int c : t) hit |= ends.count(c) > 0; if (!hit) redo[n] = 1; }
            if (redo[n]) R[n].paths.clear(); else commit(n, 1);
        }
        pres = argc > 8 ? atof(argv[8]) : 40;  // hold the kept nets firmly
        cerr << "kept " << count(redo.begin(), redo.end(), 0) << " nets\n";
    }
    for (int it = 0; it < rounds; it++) {
        int done = 0;
        vector<int> todo; for (int n : order) if ((!it && redo[n]) || conflicted(n)) todo.push_back(n);
        while (!todo.empty()) {  // only nets with separate areas run together: nets in one batch cannot see each other
            vector<int> batch, rest; vector<array<int, 4>> used;
            for (int n : todo) {
                array<int, 4> q = area(n); bool hit = int(batch.size()) >= threads;
                for (auto& u : used) hit |= q[0] <= u[1] && u[0] <= q[1] && q[2] <= u[3] && u[2] <= q[3];
                used.push_back(q); (hit ? rest : batch).push_back(n);
            }
            vector<thread> pool;
            for (int n : batch) if (it || !redo[n]) commit(n, -1);
            for (size_t q = 0; q < batch.size(); q++) pool.emplace_back([&, q] { route(batch[q], work[q]); });
            for (auto& t : pool) t.join();
            for (int n : batch) commit(n, 1), done++;
            todo = rest;
        }
        int bad = 0, cells_bad = 0, fail = 0;
        for (int n = 0; n < nn; n++) { int q = conflicted(n); bad += q > 0; cells_bad += q; if (!R[n].ok) { fail++; if (it == 0) cerr << "  no path: " << nets[n].name << "\n"; }
            for (auto& p : R[n].paths) for (size_t a = 0; a < p.size(); a++) { if (occ[nets[n].cls][p[a]] > 1) hist[p[a]] += 1.5f; if (a && p[a] / (NX * NY) != p[a - 1] / (NX * NY) && occv[p[a] % (NX * NY)] > 1) vhist[p[a] % (NX * NY)] += 4; } }
        double t = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cerr << "round " << it << " rerouted " << done << " contested nets " << bad << " cells " << cells_bad << " unroutable " << fail << " t " << int(t) << "s\n";
        if (!bad || t > limit) break;
        if (pres < 40) pres = min(pres * 1.2, 40.0);
    }
    ofstream out(argv[2]);
    for (int n = 0; n < nn; n++) {
        int q = conflicted(n); if (q || !R[n].ok) {
            out << "# contested " << nets[n].name << " " << q << (R[n].ok ? "" : " incomplete") << " at";
            int last = -99; for (auto& p : R[n].paths) for (int c : p) { int f = c % (NX * NY); if (occ[nets[n].cls][c] > 1 && abs(f % NX - last % NX) + abs(f / NX - last / NX) > 40) { last = f; out << " " << "FIB"[c / (NX * NY)] << int(X0 + (f % NX) * G) << "," << int(Y0 + (f / NX) * G); } }
            out << "\n"; }
        for (auto& p : R[n].paths) { out << n; for (int c : p) { int f = c % (NX * NY); out << " " << c / (NX * NY) << "," << X0 + (f % NX) * G << "," << Y0 + (f / NX) * G; } out << "\n"; }
    }
}
