B43MASM	?= b43-masm
OUT	?= out
VCHIP	?= ../b43-tools/interpreter
VENDOR	?=
FLAGS	= -I include -I common -e .fw -W

all: $(OUT)/ucode5.fw $(OUT)/ucode16.fw $(OUT)/ucode24.fw $(OUT)/ucode42.fw

$(OUT)/ucode5.fw: family/rev05-14/ucode.asm include/* common/*
	@mkdir -p $(OUT)
	$(B43MASM) $< $@ $(FLAGS) -m $(OUT)/ucode5.map -s

$(OUT)/ucode16.fw: family/rev15-23/ucode.asm include/* common/*
	@mkdir -p $(OUT)
	$(B43MASM) $< $@ $(FLAGS) -m $(OUT)/ucode16.map -s

$(OUT)/ucode24.fw: family/rev24-39/ucode.asm include/* common/*
	@mkdir -p $(OUT)
	$(B43MASM) $< $@ $(FLAGS) -m $(OUT)/ucode24.map -s

$(OUT)/ucode42.fw: family/rev40plus/ucode.asm include/* common/*
	@mkdir -p $(OUT)
	$(B43MASM) $< $@ $(FLAGS) -m $(OUT)/ucode42.map -s

check: all
	python3 tools/vchipcheck.py $(VCHIP) $(OUT) $(VENDOR)

clean:
	rm -rf $(OUT)

.PHONY: all check clean
