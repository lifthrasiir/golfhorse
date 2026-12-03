with open("test_levels_and_feats.cpp") as f:
    src = f.read()

old_newton = """vector<double> fit_newton(const Model& M) {
    int W = M.n_weights;
    vector<double> w(W, 0.1);
    for (int it = 0; it < 25; it++) {
        vector<double> g(W, 0.0), h(W, 1e-6);
        for (size_t i = 0; i < M.rows.size(); i++) {
            double dot = 0;
            for (auto& kv : M.rows[i]) dot += w[kv.first] * kv.second;
            double p = 1.0 / (1.0 + exp(dot));
            double err = M.bits[i] - p; // wait: d(-log P)/d(dot) = (b - (1-p))? Check!
            // If b=1, loss = log(1 + exp(dot)), d/d(dot) = exp(dot)/(1+exp(dot)) = 1 - p = b - p!
            // If b=0, loss = log(1 + exp(-dot)), d/d(dot) = -1/(1+exp(dot)) = -p = b - p!
            double pq = p * (1.0 - p);
            for (auto& kv : M.rows[i]) {
                g[kv.first] += err * kv.second;
                h[kv.first] += pq * kv.second * kv.second;
            }
        }
        for (int j = 0; j < W; j++) w[j] -= 0.7 * g[j] / h[j];
    }
    return w;
}"""

new_newton = """vector<double> fit_newton(const Model& M) {
    int W = M.n_weights;
    vector<double> w(W, 0.0);
    for (int it = 0; it < 15; it++) {
        vector<double> g(W, 0.0);
        vector<vector<double>> H(W, vector<double>(W, 0.0));
        for (int j = 0; j < W; j++) H[j][j] = 1e-3;
        for (size_t i = 0; i < M.rows.size(); i++) {
            double dot = 0;
            for (auto& kv : M.rows[i]) dot += w[kv.first] * kv.second;
            double p = 1.0 / (1.0 + exp(dot));
            double err = M.bits[i] - p;
            double pq = p * (1.0 - p);
            const auto& r = M.rows[i];
            for (size_t a = 0; a < r.size(); a++) {
                g[r[a].first] += err * r[a].second;
                for (size_t b = a; b < r.size(); b++) {
                    double v = pq * r[a].second * r[b].second;
                    H[r[a].first][r[b].first] += v;
                    if (a != b) H[r[b].first][r[a].first] += v;
                }
            }
        }
        // Solve H * dx = g via Gaussian elimination
        for (int i = 0; i < W; i++) {
            int piv = i;
            for (int j = i + 1; j < W; j++) if (fabs(H[j][i]) > fabs(H[piv][i])) piv = j;
            swap(H[i], H[piv]); swap(g[i], g[piv]);
            double d = H[i][i];
            for (int j = i; j < W; j++) H[i][j] /= d;
            g[i] /= d;
            for (int j = 0; j < W; j++) if (j != i) {
                double f = H[j][i];
                for (int k = i; k < W; k++) H[j][k] -= f * H[i][k];
                g[j] -= f * g[i];
            }
        }
        for (int j = 0; j < W; j++) w[j] -= g[j];
    }
    return w;
}"""

assert old_newton in src
src = src.replace(old_newton, new_newton)
with open("test_levels_and_feats.cpp", "w") as f:
    f.write(src)
