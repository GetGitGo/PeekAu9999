#pragma once

void display_m5_begin(void);
void display_m5_status(const char *message);
void display_m5_connected(void);
/** 仅显示报文 time + latestpri，无其它文案 */
void display_m5_quote(const char *quote_time, const char *latestpri);
