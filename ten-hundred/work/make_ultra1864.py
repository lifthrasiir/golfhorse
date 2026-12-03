with open("enc142_laser1864.cpp") as f:
    src = f.read()

import re

# Top 2 alphabets x 2 orderings ([3,1,2,5] and [3,1,5,2]) -> 4 ultra-low-bc configs!
old_loop = """    vector<string> ords = {
        "oeiauyrlhntspwgcmdkfbvjxzq",
        "oeiauyrlhntspgwcmdkfbvjxzq",
        "oeiauyrlhntspwgcmdkfbvzxjq",
        "oeiauyrlhntspwgcmdkfbvjxqz",
        "oeiauyrlhntspwgcmdkfbvjzxq",
        "oeiauyrlhntspwgcmdkfbvqjxz",
        "oeiauyrlhntsgpwcmdkfbvjxzq",
        "oeiauyrlhntsgwpcmdkfbvjxzq",
        "oeiayurlhntspwgcmdkfbvjxzq",
        "oeiauyrlhntpswgcmdkfbvjxzq",
    };"""

new_loop = """    vector<pair<string, array<int,4>>> cfgs = {
        {"oeiauyrlhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbvjxzq", {3,1,5,2}},
        {"oeiauyrlhntspwgcmdkfbvjxzq", {3,1,5,2}},
    };"""
assert old_loop in src
src = src.replace(old_loop, new_loop)

# Only high-yield thresholds (3e4 .. 9e6 = 25 thresholds)
old_ths = """    vector<pair<string,int>> ths = {
        {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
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
        {"4e4",40000}, {"3e4",30000}
    };"""
assert old_ths in src
src = src.replace(old_ths, new_ths)

# Update main loop to iterate over cfgs
old_for = """    for (size_t ai = 0; ai < ords.size(); ai++) {
        string ord = ords[ai];
        string ordArrStr = "[3,t=1,2,5]";
        array<int,4> orders = {3,1,2,5};"""

new_for = """    for (size_t ai = 0; ai < cfgs.size(); ai++) {
        string ord = cfgs[ai].first;
        array<int,4> orders = cfgs[ai].second;
        string ordArrStr = (orders[2] == 2) ? "[3,t=1,2,5]" : "[3,t=1,5,2]";"""
assert old_for in src
src = src.replace(old_for, new_for)
src = src.replace("ords.size()", "cfgs.size()")

# Expand perturbations to 15,000 per config (include 5-tuples up to dc < 0.85!)
old_maxp = "size_t maxP = min(perts.size(), (size_t)4500);"
new_maxp = """        int ns5 = min((int)singles.size(), 18);
        for (int i = 0; i < ns5; i++)
            for (int j = i + 1; j < ns5; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns5; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    for (int m = k + 1; m < ns5; m++) {
                        int km = singles[m].second.first;
                        if (km == singles[i].second.first || km == singles[j].second.first || km == kk) continue;
                        for (int n = m + 1; n < ns5; n++) {
                            int kn = singles[n].second.first;
                            if (kn == singles[i].second.first || kn == singles[j].second.first || kn == kk || kn == km) continue;
                            double dc = singles[i].first + singles[j].first + singles[k].first + singles[m].first + singles[n].first;
                            if (dc < 0.82) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[m].second, singles[n].second}});
                        }
                    }
                }
            }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        size_t maxP = min(perts.size(), (size_t)12000);"""
assert old_maxp in src
src = src.replace(old_maxp, new_maxp)
src = src.replace("if (elapsed > 130.0) break;", "if (elapsed > 150.0) break;")
src = src.replace("count() > 130.0)", "count() > 150.0)")

with open("enc142_ultra1864.cpp", "w") as f:
    f.write(src)
