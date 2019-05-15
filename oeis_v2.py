# 20190515 "a000040" 9066B
# http://golf.horse/oeis/a000040-UhMA0bFP2dCdAbaP4aL5NvprvGo6Oact5xBZZ21G9uQ

import re
from lib_v1 import *

with open('oeis.txt', encoding='utf-8') as f:
    seqlist = [list(map(int, s.split(','))) for s in f.read().rstrip('\r\n').splitlines()]

#seqlist = seqlist[:8]

# 0..endcode-1: add a new entry 0..endcode-1
# endcode: signals the end of sequence
# endcode+1..127: add a new entry -(127-endcode)..-1
# 128..255: append 7 more bits to previous
#
# if c >= 128 occurs at the first byte, it is a formula indicator;
# (c - 128) entries will be evaluted with the following formula ending at zero byte.
# the formula is `eval`ed with n=0 thru n=c-129. it has a full access to the environment,
# so the recurrence can be done with s[n-1], s[n-2] etc.; x is reserved for the scratch.

FORMULAE = [ # (prefix, replacement formula)
    # 1. 001478 -n from -1
    ([-1,-2,-3,-4], '~n'),
    # 2. 001489 -n from 0
    ([0,-1,-2,-3], '-n'),
    # 3. 000004 0
    ([0,0,0,0], '0'),
    # 4. 004526 floor(n/2)
    ([0,0,1,1,2,2], 'n>>1'),
    # 5. 002620 floor(n^2/4)
    ([0,0,1,2,4,6,9], 'n*n>>2'),
    # 6. 001057 interleaved 0 -1 -2... & 1 2 3...
    ([0,1,-1,2,-2], '-(n%2?~n:n)>>1'),
    # 7. 000035 0 1 0 1...
    ([0,1,0,1,0,1], 'n%2'),
    # 8. 010060 parity from 0
    ([0,1,1,0,1,0,0,1], 'P(n)%2'),
    # 9. 000014 series-reduced trees
    ([0,1,1,0,1,1,2], ''),
    # 10. 001221 # distinct primes dividing n
    ([0,1,1,1,1,2,1,1,1,2], ''),
    # 11. 000001 # groups of order n
    ([0,1,1,1,2,1,2,1], ''),
    # 12. 074206 # ordered factorizations of n
    ([0,1,1,1,2,1,3,1,4], ''),
    # 13. 104725 # complementing systems of subsets of {0..n-1}
    ([0,1,1,1,2,1,3,1,5], ''),
    # 14. 001190 # unlabeled binary rooted trees w/ n endpoints 
    ([0,1,1,1,2,3,6], ''),
    # 15. 001222 # prime divisors w/ multiplicity
    ([0,1,1,2,1,2,1], ''),
    # 16. 000120 popcount from 0
    ([0,1,1,2,1,2,2], 'P(n)'),
    # 17. 002487 [0, 1, even -> a(n/2); odd -> a((n-1)/2) + a((n+1)/2)]
    ([0,1,1,2,1,3,2], 'n<2?n:n%2?s[n>>1]+s[n+2>>1]:s[n>>1]'),
    # 18. 000045 fibonacci 0 1 1 2...
    ([0,1,1,2,3,5,8], 'n<2?n:s[n-1]+s[n-2]'),
    # 19. 000081 # unlabeled rooted trees w/ n nodes
    ([0,1,1,2,4,9,20,48], ''),
    # 20. 001065 sum of divisors < itself
    ([0,1,1,3,1,6,1,7], 'S(n+1)-n-1'),
    # 21. 002530 cont frac of sqrt(3)
    ([0,1,1,3,4,11,15], 'n<4?n-(n==2):4*s[n-2]-s[n-4]'),
    # 22. 001045 [0, 1, a(n-1) + 2a(n-2)]
    ([0,1,1,3,5,11,21], 'n<2?n:s[n-1]+2*s[n-2]'),
    # 23. 000311 # total partitions of n
    ([0,1,1,4,26,236,2752], ''),
    # 24. 002275 repunit
    ([0,1,11,111,1111], 'n&&10n**B(n)/9n'),
    # 25. 000583 n^4
    ([0,1,16,81], 'n*n*n*n'),
    # 26. 005811 # ones in gray code of n
    ([0,1,2,1,2,3,2,1], 'n&&s[n>>1]+(s[n>>1]+n)%2'),
    # 27. 000720 # primes <= n
    ([0,1,2,2,3,3,4,4], 'n&&s[n-1]+I(n+1)'),
    # 28. 001477 0 1 2 3...
    ([0,1,2,3,4,5,6,7,8,9,10], 'n'),
    # 29. 002113 palindromes in base 10
    ([0,1,2,3,4,5,6,7,8,9,11], 'n<10?n:n<19?n*11-99:(n-9)*10.1|0'),
    # 30. 001481 x^2 + y^2
    ([0,1,2,4,5,8,9,10], ''),
    # 31. 000129 [0, 1, 2a(n-1) + a(n-2)]
    ([0,1,2,5,12,29], 'n<2?n:s[n-1]+s[n-1]+s[n-2]'),
    # 32. 003136 x^2 + xy + y^2
    ([0,1,3,4,7,9,12,13], ''),
    # 33. 000217 triangular
    ([0,1,3,6,10,15,21], 'n*-~n>>1'),
    # 34. 000225 2^n-1
    ([0,1,3,7,15,31,63], '2**n-1'),
    # 35. 001906 fibonacci(2n)
    ([0,1,3,8,21,55,144], 'n<2?n:3*s[n-1]-s[n-2]'),
    # 36. 000292 tetrahedral
    ([0,1,4,10,20,35,56], 'n*-~n*(n+2)/6'),
    # 37. 000290 squares
    ([0,1,4,9,16,25,36], 'n*n'),
    # 38. 000326 pentagonal
    ([0,1,5,12,22,35,51], 'n*(3*n-1)>>1'),
    # 39. 000330 square pyramidal
    ([0,1,5,14,30,55,91], 'n*-~n*(2*n+1)/6'),
    # 40. 000578 n^3
    ([0,1,8,27,64,125], 'n*n*n'),
    # 41. 005843 0 2 4 6...
    ([0,2,4,6,8,10,12], 'n*2'),
    # 42. 002378 oblong
    ([0,2,6,12,20,30], 'n*-~n'),
    # 43. 001969 popcount even
    ([0,3,5,6,9,10,12,15], 'R(n=>~P(n)%2)'),
    # 44. 008683 mobius
    ([1,-1,-1,0,-1,1,-1], ''),
    # 45. 027641 bernoulli numerator
    ([1,-1,1,0,-1,0,1,0], ''),
    # 46. 008275 stirling numbers of first kind, s(1,1)=1; s(n,1)=s(1,k)=0; s(n,k)=s(n-1,k-1)-(n-1)*s(n-1,k)
    ([1,-1,1,2,-3,1,-6,11], 'T(n)-N?(T(n)&&s[n-N-1])-N*s[n-N]:1'),
    # 47. 000594 ramanujan tau
    ([1,-24,252,-1472,4830], ''),
    # 48. 000007 0^n
    ([1,0,0,0,0], '+!n'),
    # 49. 049310 chebyshev's polynomial coeffs
    ([1,0,1,-1,0,1,0,-2], ''),
    # 50. 000166 derangements
    ([1,0,1,2,9,44,265,1854], 'n?B(n)*s[n-1]+B(1-n%2*2):1n'),
    # 51. 002654 # ways to write n as x^2 or x^2 + y^2 (order matters)
    ([1,1,0,1,2,0,0,1], ''),
    # 52. 000161 # partitions as x^2 + y^2
    ([1,1,1,0,1,1,0,0], ''),
    # 53. 000012 1 1 1 1...
    ([1,1,1,1,1,1], '1'),
    # 54. 007318 binomial/combination coeffs
    ([1,1,1,1,2,1,1,3], 'T(n)%N?s[n-N-1]+s[n-N]:1'),
    # 55. 008279 permutation coeffs
    ([1,1,1,1,2,2,1,3], 'T(n)?N*s[n-N-1]:1'),
    # 56. 000048 # n-bead necklaces w/ 2 colors
    ([1,1,1,1,2,3,5,9,16], ''),
    # 57. 000602 # unlabeled rooted trees w/ n nodes and degrees <= 4
    ([1,1,1,1,2,3,5,9,18], ''),
    # 58. 000055 # trees w/ n unlabeled nodes
    ([1,1,1,1,2,3,6,11], ''),
    # 59. 006966 # lattices w/ n unlabeled nodes
    ([1,1,1,1,2,5,15,53], ''),
    # 60. 008277 stirling numbers of second kind, s(1,1)=1; s(n,1)=s(1,k)=0; s(n,k)=s(n-1,k-1)+k*s(n-1,k)
    ([1,1,1,1,3,1,1,7], '(x=T(n))%N?s[n-N-1]+-~x*s[n-N]:1'),
    # 61. 008292 eulerian numbers, t(1,1)=1; t(n,k)=k*t(n-1,k)+(n-k+1)*t(n-1,k-1)
    ([1,1,1,1,4,1,1,11], '(x=T(n))%N?(N-x+1)*s[n-N-1]+-~x*s[n-N]:1'),
    # 62. 000688 # abelian groups of order n
    ([1,1,1,2,1,1,1,3], ''),
    # 63. 001055 mult. partition func.
    ([1,1,1,2,1,2,1,3], ''),
    # 64. 038566 canonical bijection of rationals <= 1 (num.) ~= 020652
    ([1,1,1,2,1,3,1,2], ''),
    # 65. 002033 # perfect partitions of n
    ([1,1,1,2,1,3,1,4], ''),
    # 66. 000009 # partitions of n into distinct parts; coeffs of prod x=1..inf {1 + x^m}
    ([1,1,1,2,2,3,4,5], ''),
    # 67. 002572 # partitions of 1 into 2^-k
    ([1,1,1,2,3,5,9,16], ''),
    # 68. 002083 [1, even -> 2a(n-1); odd -> 2a(n-1) - a((n-1)/2)]
    ([1,1,1,2,3,6,11,22], 'n<2?1:2*s[n-1]-(n%2?0:s[n-2>>1])'),
    # 69. 000105 # free polyominos
    ([1,1,1,2,5,12,35,108], ''),
    # 70. 000109 # simplical polyhedra w/ n nodes
    ([1,1,1,2,5,14,50,233], ''),
    # 71. 000111 up/down
    ([1,1,1,2,5,16,61,272], ''),
    # 72. 003094 # unlabeled connected planar simple graphs w/ n nodes
    ([1,1,1,2,6,20,99,646], ''),
    # 73. 001349 # connected graphs w/ n nodes
    ([1,1,1,2,6,21,112,853], ''),
    # 74. 000272 [1, n^(n-2)]
    ([1,1,1,3,16,125,1296], 'n<2?1:B(n)**B(n-2)'),
    # 75. 001227 # odd divisors of n
    ([1,1,2,1,2,2,2,1], 'S(n+1,0)-n%2*S(n+1>>1,0)'),
    # 76. 020652 canonical bijection of positive rationals <= 1 (num.) ~= 038566
    ([1,1,2,1,3,1,2,3], ''),
    # 77. 038568 canonical bijection of positive rationals (num.)
    ([1,1,2,1,3,2,3,1], ''),
    # 78. 070939 binary length of n
    ([1,1,2,2,3,3,3,3], 'n<2?1:1+s[n>>1]'),
    # 79. 002322 reduced totient = Carmichael lambda
    ([1,1,2,2,4,2,6,2], ''),
    # 80. 000010 totient
    ([1,1,2,2,4,2,6,4], ''),
    # 81. 000019 # primitive permutation groups of degree n
    ([1,1,2,2,5,4,7,7], ''),
    # 82. 000793 landau's, max LCM of partitions of n
    ([1,1,2,3,4,6,6,12], ''),
    # 83. 000041 # partitions of n
    ([1,1,2,3,5,7,11,15], ''),
    # 84. 001405 binomial(n, floor(n/2)) = binomial(n, ceil(n/2))
    ([1,1,2,3,6,10,20,35], 'n<2?1:(2*s[n-1]+4*~-n*s[n-2])/-~n'),
    # 85. 005230 Stern's
    ([1,1,2,3,6,11,20,40], ''),
    # 86. 006882 double factorial n!!
    ([1,1,2,3,8,15,48], 'n<2?1:n*s[n-2]'), # within bounds
    # 87. 000085 # involutions on n letters
    ([1,1,2,4,10,26,76], 'n<2?1:s[n-1]+~-n*s[n-2]'),
    # 88. 005470 # unlabeled planar simple graphs w/ n nodes
    ([1,1,2,4,11,33,142], ''),
    # 89. 000088 # graphs on n unlabeled nodes
    ([1,1,2,4,11,34,156], ''),
    # 90. 001006 Motzkin's
    ([1,1,2,4,9,21,51], ''),
    # 91. 001519 [1, 1, 3a(n-1) - a(n-2)]
    ([1,1,2,5,13,34,89], 'n<2?1:3*s[n-1]-s[n-2]'),
    # 92. 000108 Catalan
    ([1,1,2,5,14,42,132], 'n?s[n-1]*(4*n-2)/-~n:1'),
    # 93. 000110 Bell
    ([1,1,2,5,15,52,203], ''),
    # 94. 005036 # nonequiv. dissections of polygon to n quadrilaterals
    ([1,1,2,5,16,60,261], ''),
    # 95. 000112 # posets w/ n unlabeled elements
    ([1,1,2,5,16,63,318], ''),
    # 96. 002106 # transitive permutation groups of degree n
    ([1,1,2,5,5,16,7,50], ''),
    # 97. 002531 cont. frac. convergents to sqrt(3) (num.)
    ([1,1,2,5,7,19,26,71], 'n<2?1:n%2*s[n-1]+s[n-1]+s[n-2]'),
    # 98. 003418 LCM of 1..n
    ([1,1,2,6,12,60,60], 'n?s[n-1]*B(I(n)|n<2?n:n&~-n?{9:3,27:3,81:3,25:5,49:7}[n]||1:2):1n'),
    # 99. 000140 Kendall-Mann
    ([1,1,2,6,22,101], ''),
    # 100. 000142 factorial n!
    ([1,1,2,6,24,120], 'n?B(n)*s[n-1]:1n'),
    # 101. 055512 # lattice w/ n labeled elements
    ([1,1,2,6,36,380], ''),
    # 102. 005130 Robbins
    ([1,1,2,7,42,429], ''),
    # 103. 002658 [1, 1, a(n-1) * sum a(0)..a(n-2) + a(n-1) (a(n-1) + 1) / 2]
    ([1,1,2,7,56,2212], 'n<2?1n:s[n-1]*(s[n-1]*2n/s[n-2]+s[n-1]+s[n-2])/2n'),
    # 104. 001003 super-Catalan (generalized parens)
    ([1,1,3,11,45,197], 'n<2?1:((6*n-3)*s[n-1]-(n-2)*s[n-2])/-~n'), # within bounds
    # 105. 000262 # sets of ordered subsets of n elements
    ([1,1,3,13,73,501], 'n<2?1n:B(2*n-1)*s[n-1]-B(~-n*(n-2))*s[n-2]'),
    # 106. 000670 Fubini
    ([1,1,3,13,75,541], ''),
    # 107. 001147 (2n-1)!!
    ([1,1,3,15,105,945], 'n?B(2*n-1)*s[n-1]:1n'),
    # 108. 000273 # directed graphs w/ n nodes
    ([1,1,3,16,218], ''),
    # 109. 001699 # binary trees w/ height n
    ([1,1,3,21,651], ''),
    # 110. 000219 # planar partitions of n
    ([1,1,3,6,13,24,48], ''),
    # 111. 001333 cont. frac. convergents to sqrt(2) (num.)
    ([1,1,3,7,17,41,99], 'n<2?1:2*s[n-1]+s[n-2]'),
    # 112. 002426 central trinomial
    ([1,1,3,7,19,51,141], 'n<2?1:((2*n-1)*s[n-1]+3*~-n*s[n-2])/n'),
    # 113. 000593 sum of odd divisors of n
    ([1,1,4,1,6,4,8,1], 'S(n+1)-n%2*2*S(n+1>>1)'),
    # 114. 000312 n^n
    ([1,1,4,27,256,3125], 'B(n)**B(n)'),
    # 115. 000798 # quasi-orders w/ n labeled elements
    ([1,1,4,29,355,6942], ''),
    # 116. 000364 euler/zig
    ([1,1,5,61,1385], ''),
    # 117. 226898 Hooley's Delta
    ([1,2,1,2,1,2,1,2], ''),
    # 118. 001037 # degree-n irreducible polynomials over GF(2)
    ([1,2,1,2,3,6,9,18], ''),
    # 119. 001511 ruler function ((121)3(121))4((121)3(121))...
    ([1,2,1,3,1,2,1,4], 'n%2?1+s[n>>1]:1'),
    # 120. 038569 canonical bijection of positive rationals (denom.)
    ([1,2,1,3,1,3,2,4], ''),
    # 121. 020653 canonical bijection of positive rationals (denom.)
    ([1,2,1,3,1,4,3,2], ''),
    # 122. 003484 Radon function, a(odd*2^k) = 2^(k%4) + 8 floor(k/4)
    ([1,2,1,4,1,2,1,8], '(x=-~n&~n)<9?x:8+x/16'), # 1:1 2:2 4:4 8:8 16:9 32:10 64:12
    # 123. 000182 tangent/zag
    ([1,2,16,272,7936,353792], ''),
    # 124. 000002 Kolakoski
    ([1,2,2,1,1,2,1,2], ''),
    # 125. 001285 Thue-Morse
    ([1,2,2,1,2,1,1,2], 'n?n%2?3-s[n>>1]:s[n>>1]:1'),
    # 126. 000005 # divisors of n
    ([1,2,2,3,2,4,2,4], 'S(n+1,0)'),
    # 127. 001462 Golomb's: a = [a(1) 1s, a(2) 2s, a(3) 3s ...]
    ([1,2,2,3,3,4,4,4], 'n?1+s[n-s[s[n-1]-1]]:1'),
    # 128. 020639 least prime dividing n, a(1)=1
    ([1,2,3,2,5,2,7,2], 'n?R(x=>-~n%x<1,2):1'),
    # 129. 006530 greatest prime dividing n, a(1)=1
    ([1,2,3,2,5,3,7,2], ''),
    # 130. 038567 canonical bijection of rationals <= 1 (denom.)
    ([1,2,3,3,4,4,5,5], ''),
    # 131. 000027 positive
    ([1,2,3,4,5,6,7,8,9], 'n+1'),
    # 132. 005100 deficient
    ([1,2,3,4,5,7,8,9,10], 'R(n=>S(n)<2*n)'),
    # 133. 000961 primes^k (k>=0)
    ([1,2,3,4,5,7,8,9,11], ''),
    # 134. 000029 # necklaces w/ n beads of 2 colors, allowing turning over
    ([1,2,3,4,6,8,13,18], ''),
    # 135. 000031 # necklaces w/ n beads of 2 colors, no turning over
    ([1,2,3,4,6,8,14,20], ''),
    # 136. 005117 squarefree
    ([1,2,3,5,6,7,10,11], 'R(n=>n%4*(n%9)*(n%25)*(n%49))'), # since n<=113
    # 137. 006894 # planted 3-trees of height < n
    ([1,2,4,11,67,2279], 'n?s[n-1]*(s[n-1]+1n)/2n+1n:1n'),
    # 138. 000123 # binary partitions
    ([1,2,4,6,10,14,20], 'n?s[n-1]+s[n>>1]:1'),
    # 139. 025487 sorted list of 2^a*3^b*5^c... where a>=b>=c>=...
    ([1,2,4,6,8,12,16], ''),
    # 140. 000124 central polygonal
    ([1,2,4,7,11,16,22], 'n*-~n/2+1'),
    # 141. 000069 popcount odd
    ([1,2,4,7,8,11,13], 'R(n=>P(n)%2)'),
    # 142. 000079 2^n
    ([1,2,4,8,16,32,64], '2**n'),
    # 143. 027642 Bernoulli (denom.)
    ([1,2,6,1,30,1,42], ''),
    # 144. 000984 central binomial
    ([1,2,6,20,70,252], 'n?s[n-1]*(4*n-2)/n:1'),
    # 145. 006318 large Schroeder
    ([1,2,6,22,90,394], ''),
    # 146. 002110 primorial
    ([1,2,6,30,210,2310], 'n?s[n-1]*B(' + quote(''.join(map(chr, [1,2,3,5,7,11,13,17,19,23,29,31,37,41,43,47,53,59,61,67]))) + '[C](n)):1n'),
    # 147. 000169 # labeled rooted trees w/ n nodes
    ([1,2,9,64,625,7776], 'B(n+1)**B(n)'),
    # 148. 004011 theta series of D_4 lattice
    ([1,24,24,96,24,144], ''),
    # 149. 001700 binomial(2n+1,n+1)
    ([1,3,10,35,126,462], 'n?s[n-1]*(4*n+2)/-~n:1'),
    # 150. 001615 Dedekind psi
    ([1,3,4,6,6,12,8,12], ''),
    # 151. 000204 Lucas [1, 3, a(n-1) + a(n-2)]
    ([1,3,4,7,11,18,29], 'n?n-1?s[n-1]+s[n-2]:3:1'),
    # 152. 000203 sum of divisors of n
    ([1,3,4,7,6,12,8,15], 'S(n+1)'),
    # 153. 005408 odd
    ([1,3,5,7,9,11,13,15], '2*n+1'),
    # 154. 000959 lucky
    ([1,3,7,9,13,15,21], ''),
    # 155. 000244 3^n
    ([1,3,9,27,81,243], '3**n'), # within bounds
    # 156. 000302 4^n
    ([1,4,16,64,256], '4**n'), # within bounds
    # 157. 004018 theta series of square lattice
    ([1,4,4,0,4,8,0], ''),
    # 158. 018252 nonprimes
    ([1,4,6,8,9,10,12], 'R(n=>n&&!I(n))'),
    # 159. 035099 McKay-Thompson series of class 2B for the monster group
    ([1,40,276,-2048], ''),
    # 160. 001157 sum of squares of divisors
    ([1,5,10,21,26,50], 'S(n+1,2)'),
    # 161. 000521 q-expansion of modular function j
    ([1,744,196884], ''),
    # 162. 005101 abundant
    ([12,18,20,24,30], 'R(n=>S(n)>2*n)'),
    # 163. 000032 lucas, [2, 1, a(n-1) + a(n-2)]
    ([2,1,3,4,7,11,18], 'n<2?2-n:s[n-1]+s[n-2]'),
    # 164. 246655 primes^k (k>0)
    ([2,3,4,5,7,8,9,11], ''),
    # 165. 000040 primes
    ([2,3,5,7,11,13,17], 'R(I)'),
    # 166. 000043 mersenne exponents
    ([2,3,5,7,13,17,19], ''),
    # 167. 000058 [2, a(n)^2 - a(n) + 1]
    ([2,3,7,43,1807], 'n?s[n-1]*s[n-1]-s[n-1]+1n:2n'),
    # 168. 000609 # threshold functions of ~n vars
    ([2,4,14,104,1882], ''),
    # 169. 001113 e
    ([2,7,1,8,2,8,1,8], ''),
    # 170. 005588 # free binary trees w/ height n
    ([2,7,52,2133], ''),
    # 171. 000796 pi
    ([3,1,4,1,5,9,2], ''),
    # 172. 001097 twin primes
    ([3,5,7,11,13,17], 'R(n=>I(n)&&(I(n+2)|I(n-2)))'),
    # 173. 002808 composites
    ([4,6,8,9,10,12], 'R(n=>n>1&&!I(n))'),
    # 174. 001358 semiprimes
    ([4,6,9,10,14,15], 'n?R(n=>!I(n)&&s.every(x=>n%x)):4'),
    # 175. 000396 perfect numbers
    ([6,28,496,8128], '(x=2n**B(' + quote(''.join(map(chr, [1,2,4,6,12,16,18,30,60,88]))) + '[C](n)))*(x+x-1n)'),
    # 176. 001034 orders of non-cyclic simple groups
    ([60,168,360,504], ''),
]

CODEBITS = 8
ENDCODE = 97

def seq_to_codes(seq):
    seq_formula = None
    for prefix, formula, *more in FORMULAE:
        assert (len(seq) >> (CODEBITS-1)) == 0, 'sequence is too long'
        if seq[:len(prefix)] == prefix:
            assert seq_formula is None, 'multiple formula for one sequence %r' % prefix
            seq_formula = formula, *more
    if seq_formula:
        formula, *more = seq_formula
        if formula:
            assert '\0' not in formula, 'formula %r contains null byte' % formula
            return [len(seq) | (1 << (CODEBITS-1))] + list(map(ord, formula)) + [0]

    ret = []
    prev = 0
    MINNUM = -((1 << (CODEBITS - 1)) - 1 - ENDCODE)
    for v in seq:
        prev, v = v, v - prev
        vv = []
        while not (MINNUM <= v < ENDCODE):
            vv.append((1 << (CODEBITS - 1)) | (v & ((1 << (CODEBITS - 1)) - 1)))
            v >>= CODEBITS - 1
        if v < 0:
            vv.append(v + (1 << (CODEBITS - 1)))
        else:
            vv.append(v)
        ret.extend(reversed(vv))
    ret.append(ENDCODE)
    return ret

codes = []
for seq in sorted(map(seq_to_codes, seqlist)): # sorting somehow improves locality
    codes.extend(seq)

model = lambda: charwise_model_v2(CODEBITS)
model = context_model_v1(model, CODEBITS, 2) # order 2 (0,1)

def reset_context():
    model.reset()

def update_context(words, k, c):
    c1 = words[k-1] if k > 0 else 0
    model.context = c1 << CODEBITS | c

def compress(words):
    reset_context()
    enc = rans_encoder_v1()
    for k, c in enumerate(words):
        for i in range(CODEBITS - 1, -1, -1):
            bit = c >> i & 1
            #print(bit, model.pred, [i.pred for i in model.models], model.weights)
            enc.put_bit(bit, model.pred, MODELPREC)
            model.update(bit)
        update_context(words, k, c)
    return enc.done()

def decompress(st, buf, nwords):
    reset_context()
    dec = rans_decoder_v1(st, buf)
    words = []
    for k in range(nwords):
        c = 0
        for i in range(CODEBITS - 1, -1, -1):
            bit = dec.get_bit(model.pred, MODELPREC)
            c = (c << 1) | bit
            model.update(bit)
        words.append(c)
        update_context(words, k, c)
    return words

st, buf = compress(codes)
print('encoded size', len(buf))
if False:
    codes2 = decompress(st, buf, len(codes))
    print(codes[:10], codes[-10:])
    print(codes2[:10], codes2[-10:])
    assert codes == codes2

encoded = encode_bq_v2(buf)
assert len(encoded.encode('utf-8')) == len(buf)

js = '''
n =     // sequence cursor
r = -1; // -1 or next 7 bits to read, used for handling wide "bytes"
t = <INITIALSTATE>; // rANS state

M = <2^(MODELPREC+1)>;

// initialize model
A = x => Array(M << <3*CODEBITS-MODELPREC-1>).fill(x);
m = A(1); // count
p = A(M/4); // predictions

s = [
    B = BigInt
]; // current sequence

L = x =>
    s = [
        // equivalent to n = -1
        n = ~console.log(
            // force toString, console.log does fancy things
            x + ''
        )
    ];

// popcount function used in formulae
P = x => x && P(x>>1) + x%2;
// find first x >= (the last element + 1 or 0) such that f(x) is true
R = (f, x=s[n-1]+1||0) => f(x) ? x : R(f,x+1);
// sum of n-th powers of divisors
S = (x, n=1, y=x) => y && !(x%y) * y**n + S(x,n,y-1);
// is prime?
I = x => S(x) == x + 1;
// set N to triangle row number, and returns column number (works for n<=77)
T = n => n - (N = 1.3 * n ** .51 | 0) * -~N / 2;

for (
    k =   // when nonzero, # of elements to build w/ formula
//  o =   // current formula (set later)
    i =   // read position
    c = 0 // context (i.e. previous byte)
;
    i < <ENCODEDLEN>
;
    // update context and use it as a decoded value
    v -= <2^CODEBITS>,
    c = c % <2^CODEBITS> << <CODEBITS> | v,

    k ?
        v ?
            // formula being composed
            o += String.fromCharCode(v)
        :
            // formula done, build, print and reset the sequence
            L(s, eval(o.repeat(k), k = 0))
    : v >> <CODEBITS-1> ?
        ~n ?
            // append to current value
            s[n] = s[n] << <CODEBITS-1>n | B(v & <2^(CODEBITS-1)-1>)
        :
            // cursor is -1, use formula to build specified # of elements
            (
                k = v & <2^(CODEBITS-1)-1>,
                o = ';s[++n]='
            )
    : v - <ENDCODE> ?
        // add new element
        s[++n] = B(v -= (v > <ENDCODE>) << <CODEBITS-1>)
    :
        // flush and reset the sequence
        L(s.map(v => w += v, w = 0n))
)
    for (
        v = 1;
        v < <2^CODEBITS>;

        // update contexts and weights with b and d (which is now the bit context)
        p[d] +=
            (b * M / 2 - p[d] << <30-MODELPREC>) /
                (m[d] += 2 * (m[d] < <2*MODELMAXCOUNT>))
            >> <29-MODELPREC>, // >> is fine, we have already verified during encoding

        v = v * 2 + b
    )
        for (
            // get the current prediction, and store the model index to d
            q = p[d = c << <CODEBITS> | v] * 2 + 1,

            // decode the bit b
            b = t % M < q,
            t = (b ? q : M-q) * (t >> <MODELPREC+1>) + t % M - !b * q
        ;
            // renormalize if needed
            t < M << <20-MODELPREC>
        ;
            r = r ? y & 127 : -1
        )
            y = ~r ? r : `<ENCODED>`[C = 'charCodeAt'](i++),
            // if wide, consult the lookup table.
            // if narrow, the lookup table evaluates to undefined so y is used instead.
            t = t << 7 | ([,13,36,92,96][r = y >> 7] || y)
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<ENDCODE>', str(ENDCODE))
js = js.replace('<INITIALSTATE>', str(st)) # since st < 2^28, decimal suffices
js = js.replace('<ENCODEDLEN>', str(len(encoded) + 1))
js = js.replace('<CODEBITS>', str(CODEBITS))
js = js.replace('<CODEBITS-1>', str(CODEBITS - 1))
js = js.replace('<2^CODEBITS>', str(1 << CODEBITS))
js = js.replace('<2^(CODEBITS-1)-1>', str((1 << (CODEBITS - 1)) - 1))
js = js.replace('<3*CODEBITS-MODELPREC-1>', str(3 * CODEBITS - MODELPREC - 1))
js = js.replace('<MODELPREC>', str(MODELPREC))
js = js.replace('<MODELPREC+1>', str(MODELPREC + 1))
js = js.replace('<20-MODELPREC>', str(20 - MODELPREC))
js = js.replace('<29-MODELPREC>', str(29 - MODELPREC))
js = js.replace('<30-MODELPREC>', str(30 - MODELPREC))
js = js.replace('<2^(MODELPREC+1)>', str(2 << MODELPREC) if MODELPREC < 16 else '2<<%d' % MODELPREC)
js = js.replace('<MODELMAXCOUNT>', str(MODELMAXCOUNT))
js = js.replace('<2*MODELMAXCOUNT>', str(2*MODELMAXCOUNT))
js = js.replace('<ENCODED>', encoded)
with open('oeis.js', 'wb') as f:
    f.write(js.encode('utf-8'))

