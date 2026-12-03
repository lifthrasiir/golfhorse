with open("enc142_go1864.cpp") as f:
    src = f.read()

# Replace ords with top 10 ultra-low-bc alphabets around oeiauyrlhntspwgcmdkfbvjxzq
import re
ords_list = [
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
]
new_ords = "    vector<string> ords = {\n" + "".join(f'        "{o}",\n' for o in ords_list) + "    };"
src = re.sub(r"    vector<string> ords = \{.*?\};", new_ords, src, flags=re.S)

# Generate ~4,000-6,000 perturbations per ultra-low-bc alphabet
src = src.replace("if (dc < 0.60) singles.push_back", "if (dc < 0.75) singles.push_back")
src = src.replace("if (dc < 0.72) perts.push_back", "if (dc < 0.85) perts.push_back")
src = src.replace("if (dc < 0.68) perts.push_back", "if (dc < 0.80) perts.push_back")
src = src.replace("if (dc < 0.65) perts.push_back", "if (dc < 0.75) perts.push_back")
src = src.replace("size_t maxP = min(perts.size(), (size_t)12000);", "size_t maxP = min(perts.size(), (size_t)4500);")

with open("enc142_laser1864.cpp", "w") as f:
    f.write(src)
