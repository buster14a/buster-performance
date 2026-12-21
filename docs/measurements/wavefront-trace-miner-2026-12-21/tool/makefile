# Builds the Pin tool against the Pin kit inside Intel SDE: make PIN_ROOT=<sde>/pinkit obj-intel64/valtrace.so
# valtrace_tN is the same tool with 2^N entries in each of the predictor's tagged tables (valtrace has 2^12).
PIN_ROOT ?= $(HOME)/sde/pinkit
CONFIG_ROOT := $(PIN_ROOT)/source/tools/Config
include $(CONFIG_ROOT)/makefile.config
TOOL_ROOTS := valtrace valtrace_t10 valtrace_t14 valtrace_t16
include $(TOOLS_ROOT)/Config/makefile.default.rules

valtrace_t%.cpp: valtrace.cpp
	sed 's/^#define LOGT 12$$/#define LOGT $*/' valtrace.cpp > $@
