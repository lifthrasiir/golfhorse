with open("enc142_ultra1864.cpp") as f:
    src = f.read()

# Generate 40 high-quality alphabets by swapping near-adjacent letters in the two best alphabets
base1 = "oeiauyrlhntspgwcmdkfbvjxzq"
base2 = "oeiauyrlhntspwgcmdkfbvjxzq"
cands = [base1, base2]
for base in [base1, base2]:
    for i, j in [(0,1),(1,2),(2,3),(3,4),(4,5),(6,7),(7,8),(8,9),(9,10),(10,11),(11,12),(12,13),(13,14),(14,15),(15,16),(16,17),(17,18),(18,19),(19,20),(20,21),(21,22),(22,23),(23,24),(24,25),(21,23),(22,24),(23,25)]:
        a = list(base)
        a[i], a[j] = a[j], a[i]
        s = "".join(a)
        if s not in cands:
            cands.append(s)

# Pair each with [3,1,2,5]
cfgs_code = "    vector<pair<string, array<int,4>>> cfgs = {\n" + "".join(f'        {{"{o}", {{3,1,2,5}}}},\n' for o in cands) + "    };"

import re
src = re.sub(r"    vector<pair<string, array<int,4>>> cfgs = \{.*?\};", cfgs_code, src, flags=re.S)

# Sweet-spot thresholds where D=1476 has maximum Rfin (100k .. 1.5M)!
old_ths = """    vector<pair<string,int>> ths = {
        {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000},
        {"9e4",90000}, {"8e4",80000}, {"7e4",70000}, {"6e4",60000}, {"5e4",50000},
        {"4e4",40000}, {"3e4",30000}
    };"""

new_ths = """    vector<pair<string,int>> ths = {
        {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000},
        {"9e4",90000}, {"8e4",80000}, {"7e4",70000}, {"6e4",60000}, {"5e4",50000}
    };"""
assert old_ths in src
src = src.replace(old_ths, new_ths)

# Keep only ultra-low-bc alphabets (<= 1454.58 B) and low-dc perturbations (<= 0.65)
src = src.replace("if (bc / lg142 > 1454.90) continue;", "if (bc / lg142 > 1454.58) continue;")
src = src.replace("if (dc < 0.85) perts.push_back", "if (dc < 0.68) perts.push_back")
src = src.replace("if (dc < 0.80) perts.push_back", "if (dc < 0.65) perts.push_back")
src = src.replace("if (dc < 0.75) perts.push_back", "if (dc < 0.62) perts.push_back")
src = src.replace("if (dc < 0.82) perts.push_back", "if (dc < 0.60) perts.push_back")
src = src.replace("if (elapsed > 150.0) break;", "if (elapsed > 115.0) break;")
src = src.replace("count() > 150.0)", "count() > 115.0)")

with open("enc142_strike1864.cpp", "w") as f:
    f.write(src)
