# SPDX-License-Identifier: GPL-3.0-only
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
LV2DIR ?= $(HOME)/.lv2
BUNDLE = build/dub-spring.lv2

.PHONY: all check install clean
all: $(BUNDLE)/dub_spring.so $(BUNDLE)/manifest.ttl $(BUNDLE)/dub-spring.ttl $(BUNDLE)/presets.ttl $(BUNDLE)/LICENSE

$(BUNDLE):
	mkdir -p $@

$(BUNDLE)/dub_spring.so: src/dub_spring.c | $(BUNDLE)
	$(CC) $(CFLAGS) -std=c11 -fPIC -shared $(shell pkg-config --cflags lv2) $< -o $@ -lm

$(BUNDLE)/manifest.ttl: dub-spring.lv2/manifest.ttl | $(BUNDLE)
	cp $< $@

$(BUNDLE)/dub-spring.ttl: dub-spring.lv2/dub-spring.ttl | $(BUNDLE)
	cp $< $@

$(BUNDLE)/presets.ttl: dub-spring.lv2/presets.ttl | $(BUNDLE)
	cp $< $@

$(BUNDLE)/LICENSE: LICENSE | $(BUNDLE)
	cp $< $@

build/smoke: tests/smoke.c src/dub_spring.c | build
	$(CC) $(CFLAGS) -std=c11 $(shell pkg-config --cflags lv2) $< -o $@ -lm

build:
	mkdir -p $@

check: all build/smoke
	./build/smoke

install: all
	install -d $(DESTDIR)$(LV2DIR)
	cp -r $(BUNDLE) $(DESTDIR)$(LV2DIR)/

clean:
	rm -rf build
