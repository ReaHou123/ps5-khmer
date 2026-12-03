# PS5 Khmer Payload Template (ps5-payload-dev/sdk)
# Requires PS5_PAYLOAD_SDK to be set, e.g.:
#   export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk

ifndef PS5_PAYLOAD_SDK
    PS5_PAYLOAD_SDK = /opt/ps5-payload-sdk
endif

include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

TARGET = Khmer.elf

SRCS = src/main.c \
       src/config.c \
       src/notify.c \
       src/game_watch.c \
       src/web_server.c

OBJS = $(SRCS:.c=.o)

CFLAGS += -Iinclude -O2 -Wall -Wextra -std=gnu11
LDFLAGS += -lSceNotification

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)

# Optional helper to regenerate include/web_ui.h if xxd is installed
web_ui:
	xxd -i web/index.html | sed 's/web_index_html/WEB_UI_HTML/g; s/unsigned int/static const size_t/g; s/unsigned char/static const unsigned char/g' > include/web_ui.h

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean web_ui
