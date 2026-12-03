with open("enc142_div8.cpp") as f:
    src = f.read()

# Focus on the top 12 lowest-entropy alphabets, with up to 4-weight perturbations (maxP = 8000)
# and exact_div re-verification + immediate exit on <= 1865 (wait: keep going for 1864 for 15s? No, exit or print!)
old_ords = """    vector<string> tails = {
        "vjxzq", "vjxqz", "vzxjq", "vjzxq", "vzxqj", "vjqxz", "vqxjz", "vqxzj", "vjqzx", "vqjxz", "vjzqx", "vxzjq"
    };
    vector<string> prefixes = {
        "oeiauyrlhntspgwcmdkfb",
        "oeiauyrlhntsgpwcmdkfb",
        "oeiayurlhntspgwcmdkfb",
        "oeiauyrlhntpsgwcmdkfb",
        "oeiauyrlnhtspgwcmdkfb",
        "oeiuayrlhntspgwcmdkfb",
        "oeiauyrlhntspgwcmkdfb",
        "oeiauyrlhntspgwmcdkfb",
    };
    vector<string> ords;
    for (auto& p : prefixes) for (auto& t : tails) ords.push_back(p + t);"""

new_ords = """    vector<string> ords = {
        "oeiauyrlhntspgwcmdkfbvjxzq",
        "oeiauyrlhntspgwcmdkfbvjxqz",
        "oeiauyrlhntspgwcmdkfbvzxjq",
        "oeiauyrlhntspgwcmdkfbvjzxq",
        "oeiauyrlhntspgwcmdkfbvzxqj",
        "oeiauyrlhntspgwcmdkfbvjqxz",
        "oeiauyrlhntsgpwcmdkfbvjxzq",
        "oeiauyrlhntsgpwcmdkfbvzxjq",
        "oeiayurlhntspgwcmdkfbvjxzq",
        "oeiauyrlhntpsgwcmdkfbvjxzq",
        "oeiauyrlnhtspgwcmdkfbvjxzq",
        "oeiuayrlhntspgwcmdkfbvjxzq",
    };"""

assert old_ords in src
src = src.replace(old_ords, new_ords)

# Target <= 1471 (<= 1865 bytes!) directly so we don't waste time on 1472
src = src.replace("int global_best_payload = 1473;", "int global_best_payload = 1472;")

# Expand perturbations to include 4-tuples and maxP = 6000
old_perts = """        int ns3 = min((int)singles.size(), 22);
        for (int i = 0; i < ns3; i++)
            for (int j = i + 1; j < ns3; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns3; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    double dc = singles[i].first + singles[j].first + singles[k].first;
                    if (dc < 0.40) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});
                }
            }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        size_t maxP = min(perts.size(), (size_t)300);"""

new_perts = """        int ns3 = min((int)singles.size(), 26);
        for (int i = 0; i < ns3; i++)
            for (int j = i + 1; j < ns3; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns3; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    double dc = singles[i].first + singles[j].first + singles[k].first;
                    if (dc < 0.36) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});
                }
            }
        int ns4 = min((int)singles.size(), 18);
        for (int i = 0; i < ns4; i++)
            for (int j = i + 1; j < ns4; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns4; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    for (int m = k + 1; m < ns4; m++) {
                        int km = singles[m].second.first;
                        if (km == singles[i].second.first || km == singles[j].second.first || km == kk) continue;
                        double dc = singles[i].first + singles[j].first + singles[k].first + singles[m].first;
                        if (dc < 0.32) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[m].second}});
                    }
                }
            }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        size_t maxP = min(perts.size(), (size_t)5000);"""

assert old_perts in src
src = src.replace(old_perts, new_perts)

# Re-verify with exact_div=true before saving
old_save = """                auto er = range_encode_fused(td, q2, itp1, tp1, TH, cur_best - 1, false);
                if (er.ok) {
                    #pragma omp critical"""
new_save = """                auto er = range_encode_fused(td, q2, itp1, tp1, TH, cur_best - 1, false);
                if (er.ok) {
                    er = range_encode_fused(td, q2, itp1, tp1, TH, cur_best - 1, true);
                }
                if (er.ok) {
                    #pragma omp critical"""
assert old_save in src
src = src.replace(old_save, new_save)

# Print progress every alphabet
src = src.replace("if ((ai + 1) % 10 == 0)", "if (true)")
src = src.replace("if (elapsed > 240.0) break;", "if (elapsed > 80.0) break;")

with open("enc142_hunt1865.cpp", "w") as f:
    f.write(src)
