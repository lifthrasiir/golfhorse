with open("enc142_laser.cpp") as f:
    src = f.read()

# Generate 60 top alphabets: all combinations of top tail-5 perms and top single swaps!
ords_py = [
    "oeiauyrlhntspgwcmdkfbvjxzq",
    "oeiauyrlhntspgwcmdkfbvjxqz",
    "oeiauyrlhntspgwcmdkfbvzxjq",
    "oeiauyrlhntspgwcmdkfbvjzxq",
    "oeiauyrlhntspgwcmdkfbvzxqj",
    "oeiauyrlhntspgwcmdkfbvjqxz",
    "oeiauyrlhntspgwcmdkfvbjxzq",
    "oeiauyrlhntsgpwcmdkfbvjxzq",
    "oeiayurlhntspgwcmdkfbvjxzq",
    "oeiauyrlhntpsgwcmdkfbvjxzq",
    "oeiauyrlnhtspgwcmdkfbvjxzq",
    "oeiuayrlhntspgwcmdkfbvjxzq",
    "oeiauyrlhntspgwcmkdfbvjxzq",
    "oeiauyrlhntspgwcmdkfbvqxjz",
    "oeiauyrlhntspgwcmdkfbvqxzj",
    "oeiauyrlhntspgwcmdkfbvjqzx",
    "oeiauyrlhntspgwcmdkfbvqjxz",
    "oeiauyrlhntspgwcmdkfbvjzqx",
    "oeiauyrlhntspgwcmdkfbvxzjq",
    "oeiauyrlhntspgwcmdkfbvxzqj",
]
# Add combinations of (sgpw, yurl, psgw, lnht, vb) with top 8 tails
tails = ["vjxzq", "vjxqz", "vzxjq", "vjzxq", "vzxqj", "vjqxz", "vbjxzq", "vqxjz"]
prefixes = [
    "oeiauyrlhntsgpwcmdkfb",
    "oeiayurlhntspgwcmdkfb",
    "oeiauyrlhntpsgwcmdkfb",
    "oeiauyrlnhtspgwcmdkfb",
    "oeiuayrlhntspgwcmdkfb",
    "oeiauyrlhntspgwcmkdfb",
]
seen = set(ords_py)
for p in prefixes:
    for t in tails:
        if len(t) == 6:
            cand = p[:-1] + t
        else:
            cand = p + t
        if len(cand) == 26 and len(set(cand)) == 26 and cand not in seen:
            seen.add(cand)
            ords_py.append(cand)
ords_py = ords_py[:55]

ords_cpp = "    vector<string> ords = {\n" + "".join(f'        "{o}",\n' for o in ords_py) + "    };"

old_ords = """    vector<string> ords = {
        "oeiauyrlhntspgwcmdkfbvjxzq",
        "oeiauyrlhntspgwcmdkfbvjxqz",
        "oeiauyrlhntspgwcmdkfbvzxjq",
        "oeiauyrlhntspgwcmdkfbvjzxq",
        "oeiauyrlhntspgwcmdkfbvzxqj",
        "oeiauyrlhntspgwcmdkfbvjqxz",
        "oeiauyrlhntspgwcmdkfbvqxjz",
        "oeiauyrlhntspgwcmdkfbvqxzj",
        "oeiauyrlhntspgwcmdkfbvjqzx",
        "oeiauyrlhntspgwcmdkfbvqjxz",
    };"""

assert old_ords in src
src = src.replace(old_ords, ords_cpp)

# Expand ths to 35 three-char thresholds (3e3..9e3, 1e4..9e4, 1e5..9e5, 1e6..9e6, 1e7)
old_ths = """    vector<pair<string,int>> ths = {
        {"1e7",10000000}, {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000}
    };"""

new_ths = """    vector<pair<string,int>> ths = {
        {"1e7",10000000}, {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000},
        {"9e4",90000}, {"8e4",80000}, {"7e4",70000}, {"6e4",60000}, {"5e4",50000},
        {"4e4",40000}, {"3e4",30000}, {"2e4",20000}, {"1e4",10000},
        {"9e3",9000}, {"8e3",8000}, {"7e3",7000}, {"6e3",6000}, {"5e3",5000}, {"4e3",4000}, {"3e3",3000}
    };"""

assert old_ths in src
src = src.replace(old_ths, new_ths)

# Focus strictly on ultra-low-cost perturbations (dc < 0.35 B, cap 500 per alphabet -> 55 * 500 * 35 ≈ 960,000 encodings!)
src = src.replace("if (dc < 0.55) singles", "if (dc < 0.35) singles")
src = src.replace("if (dc < 0.60) perts.push_back({dc, {singles[i].second, singles[j].second}});",
                  "if (dc < 0.38) perts.push_back({dc, {singles[i].second, singles[j].second}});")
src = src.replace("if (dc < 0.60) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});",
                  "if (dc < 0.38) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});")
src = src.replace("if (dc < 0.55) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[l].second}});",
                  "if (dc < 0.36) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[l].second}});")
src = src.replace("size_t maxP = min(perts.size(), (size_t)3000);",
                  "size_t maxP = min(perts.size(), (size_t)500);")
src = src.replace("(x19=%zu)", "(x35=%zu)")
src = src.replace('laser_best_', 'hunt_best_')

with open("enc142_hunt1866.cpp", "w") as f:
    f.write(src)
