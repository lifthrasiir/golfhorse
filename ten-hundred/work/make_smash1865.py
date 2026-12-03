with open("enc142_hunt1865.cpp") as f:
    src = f.read()

# 1. Focus on top 4 lowest-entropy alphabets, generate up to 25,000 perturbations per alphabet!
old_ords = """    vector<string> ords = {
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

new_ords = """    vector<string> ords = {
        "oeiauyrlhntspgwcmdkfbvjxzq",
        "oeiauyrlhntspgwcmdkfbvjxqz",
        "oeiauyrlhntspgwcmdkfbvzxjq",
        "oeiauyrlhntspgwcmdkfbvjzxq",
    };"""
assert old_ords in src
src = src.replace(old_ords, new_ords)

# 2. Expand singles cutoff to 0.65 and generate up to 20,000 perturbations (pairs, triples, 4-tuples)
src = src.replace("if (dc < 0.40) singles.push_back", "if (dc < 0.60) singles.push_back")
old_gen = """        int ns = min((int)singles.size(), 28);
        for (int i = 0; i < ns; i++)
            for (int j = i + 1; j < ns; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                double dc = singles[i].first + singles[j].first;
                if (dc < 0.42) perts.push_back({dc, {singles[i].second, singles[j].second}});
            }
        int ns3 = min((int)singles.size(), 26);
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

new_gen = """        int ns = min((int)singles.size(), 36);
        for (int i = 0; i < ns; i++)
            for (int j = i + 1; j < ns; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                double dc = singles[i].first + singles[j].first;
                if (dc < 0.65) perts.push_back({dc, {singles[i].second, singles[j].second}});
            }
        int ns3 = min((int)singles.size(), 32);
        for (int i = 0; i < ns3; i++)
            for (int j = i + 1; j < ns3; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns3; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    double dc = singles[i].first + singles[j].first + singles[k].first;
                    if (dc < 0.60) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});
                }
            }
        int ns4 = min((int)singles.size(), 24);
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
                        if (dc < 0.55) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[m].second}});
                    }
                }
            }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        size_t maxP = min(perts.size(), (size_t)12000);
        printf("Alphabet %zu (%s): bc=%.3f B, generated %zu perts (testing %zu)\\n", ai+1, ord.c_str(), bc/lg142, perts.size(), maxP);
        fflush(stdout);"""

assert old_gen in src
src = src.replace(old_gen, new_gen)

# 3. Focus thresholds on the best D=1476 sweet spot + high-Rfin thresholds (27 thresholds)
old_ths = """    vector<pair<string,int>> ths = {
        {"1e7",10000000}, {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000},
        {"9e4",90000}, {"8e4",80000}, {"7e4",70000}, {"6e4",60000}, {"5e4",50000},
        {"4e4",40000}, {"3e4",30000}, {"2e4",20000}, {"1e4",10000},
        {"9e3",9000}, {"8e3",8000}, {"7e3",7000}, {"6e3",6000}, {"5e3",5000}, {"4e3",4000}, {"3e3",3000}, {"2e3",2000}
    };"""

new_ths = """    vector<pair<string,int>> ths = {
        {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000},
        {"9e4",90000}, {"8e4",80000}, {"7e4",70000}, {"6e4",60000}, {"5e4",50000},
        {"4e4",40000}, {"3e4",30000}, {"2e4",20000}, {"1e4",10000},
        {"9e3",9000}, {"8e3",8000}, {"7e3",7000}, {"6e3",6000}, {"5e3",5000}, {"4e3",4000}, {"3e3",3000}, {"2e3",2000}
    };"""
assert old_ths in src
src = src.replace(old_ths, new_ths)
src = src.replace("if (elapsed > 80.0) break;", "if (elapsed > 95.0) break;")

# Also check elapsed inside omp loop every 1000 perts? No, 12000*35 = 420k encodings ~ 45s on 1 alphabet!
# Let's add a soft stop inside the omp loop once global_best_payload <= 1471 OR elapsed > 95s!
src = src.replace("for (size_t pi = 0; pi < maxP; pi++) {",
                  "for (size_t pi = 0; pi < maxP; pi++) {\n            int gb_chk; #pragma omp atomic read\n            gb_chk = global_best_payload;\n            if (gb_chk <= 1471) continue;\n            if ((pi & 255) == 0 && chrono::duration<double>(chrono::steady_clock::now() - t_start).count() > 95.0) continue;")

with open("enc142_smash1865.cpp", "w") as f:
    f.write(src)
