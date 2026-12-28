# Host test of the BER's packed decoder (packing A, plan T2). Run from this
# folder: `make test` (the checks), `make controls` (the negative controls,
# each must fail), `make golden-check` (the golden files regenerated from
# 7fe581df's own ber.c and compared). `make all` runs the three.
#
# The BER sources are compiled against stubs/ (just enough of Contiki-NG for
# ber.c), so the JSON checked is printed by ber.c's own udp_rx_callback.

REF := 7fe581df438c1e674d9d78afd3e314f80602d2d6
CC ?= cc
BUILD := build
# ber-packed.c and the test's own files: strict
CFLAGS_STRICT := -std=c99 -Wall -Wextra -Werror -O1
# ber.c through harness.c: as the BER builds it (CFLAGS += -w in ../Makefile);
# ber.h's `const bool *is_float[] = { true, ... }` is an int-to-pointer
# conversion that newer compilers treat as an error by default.
CFLAGS_BER := -std=gnu99 -O1 -w -Wno-int-conversion -Istubs
# Since the ZTP name swap (ber.h, Idan's A, row 1268) the branch's legacy
# output equals 7fe581df's except the two ZTP key names of every case-76
# record, which are swapped and keep their values.
# Since the frost-sign fix (PR 2b) a golden value 0.NN may also read -0.NN
# (a value from -0.99 to -0.01 printed with its sign); nothing else may change.
GOLDEN_OPTS := --ztp-swap --sign-fix
# The RECORDED vectors hit1 and hit2 hold no such value: they are checked
# without the sign allowance.
GOLDEN_OPTS_REC := --ztp-swap

STUBS := $(wildcard stubs/*.h stubs/*/*.h stubs/*/*/*.h stubs/*/*/*/*.h)

.PHONY: all test controls golden golden-check
all: test controls golden-check

$(BUILD)/.dir:
	mkdir -p $(BUILD)/ref
	touch $@

$(BUILD)/ber-packed.o: ../ber-packed.c ../ber-packed.h $(BUILD)/.dir
	$(CC) $(CFLAGS_STRICT) -c ../ber-packed.c -o $@

$(BUILD)/pack_host.o: pack_host.c pack_host.h $(BUILD)/.dir
	$(CC) $(CFLAGS_STRICT) -c pack_host.c -o $@

$(BUILD)/test_packed.o: test_packed.c pack_host.h harness.h ../ber-packed.h $(BUILD)/.dir
	$(CC) $(CFLAGS_STRICT) -c test_packed.c -o $@

$(BUILD)/feed_main.o: feed_main.c harness.h $(BUILD)/.dir
	$(CC) $(CFLAGS_STRICT) -c feed_main.c -o $@

$(BUILD)/harness-new.o: harness.c harness.h ../ber.c ../ber.h ../ber-packed.h $(STUBS) $(BUILD)/.dir
	$(CC) $(CFLAGS_BER) -DBER_SOURCE='"../ber.c"' -c harness.c -o $@

# 7fe581df's ber.c and ber.h, extracted from git (never edited)
$(BUILD)/ref/ber.c: $(BUILD)/.dir
	git show $(REF):wsn/ber/ber.c > $@
	git show $(REF):wsn/ber/ber.h > $(BUILD)/ref/ber.h

$(BUILD)/harness-ref.o: harness.c harness.h $(BUILD)/ref/ber.c $(STUBS)
	$(CC) $(CFLAGS_BER) -DBER_SOURCE='"$(BUILD)/ref/ber.c"' -c harness.c -o $@

$(BUILD)/test_packed: $(BUILD)/test_packed.o $(BUILD)/pack_host.o $(BUILD)/harness-new.o $(BUILD)/ber-packed.o
	$(CC) -o $@ $^

$(BUILD)/feed_new: $(BUILD)/feed_main.o $(BUILD)/harness-new.o $(BUILD)/ber-packed.o
	$(CC) -o $@ $^

$(BUILD)/feed_ref: $(BUILD)/feed_main.o $(BUILD)/harness-ref.o
	$(CC) -o $@ $^

# --- the checks ------------------------------------------------------------
test: $(BUILD)/test_packed $(BUILD)/feed_new
	@echo "== T2 decoder, JSON and formatter checks (test_packed)"
	$(BUILD)/test_packed
	@echo "== the committed vectors are what the host packer emits"
	$(BUILD)/test_packed --emit-legacy | cmp - vectors/legacy.txt
	$(BUILD)/test_packed --emit-packed | cmp - vectors/packed.txt
	@echo "== T2e: legacy lengths 2, 12, 16, 32, 43, 68, 76 against the 7fe581df golden"
	$(BUILD)/feed_new vectors/legacy.txt > $(BUILD)/legacy-new.txt
	sh golden_diff.sh $(GOLDEN_OPTS) golden/legacy-7fe581df.txt $(BUILD)/legacy-new.txt
	@echo "== T2a: hit1 and hit2: case 76 at 7fe581df, the new case 76, pack then decode"
	$(BUILD)/feed_new vectors/packed.txt > $(BUILD)/packed-new.txt
	set -e; for h in hit1 hit2; do \
	  sh json_of.sh golden/legacy-7fe581df.txt l76-$$h > $(BUILD)/json-$$h-golden.txt; \
	  sh json_of.sh $(BUILD)/legacy-new.txt l76-$$h > $(BUILD)/json-$$h-new76.txt; \
	  sh json_of.sh $(BUILD)/packed-new.txt p44-$$h > $(BUILD)/json-$$h-packed.txt; \
	  test -s $(BUILD)/json-$$h-golden.txt; \
	  sh golden_diff.sh $(GOLDEN_OPTS_REC) $(BUILD)/json-$$h-golden.txt $(BUILD)/json-$$h-new76.txt; \
	  cmp $(BUILD)/json-$$h-new76.txt $(BUILD)/json-$$h-packed.txt; \
	  echo "$$h: golden, new case 76 and packed JSON agree"; \
	done
	@echo "== N3 at the BER: every rejected frame is logged and prints no JSON"
	sh rejects.sh $(BUILD)/packed-new.txt
	@echo "== frost sign: -1, -50, -99, 0, 50, 12345, -12345 print with the right sign (case 76 and packed)"
	$(BUILD)/test_packed --emit-sign | cmp - vectors/sign.txt
	$(BUILD)/feed_new vectors/sign.txt > $(BUILD)/sign-new.txt
	sh sign_check.sh $(BUILD)/sign-new.txt
	@echo "PASS: make test"

# --- negative controls: each must FAIL ---------------------------------------
controls: $(BUILD)/test_packed $(BUILD)/feed_new $(BUILD)/feed_ref
	@echo "== N1: a packer with an int16 ZTP must fail"
	! $(BUILD)/test_packed --plant N1 > $(BUILD)/control-N1.txt
	grep -c '^FAIL' $(BUILD)/control-N1.txt
	@echo "== N2: a length-only decoder must fail (50 B as layout 1 + tail vs layout 2)"
	! $(BUILD)/test_packed --plant N2 > $(BUILD)/control-N2.txt
	grep -c '^FAIL' $(BUILD)/control-N2.txt
	@echo "== N3: a decoder that never rejects must fail"
	! $(BUILD)/test_packed --plant N3 > $(BUILD)/control-N3.txt
	grep -c '^FAIL' $(BUILD)/control-N3.txt
	@echo "== N4: one golden key renamed must fail"
	$(BUILD)/feed_new vectors/legacy.txt > $(BUILD)/legacy-new.txt
	awk '!d && sub(/"bmp_390_u18_temperature"/, "\"bmp_390_u18_temp\"") { d = 1 } 1' golden/legacy-7fe581df.txt > $(BUILD)/golden-N4.txt
	! cmp -s golden/legacy-7fe581df.txt $(BUILD)/golden-N4.txt
	! sh golden_diff.sh $(GOLDEN_OPTS) $(BUILD)/golden-N4.txt $(BUILD)/legacy-new.txt
	@echo "== C-ref: the 7fe581df BER has no case 44, 50 or 56"
	$(BUILD)/feed_ref vectors/packed.txt > $(BUILD)/packed-ref.txt
	sh ref_lacks_packed.sh $(BUILD)/packed-ref.txt
	@echo "== Z1: with no allowance the branch is NOT 7fe581df's output (the swap is real)"
	! sh golden_diff.sh golden/legacy-7fe581df.txt $(BUILD)/legacy-new.txt > $(BUILD)/control-Z1.txt
	@echo "== Z2: a half swap (one ZTP line put back) is caught"
	awk '!d && sub(/"ztp_315_ambient_temperature"/, "\"ztp_315_object_temperature\"") { d = 1 } 1' $(BUILD)/legacy-new.txt > $(BUILD)/legacy-Z2.txt
	! cmp -s $(BUILD)/legacy-new.txt $(BUILD)/legacy-Z2.txt
	! sh golden_diff.sh $(GOLDEN_OPTS) golden/legacy-7fe581df.txt $(BUILD)/legacy-Z2.txt
	@echo "== Z3: a third change besides the two ZTP names is caught (a key, then a value)"
	awk '!d && sub(/"hdc_2010_u13_humidity"/, "\"hdc_2010_u13_humid\"") { d = 1 } 1' $(BUILD)/legacy-new.txt > $(BUILD)/legacy-Z3a.txt
	! cmp -s $(BUILD)/legacy-new.txt $(BUILD)/legacy-Z3a.txt
	! sh golden_diff.sh $(GOLDEN_OPTS) golden/legacy-7fe581df.txt $(BUILD)/legacy-Z3a.txt
	awk '!d && sub(/"ztp_315_ambient_temperature":101\.40/, "\"ztp_315_ambient_temperature\":101.41") { d = 1 } 1' $(BUILD)/legacy-new.txt > $(BUILD)/legacy-Z3b.txt
	! cmp -s $(BUILD)/legacy-new.txt $(BUILD)/legacy-Z3b.txt
	! sh golden_diff.sh $(GOLDEN_OPTS) golden/legacy-7fe581df.txt $(BUILD)/legacy-Z3b.txt
	@echo "== S1: 7fe581df's case 76 on the frost-sign frame must fail (it prints -50 as 0.50)"
	$(BUILD)/feed_ref vectors/sign.txt > $(BUILD)/sign-ref.txt
	! sh sign_check.sh $(BUILD)/sign-ref.txt l76-sign
	@echo "PASS: make controls (every control failed as planted)"

# --- the golden files, from 7fe581df's own ber.c -------------------------------
golden: $(BUILD)/feed_ref
	$(BUILD)/feed_ref vectors/legacy.txt > golden/legacy-7fe581df.txt
	$(BUILD)/feed_ref vectors/packed.txt > golden/packed-7fe581df.txt

golden-check: $(BUILD)/feed_ref
	$(BUILD)/feed_ref vectors/legacy.txt | cmp - golden/legacy-7fe581df.txt
	$(BUILD)/feed_ref vectors/packed.txt | cmp - golden/packed-7fe581df.txt
	@echo "PASS: the committed golden files are 7fe581df's output"
