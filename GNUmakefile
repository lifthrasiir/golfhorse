PYTHON=python3
NODE=node
VERIFY=$(NODE) verifier.js $(2) $(1)
ifeq ($(shell uname),Darwin)
STAT=stat -x
else
STAT=stat
endif

LEADERBOARDS =

define LEADERBOARD
override LEADERBOARDS += $(1)

$(1): $(1).js
	$$(call VERIFY,$$<,$(1).txt)
	$$(STAT) $$<

$(1).js: $(1)_v$(2).py lib_v$(3).py $(1).txt
	$$(PYTHON) $$<
endef

$(eval $(call LEADERBOARD,pokemon,4,1))
$(eval $(call LEADERBOARD,sigbovik,4,1))
$(eval $(call LEADERBOARD,ten-hundred,5,1))
$(eval $(call LEADERBOARD,oeis,2,1))
$(eval $(call LEADERBOARD,wordlist,2,1))

.PHONY: all up
all: $(LEADERBOARDS) up

up: index.html
	cat $< | ssh sdf.org 'cat > ~/html/golfhorse/index.html'

HIGHLIGHT=highlight.awk
index.html: index.src.html $(HIGHLIGHT)
	awk -f $(HIGHLIGHT) $< > $@

