# golf.horse submissions

[golf.horse](http://golf.horse/) is a website that hosts scoreboards for the shortest known programs that print particular wordlists. This repository contains my ([Kang Seonghoon](https://mearie.org/), formerly known as [Hasegawa Sayuri](http://sayuri.tx0.org/golfhorse/)[^1]) submissions to golf.horse, all of which placed first or second as of 2026-12-06:

[^1]: Yup, I have too many pseudonyms to count.

| Wordlist | Bytes | Place |
|----------|------:|------:|
| **[ten-hundred](http://golf.horse/ten-hundred/)** | 1,865 | 2nd |
| **[sigbovik](http://golf.horse/sigbovik/)** | 549 | 1st (tied) |
| **[wordlist.asc](http://golf.horse/wordlist.asc/)** | 79,655 | 2nd |
| **[pokemon](http://golf.horse/pokemon/)** | 2,659 | 2nd |
| **[wordle](http://golf.horse/wordle/)** | 9,907 | 2nd |
| **[oeis](http://golf.horse/oeis/)** | 3,316 | 2nd |

Submissions before 2026 were all done by hand (they can be found in the git history), while 2026 submissions and onwards use Claude Code... mainly because [winning submissions](https://github.com/joseprio/golfhorse) as of 2026-09 are clearly AI-assisted too. Yes, I know the tide has changed.

For the sake of curiosity I've used a single Claude Opus 5.5 agent with the following prompt (in its final form) for the 2026-10-24 submissions (later submissions *are* human-assisted):

> There exists a website called http://golf.horse/. Make a submission for WORDLIST under the directory WORDLIST/. Several people have uploaded their own submissions; don't copy them, you are only allowed to study their strategies. In particular DO NOT EVER COPY OR RECONSTRUCT THEM VERBATIM!

The only other control I had was the order of solving each wordlist, which is the same as the order shown above. Since the agent was able to refer to previously solved wordlists, that *might* have altered the broad strategy (for example, many submissions used trie-DFS probably because the first submission---`ten-hundred`---also used it), but I don't think it was particularly decisive. The main advantage for the agent was the ability to test multiple different ideas at once, and for that reason the "human era" of golf.horse is officially over; AI agents are here to take over.

