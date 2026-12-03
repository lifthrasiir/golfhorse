with open("enc142_laser.cpp") as f:
    src = f.read()

# Expand alphabet list to 25 ultra-low-cost alphabets (all <= 1455.10 B!) + increase perts cap to 1500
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

new_ords = """    vector<string> ords = {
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
        "oeiauyrlhntsgpwcmdkfbvjxqz",
        "oeiayurlhntspgwcmdkfbvjxqz",
        "oeiauyrlhntpsgwcmdkfbvjxqz",
        "oeiauyrlnhtspgwcmdkfbvjxqz",
        "oeiauyrlhntsgpwcmdkfvbjxzq",
        "oeiayurlhntspgwcmdkfvbjxzq",
        "oeiauyrlhntspgwcmdkfvbjxqz",
        "oeiauyrlhntspgwmcdkfbvjxzq",
    };"""

assert old_ords in src
src = src.replace(old_ords, new_ords)
src = src.replace("if (dc < 0.55) singles", "if (dc < 0.65) singles")
src = src.replace("if (dc < 0.60) perts.push_back({dc, {singles[i].second, singles[j].second}});",
                  "if (dc < 0.65) perts.push_back({dc, {singles[i].second, singles[j].second}});")
src = src.replace("if (dc < 0.60) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});",
                  "if (dc < 0.65) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});")
src = src.replace("size_t maxP = min(perts.size(), (size_t)3000);",
                  "size_t maxP = min(perts.size(), (size_t)1400);")
src = src.replace('laser_best_', 'final_best_')

with open("enc142_final.cpp", "w") as f:
    f.write(src)
