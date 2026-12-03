with open("enc142_div8.cpp") as f:
    src = f.read()

old_block = """    while (tail_r < nr && Rd != floor(Rd)) {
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

new_block = """    while (tail_r < nr && (Rd != floor(Rd) || frac_L != 0.0)) {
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
    uint32_t R = (uint32_t)Rd;"""

assert old_block in src
src = src.replace(old_block, new_block)
with open("enc142_div8.cpp", "w") as f:
    f.write(src)
