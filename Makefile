B43MASM	?= b43-masm
OUT	?= out
VCHIP	?= ../b43-tools/interpreter
VENDOR	?=
FLAGS	= -I include -I common -e .fw -W

REVS05	= 5 11
REVS15	= 16
REVS24	= 24 29 30 32 34
REVS40	= 42
FW05	= $(REVS05:%=$(OUT)/ucode%.fw)
FW15	= $(REVS15:%=$(OUT)/ucode%.fw)
FW24	= $(REVS24:%=$(OUT)/ucode%.fw)
FW40	= $(REVS40:%=$(OUT)/ucode%.fw)

all: $(FW05) $(FW15) $(FW24) $(FW40)

$(FW05): $(OUT)/ucode%.fw: family/rev05-14/ucode.asm include/* common/*
$(FW15): $(OUT)/ucode%.fw: family/rev15-23/ucode.asm include/* common/*
$(FW24): $(OUT)/ucode%.fw: family/rev24-39/ucode.asm include/* common/*
$(FW40): $(OUT)/ucode%.fw: family/rev40plus/ucode.asm include/* common/*

$(OUT)/ucode%.fw:
	@mkdir -p $(OUT)
	$(B43MASM) $< $@ $(FLAGS) -r $* -m $(OUT)/ucode$*.map -s

check: all
	python3 tools/vchipcheck.py $(VCHIP) $(OUT) $(VENDOR)

clean:
	rm -rf $(OUT)

.PHONY: all check clean
