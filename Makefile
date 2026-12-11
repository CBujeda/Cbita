# ==============================================================================
# Cbita - Sistema de compilación automático
# ------------------------------------------------------------------------------
# - Compila todas las utilidades de src/utils/ en una librería estática común.
# - Detecta automáticamente cada aplicación en src/apps/<app>/ y genera su
#   binario independiente en bin/<app>.
# - Gestiona dependencias de cabeceras (.hpp) automáticamente con -MMD -MP.
# ==============================================================================

CXX      ?= g++
AR       ?= ar
ARFLAGS  := rcs

STD      := -std=c++17
WARN     := -Wall -Wextra
OPT      := -O2

ifeq ($(DEBUG),1)
    OPT  := -g -O0 -DDEBUG
endif

INC_DIR      := include
SRC_DIR      := src
UTILS_DIR    := $(SRC_DIR)/utils
APPS_DIR     := $(SRC_DIR)/apps
TESTS_DIR    := tests
EXAMPLES_DIR := examples
LIB_DIR      := lib
BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj
BIN_DIR      := bin

CPPFLAGS := -I$(INC_DIR) -MMD -MP
CXXFLAGS := $(STD) $(WARN) $(OPT) -pthread
LDFLAGS  := -L$(LIB_DIR) -pthread
LIBS     :=

# Enlace automático con OpenSSL si está instalado (soporte HTTPS en mininet_b)
ifeq ($(shell pkg-config --exists openssl 2>/dev/null && echo yes),yes)
    CPPFLAGS += -DMININET_B_HAS_OPENSSL $(shell pkg-config --cflags openssl)
    LIBS     += $(shell pkg-config --libs openssl)
endif

# Enlace automático con lib/libCLI11.a si está presente
ifneq ($(wildcard $(LIB_DIR)/libCLI11.a),)
    CPPFLAGS += -DCLI11_COMPILE
    LIBS     += -lCLI11
endif

UTILS_LIB := $(BUILD_DIR)/libcbita_utils.a

# --- Utilidades compartidas (src/utils/**) ------------------------------------
UTILS_SRCS := $(sort $(shell find $(UTILS_DIR) -type f -name '*.cpp' 2>/dev/null))
UTILS_OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(UTILS_SRCS))
UTILS_DEPS := $(UTILS_OBJS:.o=.d)

# --- Descubrimiento automático de aplicaciones (src/apps/<app>/) --------------
APP_DIRS := $(sort $(wildcard $(APPS_DIR)/*/))
ALL_APPS := $(notdir $(patsubst %/,%,$(APP_DIRS)))
APPS     := $(foreach app,$(ALL_APPS),$(if $(shell find $(APPS_DIR)/$(app) -type f -name '*.cpp' 2>/dev/null),$(app)))
APP_BINS := $(addprefix $(BIN_DIR)/,$(APPS))
APP_DEPS :=

# --- Tests y ejemplos ---------------------------------------------------------
TEST_SRCS    := $(sort $(shell find $(TESTS_DIR) -type f -name '*.cpp' 2>/dev/null))
TEST_BINS    := $(patsubst $(TESTS_DIR)/%.cpp,$(BUILD_DIR)/tests/%,$(TEST_SRCS))
TEST_DEPS    := $(addsuffix .d,$(TEST_BINS))

EXAMPLE_SRCS := $(sort $(shell find $(EXAMPLES_DIR) -type f -name '*.cpp' 2>/dev/null))
EXAMPLE_BINS := $(patsubst $(EXAMPLES_DIR)/%.cpp,$(BUILD_DIR)/examples/%,$(EXAMPLE_SRCS))
EXAMPLE_DEPS := $(addsuffix .d,$(EXAMPLE_BINS))

# --- Assets de plantillas (.tplb) y generadores (.tplbg) para gen -------------
GEN_TPL_SRC_DIR := $(APPS_DIR)/gen/assets/templates
GEN_TPL_DST_DIR := $(BIN_DIR)/assets/gen/templates
GEN_TPL_SRCS    := $(sort $(shell find $(GEN_TPL_SRC_DIR) -type f -name '*.tplb' 2>/dev/null))
GEN_TPL_DSTS    := $(patsubst $(GEN_TPL_SRC_DIR)/%.tplb,$(GEN_TPL_DST_DIR)/%.tplb,$(GEN_TPL_SRCS))

GEN_GEN_SRC_DIR := $(APPS_DIR)/gen/assets/generators
GEN_GEN_DST_DIR := $(BIN_DIR)/assets/gen/generators
GEN_GEN_SRCS    := $(sort $(shell find $(GEN_GEN_SRC_DIR) -type f -name '*.tplbg' 2>/dev/null))
GEN_GEN_DSTS    := $(patsubst $(GEN_GEN_SRC_DIR)/%.tplbg,$(GEN_GEN_DST_DIR)/%.tplbg,$(GEN_GEN_SRCS))

# --- Targets principales ------------------------------------------------------
.PHONY: all utils apps gen-assets test examples clean rebuild list help

all: $(APP_BINS) gen-assets

utils: $(UTILS_LIB)

apps: $(APP_BINS) gen-assets

gen-assets: $(GEN_TPL_DSTS) $(GEN_GEN_DSTS)

$(GEN_TPL_DST_DIR)/%.tplb: $(GEN_TPL_SRC_DIR)/%.tplb
	@mkdir -p $(dir $@)
	cp $< $@

$(GEN_GEN_DST_DIR)/%.tplbg: $(GEN_GEN_SRC_DIR)/%.tplbg
	@mkdir -p $(dir $@)
	cp $< $@

# Compilación de utilidades
$(OBJ_DIR)/utils/%.o: $(UTILS_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(UTILS_LIB): $(UTILS_OBJS)
	@mkdir -p $(dir $@)
	$(AR) $(ARFLAGS) $@ $^

# Plantilla generada dinámicamente para cada app detectada en src/apps/<app>/
define APP_TEMPLATE
$(1)_SRCS := $$(sort $$(shell find $(APPS_DIR)/$(1) -type f -name '*.cpp'))
$(1)_OBJS := $$(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$$($(1)_SRCS))
$(1)_DEPS := $$($(1)_OBJS:.o=.d)
APP_DEPS  += $$($(1)_DEPS)

$(OBJ_DIR)/apps/$(1)/%.o: $(APPS_DIR)/$(1)/%.cpp
	@mkdir -p $$(dir $$@)
	$(CXX) $(CPPFLAGS) -I$(APPS_DIR)/$(1) $(CXXFLAGS) -c $$< -o $$@

$(BIN_DIR)/$(1): $$($(1)_OBJS) $(UTILS_LIB)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $$($(1)_OBJS) $(UTILS_LIB) -o $$@ $(LDFLAGS) $(LIBS)
	@if [ "$(1)" = "game" ] && [ -d "$(APPS_DIR)/game/games/wordle/lang" ]; then \
		mkdir -p $(BIN_DIR)/assets/wordle/lang; \
		cp -u $(APPS_DIR)/game/games/wordle/lang/*.txt $(BIN_DIR)/assets/wordle/lang/ 2>/dev/null || true; \
	fi

.PHONY: $(1)
$(1): $(BIN_DIR)/$(1)
endef

$(foreach app,$(APPS),$(eval $(call APP_TEMPLATE,$(app))))

# Garantiza que `make gen` sincronice siempre las plantillas .tplb en bin/assets/gen/templates
gen: gen-assets

# --- Compilación y ejecución de tests -----------------------------------------
GEN_ENGINE_OBJS := $(filter-out $(OBJ_DIR)/apps/gen/main.o,$(gen_OBJS))

$(BUILD_DIR)/tests/test_gen_engine: $(TESTS_DIR)/test_gen_engine.cpp $(GEN_ENGINE_OBJS) $(UTILS_LIB)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) -I$(APPS_DIR)/gen $(CXXFLAGS) $< $(GEN_ENGINE_OBJS) $(UTILS_LIB) -o $@ $(LDFLAGS) $(LIBS)

$(BUILD_DIR)/tests/%: $(TESTS_DIR)/%.cpp $(UTILS_LIB)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(UTILS_LIB) -o $@ $(LDFLAGS) $(LIBS)

test: $(TEST_BINS)
	@if [ -z "$(TEST_BINS)" ]; then \
		echo "No se encontraron tests en $(TESTS_DIR)/"; \
	else \
		for t in $(TEST_BINS); do \
			echo "=== Ejecutando $$t ==="; \
			./$$t || exit 1; \
		done; \
	fi

# --- Compilación de ejemplos --------------------------------------------------
$(BUILD_DIR)/examples/%: $(EXAMPLES_DIR)/%.cpp $(UTILS_LIB)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(UTILS_LIB) -o $@ $(LDFLAGS) $(LIBS)

examples: $(EXAMPLE_BINS)

# --- Utilidades de mantenimiento ----------------------------------------------
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

rebuild: clean all

list:
	@echo "Apps detectadas ($(words $(APPS))): $(APPS)"
	@echo "Binarios objetivo: $(APP_BINS)"
	@echo "Utilidades ($(words $(UTILS_SRCS)) archivos):"
	@for f in $(UTILS_SRCS); do echo "  - $$f"; done

help:
	@echo "Uso: make [target] [DEBUG=1]"
	@echo "  all        Compila las utilidades y todas las apps en $(BIN_DIR)/"
	@echo "  <app>      Compila únicamente la app especificada (p. ej. make ayuda)"
	@echo "  utils      Compila únicamente la librería de utilidades ($(UTILS_LIB))"
	@echo "  test       Compila y ejecuta los tests en $(TESTS_DIR)/"
	@echo "  examples   Compila los ejemplos en $(EXAMPLES_DIR)/"
	@echo "  list       Muestra las apps y utilidades detectadas automáticamente"
	@echo "  clean      Elimina $(BUILD_DIR)/ y $(BIN_DIR)/"
	@echo "  rebuild    Limpia y recompila todo"

-include $(UTILS_DEPS) $(APP_DEPS) $(TEST_DEPS) $(EXAMPLE_DEPS)
