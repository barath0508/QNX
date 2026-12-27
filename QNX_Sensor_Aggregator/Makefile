# QNX SDP 8.0 Makefile for Real-Time Sensor Data Aggregator

PLATFORM ?= x86_64
BUILD_PROFILE ?= debug

CONFIG_NAME ?= $(PLATFORM)-$(BUILD_PROFILE)
OUTPUT_DIR = build/$(CONFIG_NAME)

SERVER_TARGET = $(OUTPUT_DIR)/sensor_server
CLIENT_TARGET = $(OUTPUT_DIR)/sensor_client

TEST_SENSOR_TARGET    = $(OUTPUT_DIR)/test_sensor
TEST_PROCESSOR_TARGET = $(OUTPUT_DIR)/test_processor
TEST_PROTOCOL_TARGET  = $(OUTPUT_DIR)/test_protocol

CC = qcc -Vgcc_nto$(PLATFORM)
LD = $(CC)

INCLUDES = -Iinclude -Icommon -Iclient -Iserver

CCFLAGS_release = -O2
CCFLAGS_debug   = -g -O0 -fno-builtin

CCFLAGS_all = -std=gnu11 -Wall -Wextra -Werror -fmessage-length=0 $(CCFLAGS_$(BUILD_PROFILE))
LDFLAGS_all =
LIBS_all    = -lm

DEPS = -Wp,-MMD,$(@:%.o=%.d),-MT,$@

COMMON_SRCS = common/protocol.c common/validation.c

SERVER_SRCS = $(COMMON_SRCS) \
              server/server.c \
              server/server_ipc.c \
              server/thread_pool.c \
              server/sensor_processor.c \
              server/event_handler.c

CLIENT_SRCS = $(COMMON_SRCS) \
              client/client.c \
              client/sensor_generator.c \
              client/notification_client.c

TEST_SENSOR_SRCS    = $(COMMON_SRCS) client/sensor_generator.c tests/test_sensor.c
TEST_PROCESSOR_SRCS = $(COMMON_SRCS) server/sensor_processor.c server/thread_pool.c tests/test_processor.c
TEST_PROTOCOL_SRCS  = $(COMMON_SRCS) tests/test_protocol.c

COMMON_OBJS         = $(addprefix $(OUTPUT_DIR)/,$(COMMON_SRCS:.c=.o))
SERVER_OBJS         = $(addprefix $(OUTPUT_DIR)/,$(SERVER_SRCS:.c=.o))
CLIENT_OBJS         = $(addprefix $(OUTPUT_DIR)/,$(CLIENT_SRCS:.c=.o))
TEST_SENSOR_OBJS    = $(addprefix $(OUTPUT_DIR)/,$(TEST_SENSOR_SRCS:.c=.o))
TEST_PROCESSOR_OBJS = $(addprefix $(OUTPUT_DIR)/,$(TEST_PROCESSOR_SRCS:.c=.o))
TEST_PROTOCOL_OBJS  = $(addprefix $(OUTPUT_DIR)/,$(TEST_PROTOCOL_SRCS:.c=.o))

ALL_OBJS = $(sort $(SERVER_OBJS) $(CLIENT_OBJS) $(TEST_SENSOR_OBJS) $(TEST_PROCESSOR_OBJS) $(TEST_PROTOCOL_OBJS))

.PHONY: all server client tests common_check clean rebuild

all: $(SERVER_TARGET) $(CLIENT_TARGET)

server: $(SERVER_TARGET)

client: $(CLIENT_TARGET)

tests: $(TEST_SENSOR_TARGET) $(TEST_PROCESSOR_TARGET) $(TEST_PROTOCOL_TARGET)

common_check: $(COMMON_OBJS)

$(OUTPUT_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -c $(DEPS) -o $@ $(INCLUDES) $(CCFLAGS_all) $(CCFLAGS) $<

$(SERVER_TARGET): $(SERVER_OBJS)
	@mkdir -p $(dir $@)
	$(LD) -o $@ $(LDFLAGS_all) $(LDFLAGS) $(SERVER_OBJS) $(LIBS_all) $(LIBS)

$(CLIENT_TARGET): $(CLIENT_OBJS)
	@mkdir -p $(dir $@)
	$(LD) -o $@ $(LDFLAGS_all) $(LDFLAGS) $(CLIENT_OBJS) $(LIBS_all) $(LIBS)

$(TEST_SENSOR_TARGET): $(TEST_SENSOR_OBJS)
	@mkdir -p $(dir $@)
	$(LD) -o $@ $(LDFLAGS_all) $(LDFLAGS) $(TEST_SENSOR_OBJS) $(LIBS_all) $(LIBS)

$(TEST_PROCESSOR_TARGET): $(TEST_PROCESSOR_OBJS)
	@mkdir -p $(dir $@)
	$(LD) -o $@ $(LDFLAGS_all) $(LDFLAGS) $(TEST_PROCESSOR_OBJS) $(LIBS_all) $(LIBS)

$(TEST_PROTOCOL_TARGET): $(TEST_PROTOCOL_OBJS)
	@mkdir -p $(dir $@)
	$(LD) -o $@ $(LDFLAGS_all) $(LDFLAGS) $(TEST_PROTOCOL_OBJS) $(LIBS_all) $(LIBS)

clean:
	rm -fr $(OUTPUT_DIR)

rebuild: clean all

-include $(ALL_OBJS:.o=.d)
