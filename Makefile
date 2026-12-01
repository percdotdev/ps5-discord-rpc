# Builds ps5-discord-rpc.elf with the ps5-payload-dev SDK.
#
#   make          build the payload
#   make check    run the host-side unit tests
#   make test     send the payload to a console (PS5_HOST=<ip>)
#   make clean    remove build output

ifndef PS5_PAYLOAD_SDK
    $(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

PS5_HOST ?= ps5
PS5_PORT ?= 9021

ELF       := ps5-discord-rpc.elf
BUILD_DIR := build

# Mbed TLS is fetched (pinned and checksum-verified) and compiled from source:
# the SDK ships no TLS library.
MBEDTLS_VERSION := 3.6.4
MBEDTLS_SHA256  := ec35b18a6c593cf98c3e30db8b98ff93e8940a8c4e690e66b41dfc011d678110
MBEDTLS_DIR     := third_party/mbedtls-$(MBEDTLS_VERSION)

APP_SOURCES     := $(wildcard src/*/*.c)
MBEDTLS_SOURCES := $(wildcard $(MBEDTLS_DIR)/library/*.c)
APP_OBJECTS     := $(APP_SOURCES:src/%.c=$(BUILD_DIR)/app/%.o)
MBEDTLS_OBJECTS := $(MBEDTLS_SOURCES:$(MBEDTLS_DIR)/library/%.c=$(BUILD_DIR)/mbedtls/%.o)

CPPFLAGS := -Isrc -I$(MBEDTLS_DIR)/include \
            -DMBEDTLS_USER_CONFIG_FILE='"tls/mbedtls_user_config.h"'

# Releases pass the version in; see src/runtime_state/version.h.
ifdef DAEMON_VERSION
CPPFLAGS += -DDAEMON_VERSION='"$(DAEMON_VERSION)"'
endif
CFLAGS   := -O2 -g -std=gnu11
WARNINGS := -Wall -Wextra -Werror
LDLIBS   := -lSceSystemService -lpthread

# Host-side unit tests: the console-independent sources plus the two
# Mbed TLS primitives the WebSocket key needs.
HOST_CC      ?= cc
TEST_BINARY  := $(BUILD_DIR)/run_tests
TEST_SOURCES := $(wildcard tests/*.c) \
                $(wildcard src/json/*.c) \
                src/game_detection/title_id.c \
                src/game_metadata/param_json.c \
                src/game_metadata/param_sfo.c \
                src/storage/file_contents.c \
                src/websocket/websocket_key.c \
                src/discord_gateway/gateway_event.c \
                src/discord_gateway/gateway_payload.c \
                src/discord_gateway/reconnect_backoff.c \
                src/presence_card/presence_composer.c \
                src/presence_card/presence_text.c \
                src/dns/dns_message.c \
                src/console_info/firmware_format.c \
                src/http_client/http_date.c \
                src/self_update/manager_answer.c \
                src/self_update/manager_query.c \
                src/http_client/url_escape.c \
                src/game_search/game_title.c \
                src/game_search/store_search_answer.c \
                src/play_history/play_history_table.c \
                src/play_history/play_history_file.c \
                src/shown_game/hidden_titles.c \
                src/shown_game/shown_game.c \
                src/control_panel/panel_query.c \
                $(addprefix $(MBEDTLS_DIR)/library/, \
                    sha1.c base64.c platform_util.c constant_time.c)

.PHONY: all check test clean distclean

# The Mbed TLS sources must exist before make lists them, hence the re-run.
all: $(MBEDTLS_DIR)
	$(MAKE) $(ELF)

check: $(MBEDTLS_DIR)
	@mkdir -p $(BUILD_DIR)
	$(HOST_CC) $(CPPFLAGS) -std=gnu11 -Wall -Wextra -o $(TEST_BINARY) $(TEST_SOURCES)
	cd $(BUILD_DIR) && ./run_tests

$(MBEDTLS_DIR):
	bash tools/fetch_mbedtls.sh $(MBEDTLS_VERSION) $(MBEDTLS_SHA256) third_party

$(ELF): $(APP_OBJECTS) $(MBEDTLS_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/app/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -MMD -MP -c -o $@ $<

# The panel page is embedded into this object, so it is a prerequisite.
$(BUILD_DIR)/app/control_panel/panel_page.o: src/control_panel/panel_page.html

$(BUILD_DIR)/mbedtls/%.o: $(MBEDTLS_DIR)/library/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

test: all
	$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) $(ELF)

clean:
	rm -rf $(BUILD_DIR) $(ELF)

distclean: clean
	rm -rf third_party

-include $(APP_OBJECTS:.o=.d)
