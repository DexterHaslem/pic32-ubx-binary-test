#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>


size_t ubx_create_ubx_proto_only_msg(void *buf, size_t max);
size_t ubx_enable_ubx_msg_navpvt_msg(void *buf, size_t max);
size_t ubx_turnoff_backup_msg(void *buf, size_t max);