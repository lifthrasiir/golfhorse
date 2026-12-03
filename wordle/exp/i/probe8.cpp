#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
#include <array>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <thread>
#include <atomic>
using namespace std;

static const int POW3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};
static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, ci, b; };
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions(const string& Y, int cls_k = 6, int pad_vc = 1) {
    // pad_vc: 1 = space (vowel), 0 = '$' (consonant), 2 = distinct 3rd class!
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.el_ex[0] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[0] = (q < 0 ? 1 : (yidx[q] < cls_k ? 1 : 0));
            dec.el_ex[1] = k; dec.el_vc[1] = 1;
            dec.el_ex[2] = d; dec.el_vc[2] = (d < 4 ? 1 : 0);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[3+p] = 26; dec.el_vc[3+p] = pad_vc; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[3+p] = yidx[ch]; dec.el_vc[3+p] = (yidx[ch] < cls_k ? 1 : 0); }
            }
            dec.el_ex[7] = ci; dec.el_vc[7] = (ci < cls_k ? 1 : 0);
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };
Col build_col(int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = (dig[j] == 0) ? d.el_ex[j] : (dig[j] == 1 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

struct Formula {
    string name;
    int code_delta; // vs 2**(1-z%11) & .9**z*227
    function<double(int)> fnI;
    function<double(int)> fnA1;
};

double eval_f(const vector<Col>& cols, const vector<int>& Z, double lr, double w0d, const Formula& F, int add_mode = 0, double flr_mul = 4.0) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0);
    double I[64], A1[64], W0[64];
    for (int j = 0; j < n; j++) { I[j] = F.fnI(Z[j]); A1[j] = F.fnA1(Z[j]); W0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double wf[52][64]; if (add_mode > 0) memset(wf, 0, sizeof(wf));
    double lg[64]; int ix[64];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        int fk = (add_mode == 1) ? d.ci : (d.k0 * 26 + d.ci);
        double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            logt += (wts[sk][j] + (add_mode > 0 ? wf[fk][j] : 0.0)) * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p) / lr, fer = (b - p) / (lr * flr_mul);
        for (int j = 0; j < n; j++) {
            wts[sk][j] -= er * lg[j];
            if (add_mode > 0) wf[fk][j] -= fer * lg[j];
            cnt[j][ix[j] + b]++;
        }
    }
    return nats / log(2.0) / log2(144.0);
}

vector<int> parse_arr(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find('[', p) + 1; auto q = s.find(']', p);
    string sub = s.substr(p, q - p); vector<int> out; size_t i = 0;
    while (i < sub.size()) {
        while (i < sub.size() && !isdigit(sub[i]) && sub[i] != '-') i++;
        if (i >= sub.size()) break; size_t j = i;
        while (j < sub.size() && (isdigit(sub[j]) || sub[j] == '-')) j++;
        out.push_back(stoi(sub.substr(i, j - i))); i = j;
    }
    return out;
}
double parse_num(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; return stod(s.substr(p));
}
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}

int main(int argc, char** argv) {
    string st_path = argc > 1 ? argv[1] : "wordle/exp/i/st_m0.json";
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf(st_path); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    string Y = parse_str(js, "Y");
    double lr = parse_num(js, "lr"), w0d = parse_num(js, "w0d");

    Formula F0 = {"2**(1-z%11) & .9**z*227", 0, [](int z){ return pow(2.0, 1.0 - z%11); }, [](int z){ return pow(0.9, z) * 227.0; }};

    // 1. Test pad_vc & cls_k
    cout << "=== 1. Pad & Vowel-count K ===" << endl;
    for (int pad_vc : {1, 0, 2}) {
        build_decisions(Y, 6, pad_vc);
        vector<Col> cols; for (int c : codes) cols.push_back(build_col(c));
        cout << "  pad_vc=" << pad_vc << " -> " << fixed << setprecision(3) << eval_f(cols, Z, lr, w0d, F0) << endl;
    }
    for (int ck : {4, 5, 6, 7, 8}) {
        build_decisions(Y, ck, 1);
        vector<Col> cols; for (int c : codes) cols.push_back(build_col(c));
        cout << "  cls_k=" << ck << " -> " << eval_f(cols, Z, lr, w0d, F0) << endl;
    }

    // 2. Test flr_mul = 3, 4, 5, 6, 8 for add=c and add=!k+c
    build_decisions(Y, 6, 1);
    vector<Col> cols; for (int c : codes) cols.push_back(build_col(c));
    double b0 = eval_f(cols, Z, lr, w0d, F0);
    cout << "\n=== 2. Additive fine weights flr sweep (base=" << b0 << ") ===" << endl;
    for (int am : {1, 2}) {
        for (double fm : {2.5, 3.0, 4.0, 5.0, 6.0, 8.0}) {
            double v = eval_f(cols, Z, lr, w0d, F0, am, fm);
            cout << "  am=" << am << " fm=" << fm << " -> " << v << " (delta " << (v - b0) << ")" << endl;
        }
    }

    // 3. Test shorter/finer I & A1 formulas (remap Z to closest (I, A1) first, then 1 pass coordinate descent!)
    cout << "\n=== 3. Shorter / Finer I & A1 Formulas ===" << endl;
    vector<Formula> forms = {
        F0,
        {"2**(1-z%8) & .9**z*227", -1, [](int z){ return pow(2.0, 1.0 - z%8); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {"2**(1-z%9) & .9**z*227", -1, [](int z){ return pow(2.0, 1.0 - z%9); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {"2**(1-z%7) & .9**z*227", -1, [](int z){ return pow(2.0, 1.0 - z%7); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {"2**(-z%9) & .9**z*227", -2, [](int z){ return pow(2.0, -(z%9)); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {"2**(-z%8) & .9**z*227", -2, [](int z){ return pow(2.0, -(z%8)); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {"2**(-z%7) & .9**z*227", -2, [](int z){ return pow(2.0, -(z%7)); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {"2**(1-z%8) & .9**z*99", -2, [](int z){ return pow(2.0, 1.0 - z%8); }, [](int z){ return pow(0.9, z) * 99.0; }},
        {"2**(-z%8) & .9**z*99", -3, [](int z){ return pow(2.0, -(z%8)); }, [](int z){ return pow(0.9, z) * 99.0; }},
        {".6**(z%9) & .9**z*227", -2, [](int z){ return pow(0.6, z%9); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {".5**(z%8) & .9**z*227", -2, [](int z){ return pow(0.5, z%8); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {".5**(z%9) & .9**z*227", -2, [](int z){ return pow(0.5, z%9); }, [](int z){ return pow(0.9, z) * 227.0; }},
        {".6**(z%9-2) & .9**z*227", 0, [](int z){ return pow(0.6, z%9 - 2); }, [](int z){ return pow(0.9, z) * 227.0; }},
    };
    vector<int> valid_Z; for (int z = 0; z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);
    for (const auto& fm : forms) {
        // Remap each Z[j] to closest log(I), log(A1)
        vector<int> Z2 = Z;
        for (size_t j = 0; j < Z.size(); j++) {
            double ti = log(F0.fnI(Z[j])), ta = log(F0.fnA1(Z[j]));
            double bd = 1e18; int bz = Z[j];
            for (int z : valid_Z) {
                double d = pow(log(fm.fnI(z)) - ti, 2) + pow(log(fm.fnA1(z)) - ta, 2);
                if (d < bd) { bd = d; bz = z; }
            }
            Z2[j] = bz;
        }
        double v = eval_f(cols, Z2, lr, w0d, fm);
        cout << "  " << setw(26) << left << fm.name << " code_d=" << setw(2) << fm.code_delta
             << " data=" << fixed << setprecision(3) << v << " net_d=" << (v - b0 + fm.code_delta) << endl;
    }
    return 0;
}
