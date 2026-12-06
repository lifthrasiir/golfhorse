// value of the 10th element (X9): mutate each context to also key on it, and try adding simple contexts with it
#include "core.h"
int main(int argc, char** argv) {
    if (getenv("NTH")) NTH = atoi(getenv("NTH"));
    load_words(); string Y; State st = load_state(argv[1], Y); build_decisions(Y);
    double base = eval_state(st); printf("base %.4f\n", base);
    int n = st.codes.size();
    vector<State> cs; vector<string> nm;
    for (int j = 0; j < n; j++) { State s = st; s.codes[j] += 19683; cs.push_back(s); nm.push_back("mut j=" + to_string(j) + " " + to_string(st.codes[j])); }
    for (int add : {19683, 19683 + 1, 19683 + 3*3*3*3*3*3, 19683 + 1 + 729, 19683 + 2187, 19683 + 1 + 2187, 19683 + 2, 19683 + 243, 19683 + 1 + 243})
        for (int z : {50, 72, 95}) { State s = st; s.codes.push_back(add); s.Z.push_back(z); cs.push_back(s); nm.push_back("add " + to_string(add) + " z" + to_string(z)); }
    vector<double> r(cs.size());
    run_par(cs.size(), [&](int k) { r[k] = eval_state(cs[k], false) - base; });
    for (size_t k = 0; k < cs.size(); k++) printf("%s: %+.3f (tp %+d)\n", nm[k].c_str(), r[k], cs[k].tp() - st.tp());
}
