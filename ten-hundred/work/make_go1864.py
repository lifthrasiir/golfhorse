with open("enc142_go1865.cpp") as f:
    src = f.read()

old_key = 'string ckey = ks + (j >= vlen ? v : v.substr(vlen - j)) + to_string(j);'
new_key = 'string ckey = (j >= vlen ? v : v.substr(vlen - j)) + to_string(j) + ks;'
assert old_key in src
src = src.replace(old_key, new_key)

old_u = "u + (l < 7 ? '1' : '0')"
new_u = "u + (l > 6 ? '1' : '0')"
assert old_u in src
src = src.replace(old_u, new_u)

assert "c=@K+v.slice(-j)+j" in src
src = src.replace("c=@K+v.slice(-j)+j", "c=v.slice(-j)+j+@K")
assert "l<7" in src
src = src.replace("l<7", "l>6")

src = src.replace("int global_best_payload = 1472;", "int global_best_payload = 1471;")
src = src.replace("if (gb_chk <= 1471) continue;", "if (gb_chk <= 1470) continue;")
src = src.replace("if (bc / lg142 > 1455.25) continue;", "if (bc / lg142 > 1454.90) continue;")
src = src.replace("if (elapsed > 110.0) break;", "if (elapsed > 130.0) break;")
src = src.replace("count() > 110.0)", "count() > 130.0)")

with open("enc142_go1864.cpp", "w") as f:
    f.write(src)
