with open("enc142_smash1865.cpp") as f:
    src = f.read()

# Use 24 top alphabets (all permutations of last 5 letters on top 2 prefixes + 8 more top prefixes)
old_ords = """    vector<string> ords = {
        "oeiauyrlhntspgwcmdkfbvjxzq",
        "oeiauyrlhntspgwcmdkfbvjxqz",
        "oeiauyrlhntspgwcmdkfbvzxjq",
        "oeiauyrlhntspgwcmdkfbvjzxq",
    };"""

new_ords = """    vector<string> ords = {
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
        "oeiauyrlhntspgwcmdkfbvjzqx",
        "oeiauyrlhntspgwcmdkfbvxzjq",
        "oeiauyrlhntspgwcmdkfbvxzqj",
        "oeiauyrlhntspgwcmdkfbvxjzg", // wait skip typo
    };"""

# Generate clean list in python!
import itertools
prefixes = [
    "oeiauyrlhntspgwcmdkfb",
    "oeiauyrlhntsgpwcmdkfb",
    "oeiayurlhntspgwcmdkfb",
    "oeiauyrlhntpsgwcmdkfb",
    "oeiauyrlnhtspgwcmdkfb",
    "oeiuayrlhntspgwcmdkfb",
]
tails = ["vjxzq", "vjxqz", "vzxjq", "vjzxq", "vzxqj", "vjqxz", "vqxjz", "vqxzj", "vjqzx", "vqjxz", "vjzqx", "vxzjq"]
ords_list = [p + t for p in prefixes for t in tails]
new_ords = "    vector<string> ords = {\n" + "".join(f'        "{o}",\n' for o in ords_list) + "    };"

assert old_ords in src
src = src.replace(old_ords, new_ords)

# Expand dc slightly to 0.72 so we get ~1500 perts per alphabet -> ~50,000 encodings/alphabet
src = src.replace("if (dc < 0.65) perts.push_back", "if (dc < 0.72) perts.push_back")
src = src.replace("if (dc < 0.60) perts.push_back", "if (dc < 0.68) perts.push_back")
src = src.replace("if (dc < 0.55) perts.push_back", "if (dc < 0.65) perts.push_back")
src = src.replace("if (elapsed > 95.0) break;", "if (elapsed > 110.0) break;")
src = src.replace("count() > 95.0)", "count() > 110.0)")

with open("enc142_go1865.cpp", "w") as f:
    f.write(src)
