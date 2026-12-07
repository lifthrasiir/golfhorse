#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <queue>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;

static unordered_set<string> WSET, PSET;
void load_words() {
  ifstream f("ten-hundred/ten-hundred.txt");
  string w;
  while (f >> w) {
    WSET.insert(w);
    for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
  }
}
static inline string sl(const string& s, int j) { return (int)s.size() <= j ? s : s.substr(s.size() - j); }
static inline double rl(int b, double z) {
  if (z > 30) return b ? z : 0.0;
  if (z < -30) return b ? 0.0 : -z;
  return b ? log1p(exp(z)) : log1p(exp(-z));
}

struct EvalRes { double cont, q8; int q0_3, q0_6; };

EvalRes eval_alpha(const string& alpha, const string& u0 = "1", int vcut = 5) {
  struct Dec { int D, b, L; string s, u; };
  vector<Dec> decs; decs.reserve(22000);
  queue<pair<string, string>> q;
  q.push({"", u0});
  while (!q.empty()) {
    auto [s, u] = q.front(); q.pop();
    for (int l = 0; l <= 26; l++) {
      int bl = l == 0 ? WSET.count(s) > 0 : PSET.count(s + alpha[l - 1]) > 0;
      decs.push_back({l, bl, (int)s.size(), s, u});
      if (!bl) continue;
      if (l) q.push({s + alpha[l - 1], u + (l > vcut ? "1" : "0")});
      int hm = 0; for (int k = l; k < 26; k++) if (PSET.count(s + alpha[k])) { hm = 1; break; }
      decs.push_back({(~l) >> 3, hm, (int)s.size(), s, u});
      if (!hm) break;
    }
  }
  unordered_map<string, pair<double, double>> cnt;
  cnt.reserve(100000);
  int wmap[2][4][2][2]; memset(wmap, -1, sizeof(wmap));
  int K = 0, N = decs.size();
  int orders[4] = {3, 1, 2, 6};
  static const string JS[4] = {"3", "1", "2", "6"};
  struct Row { int wid[8]; double st[8]; int b; };
  vector<Row> rows(N);
  double pz[16]; for (int l = 0; l < 16; l++) pz[l] = pow(2.0, l);

  for (int r = 0; r < N; r++) {
    const auto& d = decs[r];
    double z = pz[d.L];
    string ds = to_string(d.D);
    pair<double, double>* up[8];
    int idx = 0, ty = (d.D < 0 ? 1 : 0);
    rows[r].b = d.b;
    for (int oi = 0; oi < 4; oi++) {
      int j = orders[oi];
      int not_aj = (j >= (int)d.u.size()) ? 1 : 0; // !A[j]
      for (int vi = 0; vi < 2; vi++) {
        const string& v = vi ? d.u : d.s;
        string ck = sl(v, j) + JS[oi] + ds;
        auto it = cnt.find(ck);
        pair<double, double>* ptr = (it == cnt.end()) ? &(cnt[ck] = {z, z / 3.0}) : &it->second;
        up[idx] = ptr;
        int vls = (v < d.s) ? 1 : 0;
        int& id = wmap[ty][oi][vls][not_aj];
        if (id < 0) id = K++;
        rows[r].wid[idx] = id;
        rows[r].st[idx] = log(ptr->first / ptr->second);
        idx++;
      }
    }
    for (int i = 0; i < 8; i++) (d.b ? up[i]->second : up[i]->first) += z;
  }

  vector<double> w(K, 0.0), g(K), H(K * K);
  for (int it = 0; it < 10; it++) {
    fill(g.begin(), g.end(), 0.0); fill(H.begin(), H.end(), 0.0);
    for (int r = 0; r < N; r++) {
      const auto& row = rows[r];
      double z = 0; for (int i = 0; i < 8; i++) z += w[row.wid[i]] * row.st[i];
      double s = 1.0 / (1.0 + exp(-z));
      double diff = row.b ? s : s - 1.0;
      double wt = s * (1.0 - s);
      for (int i = 0; i < 8; i++) {
        int wi = row.wid[i]; double wsi = wt * row.st[i];
        g[wi] += diff * row.st[i];
        for (int j = 0; j < 8; j++) H[wi * K + row.wid[j]] += wsi * row.st[j];
      }
    }
    for (int i = 0; i < K; i++) H[i * K + i] += 1e-4;
    vector<double> L(K * K, 0.0);
    for (int i = 0; i < K; i++) for (int j = 0; j <= i; j++) {
      double sum = H[i * K + j]; for (int k = 0; k < j; k++) sum -= L[i * K + k] * L[j * K + k];
      L[i * K + j] = (i == j) ? sqrt(max(sum, 1e-12)) : sum / L[j * K + j];
    }
    vector<double> y(K), dx(K);
    for (int i = 0; i < K; i++) { double s = g[i]; for (int k = 0; k < i; k++) s -= L[i * K + k] * y[k]; y[i] = s / L[i * K + i]; }
    for (int i = K - 1; i >= 0; i--) { double s = y[i]; for (int k = i + 1; k < K; k++) s -= L[k * K + i] * dx[k]; dx[i] = s / L[i * K + i]; }
    double mx = 0; for (int i = 0; i < K; i++) { w[i] -= dx[i]; mx = max(mx, fabs(dx[i])); }
    if (mx < 1e-4) break;
  }
  double lv[8]; for (int m = 0; m < 8; m++) lv[m] = 0.5 - m / 7.0;
  vector<int> qi(K);
  for (int i = 0; i < K; i++) {
    int bi = 0; double bd = 1e9;
    for (int m = 0; m < 8; m++) if (fabs(w[i] - lv[m]) < bd) { bd = fabs(w[i] - lv[m]); bi = m; }
    qi[i] = bi;
  }
  vector<double> curz(N, 0.0);
  vector<vector<pair<int, double>>> wr(K);
  for (int r = 0; r < N; r++) {
    map<int, double> agg;
    for (int i = 0; i < 8; i++) agg[rows[r].wid[i]] += rows[r].st[i];
    for (auto& kv : agg) { curz[r] += lv[qi[kv.first]] * kv.second; wr[kv.first].push_back({r, kv.second}); }
  }
  for (int pass = 0; pass < 6; pass++) {
    bool chg = false;
    for (int k = 0; k < K; k++) {
      int bm = qi[k]; double bd = 0;
      for (int m = 0; m < 8; m++) {
        if (m == qi[k]) continue; double dw = lv[m] - lv[qi[k]], df = 0;
        for (auto& e : wr[k]) df += rl(rows[e.first].b, curz[e.first] + dw * e.second) - rl(rows[e.first].b, curz[e.first]);
        if (df < bd - 1e-10) { bd = df; bm = m; }
      }
      if (bm != qi[k]) {
        double dw = lv[bm] - lv[qi[k]];
        for (auto& e : wr[k]) curz[e.first] += dw * e.second;
        qi[k] = bm; chg = true;
      }
    }
    if (!chg) break;
  }
  double inv = 1.0 / log(142.0);
  double cont = 0, q8 = 0;
  for (int r = 0; r < N; r++) {
    double z = 0; for (int i = 0; i < 8; i++) z += w[rows[r].wid[i]] * rows[r].st[i];
    cont += rl(rows[r].b, z); q8 += rl(rows[r].b, curz[r]);
  }
  int id3 = wmap[0][0][0][1];
  int id6 = wmap[0][3][0][1];
  return {cont * inv, q8 * inv, qi[id3], 7 - qi[id6]};
}

int main() {
  load_words();
  string seed = "oeaiusrylhtnpgwcmkbdjvqfzx";
  auto r0 = eval_alpha(seed, "1", 5);
  printf("Seed (u0=1, !A[j]): cont=%.3f q8=%.3f q0_3=%d q0_6=%d pre-lot=%.3f\n",
         r0.cont, r0.q8, r0.q0_3, r0.q0_6, 415 + r0.q8 + 30*3.0/log2(142.0) - log(8.0)/log(142.0));
  fflush(stdout);

  mutex mtx;
  unordered_map<string, double> seen;
  seen[seed] = r0.q8;
  string best_a = seed;
  double best_q = r0.q8;

  int nthr = max(1u, thread::hardware_concurrency());
  vector<thread> pool;
  for (int tid = 0; tid < nthr; tid++) {
    pool.emplace_back([&, tid]() {
      mt19937 rng(20261207 + tid * 997);
      string cur = seed;
      if (tid > 0) {
        for (int k = 0; k < 2 + (tid % 4); k++) {
          if (rng() % 5 == 0) { int a = rng() % 5, b = rng() % 5; swap(cur[a], cur[b]); }
          else { int a = 5 + rng() % 21, b = 5 + rng() % 21; swap(cur[a], cur[b]); }
        }
      }
      double cur_q = eval_alpha(cur, "1", 5).q8;
      int steps = 500;
      for (int st = 0; st < steps; st++) {
        double T = 0.25 * pow(0.015, (double)st / steps);
        string cand = cur;
        int mode = rng() % 10;
        if (mode < 2) {
          int a = rng() % 5, b = rng() % 5; if (a == b) continue;
          swap(cand[a], cand[b]);
        } else if (mode < 8) {
          int a = 5 + rng() % 21, b = 5 + rng() % 21; if (a == b) continue;
          swap(cand[a], cand[b]);
        } else {
          int a = 5 + rng() % 21, b = 5 + rng() % 21; if (a == b) continue;
          char ch = cand[a]; cand.erase(a, 1); cand.insert(b, 1, ch);
        }
        double cq;
        {
          lock_guard<mutex> lk(mtx);
          auto it = seen.find(cand);
          cq = (it != seen.end()) ? it->second : -1.0;
        }
        if (cq < 0) {
          cq = eval_alpha(cand, "1", 5).q8;
          lock_guard<mutex> lk(mtx);
          seen[cand] = cq;
          if (cq < best_q - 1e-6) {
            best_q = cq; best_a = cand;
            printf("  [T%d st=%d] NEW BEST %s q8=%.4f pre-lot=%.3f\n",
                   tid, st, cand.c_str(), cq, 415 + cq + 30*3.0/log2(142.0) - log(8.0)/log(142.0));
            fflush(stdout);
          }
        }
        if (cq < cur_q || uniform_real_distribution<double>(0, 1)(rng) < exp((cur_q - cq) / T)) {
          cur = cand; cur_q = cq;
        }
      }
    });
  }
  for (auto& th : pool) th.join();

  vector<string> nbrs;
  for (int i = 0; i < 5; i++) for (int j = i + 1; j < 5; j++) { string t = best_a; swap(t[i], t[j]); nbrs.push_back(t); }
  for (int i = 5; i < 26; i++) for (int j = i + 1; j < 26; j++) { string t = best_a; swap(t[i], t[j]); nbrs.push_back(t); }
  atomic<size_t> nidx(0);
  pool.clear();
  for (int tid = 0; tid < nthr; tid++) {
    pool.emplace_back([&]() {
      while (true) {
        size_t i = nidx.fetch_add(1);
        if (i >= nbrs.size()) break;
        const string& c = nbrs[i];
        { lock_guard<mutex> lk(mtx); if (seen.count(c)) continue; }
        double cq = eval_alpha(c, "1", 5).q8;
        lock_guard<mutex> lk(mtx);
        seen[c] = cq;
        if (cq < best_q - 1e-6) {
          best_q = cq; best_a = c;
          printf("  [POLISH] NEW BEST %s q8=%.4f pre-lot=%.3f\n",
                 c.c_str(), cq, 415 + cq + 30*3.0/log2(142.0) - log(8.0)/log(142.0));
          fflush(stdout);
        }
      }
    });
  }
  for (auto& th : pool) th.join();

  vector<pair<double, string>> all;
  for (auto& kv : seen) all.push_back({kv.second, kv.first});
  sort(all.begin(), all.end());
  ofstream fout("ten-hundred/work/opt30/top_alphas.txt");
  for (int i = 0; i < min(300, (int)all.size()); i++) {
    fout << all[i].second << " " << all[i].first << "\n";
  }
  fout.close();
  printf("Saved top %d/%zu alphabets to ten-hundred/work/opt30/top_alphas.txt\n", min(300, (int)all.size()), all.size());
  return 0;
}
