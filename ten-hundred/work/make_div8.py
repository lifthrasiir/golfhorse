with open("enc142_fused.cpp") as f:
    src = f.read()

# 1. Replace R>>=3 with R/=8 in levStr
src = src.replace('string levStr = ".6-(X-(X%=R>>=3))/R/7";', 'string levStr = ".6-(X-(X%=R/=8))/R/7";')

# 2. Allow payload 1472 to be saved immediately (1472 + 394 = 1866!) and keep hunting for <= 1471 (<= 1865!)
src = src.replace('int global_best_payload = 1472;', 'int global_best_payload = 1473;')
src = src.replace('best_fused_', 'best_div8_')

# 3. Update head_evs loop to track exact double R and double frac_L for R /= 8
old_head = """    uint32_t R = 2;
    uint64_t L_hi = 0;

    const Event* evp = td.head_evs.data();
    int nev = td.head_evs.size();
    const uint8_t* bits = td.tail_bits.data();
    const double* itp1 = inv_tp1.data();
    const double* tp1p = tp1.data();

    for (int ei = 0; ei < nev; ei++) {
        uint8_t ty = evp[ei].type;
        if (ty == 0) {
            if ((int)R < TH) {
                int cnt = evp[ei].arg;
                do {
                    uint64_t nR = (uint64_t)R * B;
                    if (nR >= (1ULL << 31)) return res;
                    R = (uint32_t)nR;
                    dg[D++] = 0;
                } while (--cnt > 0 && (int)R < TH);
            }
        } else if (ty == 2) {
            int ridx = evp[ei].arg;
            uint32_t y = exact_div ? (uint32_t)(R / tp1p[ridx]) : (uint32_t)(R * itp1[ridx]);
            if (y < 1 || y >= R) return res;
            if (bits[ridx]) R = y;
            else { R -= y; add_carry(dg, D, y, L_hi); }
        } else {
            R >>= 3; if (R < 1) return res;
            add_carry(dg, D, (uint64_t)q[evp[ei].arg] * R, L_hi);
        }
    }"""

new_head = """    double Rd = 2.0;
    double frac_L = 0.0;
    uint64_t L_hi = 0;

    const Event* evp = td.head_evs.data();
    int nev = td.head_evs.size();
    const uint8_t* bits = td.tail_bits.data();
    const double* itp1 = inv_tp1.data();
    const double* tp1p = tp1.data();

    for (int ei = 0; ei < nev; ei++) {
        uint8_t ty = evp[ei].type;
        if (ty == 0) {
            if (Rd < TH) {
                int cnt = evp[ei].arg;
                do {
                    double nR = Rd * B;
                    if (nR >= 2147483648.0) return res;
                    Rd = nR;
                    double nf = frac_L * B;
                    uint64_t c = (uint64_t)floor(nf);
                    frac_L = nf - c;
                    dg[D++] = 0;
                    if (c) add_carry(dg, D, c, L_hi);
                } while (--cnt > 0 && Rd < TH);
            }
        } else if (ty == 2) {
            int ridx = evp[ei].arg;
            uint32_t y = exact_div ? (uint32_t)(Rd / tp1p[ridx]) : (uint32_t)(Rd * itp1[ridx]);
            if (y < 1 || (double)y >= Rd) return res;
            if (bits[ridx]) Rd = (double)y;
            else { Rd -= (double)y; add_carry(dg, D, y, L_hi); }
        } else {
            Rd /= 8.0; if (Rd < 1.0) return res;
            double add = (double)q[evp[ei].arg] * Rd;
            uint64_t iadd = (uint64_t)floor(add);
            frac_L += (add - (double)iadd);
            if (frac_L >= 1.0) { iadd++; frac_L -= 1.0; }
            if (iadd) add_carry(dg, D, iadd, L_hi);
        }
    }
    // Note: if Rd has a fractional part when entering tail, handle until first b==1
    int tail_r = td.tail_start_row;
    int nr = td.rows.size();
    while (tail_r < nr && Rd != floor(Rd)) {
        if (Rd < TH) {
            int cnt = 8;
            do {
                double nR = Rd * B;
                if (nR >= 2147483648.0) return res;
                Rd = nR;
                double nf = frac_L * B;
                uint64_t c = (uint64_t)floor(nf);
                frac_L = nf - c;
                dg[D++] = 0;
                if (c) add_carry(dg, D, c, L_hi);
            } while (--cnt > 0 && Rd < TH);
        }
        uint32_t y = exact_div ? (uint32_t)(Rd / tp1p[tail_r]) : (uint32_t)(Rd * itp1[tail_r]);
        if (y < 1 || (double)y >= Rd) return res;
        if (bits[tail_r]) Rd = (double)y;
        else { Rd -= (double)y; add_carry(dg, D, y, L_hi); }
        tail_r++;
    }
    // If frac_L > 0, propagate frac_L through remaining renorms or round dg up by 1 and shrink R by 1?
    // Better: keep exact frac_L? Since Rd is now integer, frac_L only shifts [L, L+R) by frac_L in (0,1).
    // Rounding L up to ceil(L) = dg+1 and shrinking R by 1 (safe inner sub-interval!) is exact for ANY number of renorms!
    uint32_t R = (uint32_t)Rd;
    if (frac_L > 1e-12) {
        if (R <= 1) return res;
        add_carry(dg, D, 1, L_hi);
        R -= 1;
    }"""

assert old_head in src
src = src.replace(old_head, new_head)
src = src.replace("int nr = td.rows.size();\n    if (!exact_div) {\n        for (int r = td.tail_start_row; r < nr; r++)",
                  "if (!exact_div) {\n        for (int r = tail_r; r < nr; r++)")
src = src.replace("for (int r = td.tail_start_row; r < nr; r++) {",
                  "for (int r = tail_r; r < nr; r++) {")

# Stop after 5 seconds for quick test!
src = src.replace("if (ai < 8", "if (ai < 2")

with open("enc142_div8.cpp", "w") as f:
    f.write(src)
print("Wrote enc142_div8.cpp")
