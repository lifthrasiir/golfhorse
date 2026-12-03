with open("enc142_ri1.cpp") as f:
    src = f.read()

src = src.replace(
'''    vector<pair<string, array<int,4>>> ordArrs = {
        {"[2,t=1,3,5]", {2,1,3,5}},
        {"[t=1,2,3,5]", {1,2,3,5}},
    };''',
'''    vector<pair<string, array<int,4>>> ordArrs = {
        {"[5,t=1,3,2]", {5,1,3,2}},
        {"[5,2,3,t=1]", {5,2,3,1}},
    };'''
)

# Lock q[0..5] = [3, 4, 7, 1, 0, 3] for [5,1,3,2] and [3, 4, 7, 1, 0, 2] for [5,2,3,1]!
src = src.replace(
'''            q[0] = 3; q[1] = 4; q[2] = 7; q[3] = 1;
            double bc = calc_bits(q);
            for (int pass = 0; pass < 5; pass++) {
                bool imp = false;
                for (int k = 4; k < nk; k++) {''',
'''            q[0] = 3; q[1] = 4; q[2] = 7; q[3] = 1; q[4] = 0; q[5] = (orders[1] == 1 ? 3 : 2);
            double bc = calc_bits(q);
            for (int pass = 0; pass < 5; pass++) {
                bool imp = false;
                for (int k = 6; k < nk; k++) {'''
)
src = src.replace('for (int a = 4; a < nk; a++)', 'for (int a = 6; a < nk; a++)')
src = src.replace('for (int k = 4; k < nk; k++) {', 'for (int k = 6; k < nk; k++) {')
src = src.replace('int global_best_payload = 1472;', 'int global_best_payload = 1473;')
src = src.replace('ri1_best_', 'ri1_win_')

with open("enc142_ri1_win.cpp", "w") as f:
    f.write(src)
