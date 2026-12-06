// robust Newton with backtracking
static vector<double> fit2(const DS& ds, int iters = 30, vector<double> w0 = {}) {
    int W = ds.nk; vector<double> w = w0.size() == (size_t)W ? w0 : vector<double>(W, 0.1);
    double cur = loss(ds, w);
    for (int it = 0; it < iters; it++) {
        vector<double> g(W, 0), H(W*W, 0); for (int i = 0; i < W; i++) H[i*W+i] = 1e-2;
        for (size_t r = 0; r < ds.rows.size(); r++) {
            double z = ds.bias[r]; for (auto& kv : ds.rows[r]) z += w[kv.first]*kv.second;
            double p1 = 1/(1+exp(max(-30.0,min(30.0,z)))); double e = ds.bits[r] ? (1-p1) : -p1; double pq = p1*(1-p1);
            auto& row = ds.rows[r];
            for (auto& a : row) { g[a.first] += e*a.second; for (auto& b : row) H[a.first*W+b.first] += pq*a.second*b.second; }
        }
        vector<double> st; if (!spd(W, H, g, st)) break;
        double a = 1; bool ok = false;
        for (int k = 0; k < 20; k++, a *= .5) { vector<double> w2 = w; for (int i = 0; i < W; i++) w2[i] -= a*st[i]; double l = loss(ds, w2); if (l < cur - 1e-9) { w = w2; ok = (cur - l) > 1e-4; cur = l; break; } }
        if (!ok) break;
    }
    return w;
}
