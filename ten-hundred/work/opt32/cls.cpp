#include <chrono>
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

static int FM = 0;
static string cl(int l) { // class suffix appended to A
  if (FM == 0) return l > 5 ? "1" : "0";
  if (FM < 10) return to_string(l % FM);          // A+l%FM
  if (FM < 20) return to_string(l >> (FM - 10));  // A+(l>>n)
  return to_string(l & (FM - 20)); }              // A+(l&n)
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
      if (l) q.push({s + alpha[l - 1], u + cl(l)});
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

int main(int argc, char** argv) {
  load_words(); FM = atoi(argv[1]); double secs = atof(argv[2]); unsigned sd = argc > 3 ? atoi(argv[3]) : 1;
  string fr = "oeaiusrylhtnpgwcmkbdjvqfzx", cur = argc > 4 ? argv[4] : fr; mt19937 rng(sd);
  if (argc <= 4 && FM) { // seed: vowels in the largest-frequency positions of one class
    double b = 1e9; string bs; map<string, vector<int>> g; for (int l = 1; l <= 26; l++) g[cl(l)].push_back(l);
    for (auto& [k, v] : g) { string o(26, ' '); string vw = "oeaiuy", co; for (char c : fr) if (vw.find(c) == string::npos) co += c;
      size_t n = min(v.size(), vw.size()); for (size_t i = 0; i < n; i++) o[v[i] - 1] = vw[i]; for (size_t i = n; i < 6; i++) co.insert(i - n, 1, vw[i]);
      size_t p = 0; for (auto& c : o) if (c == ' ') c = co[p++]; double q = eval_alpha(o).q8; if (q < b) { b = q; bs = o; } }
    cur = bs; }
  auto t0 = chrono::steady_clock::now(); auto el = [&] { return chrono::duration<double>(chrono::steady_clock::now() - t0).count(); };
  double cq = eval_alpha(cur).q8, bq = cq; string ba = cur; printf("FM %d start %s %.3f (%.2fs/eval)\n", FM, cur.c_str(), cq, el()); fflush(stdout); int n = 0;
  while (el() < secs) { double T = 1.5 * pow(0.03, el() / secs); string c = cur; int a = rng() % 26, b = rng() % 26; if (rng() % 2) b = max(0, min(25, a + (int)(rng() % 7) - 3)); if (a == b) continue;
    if (rng() % 3) swap(c[a], c[b]); else { char ch = c[a]; c.erase(a, 1); c.insert(b, 1, ch); }
    double q = eval_alpha(c).q8; n++; if (q < cq || uniform_real_distribution<double>(0, 1)(rng) < exp((cq - q) / T)) { cur = c; cq = q; } if (q < bq) { bq = q; ba = c; } }
  printf("FM %d best %s q8 %.3f evals %d\n", FM, ba.c_str(), bq, n); }
