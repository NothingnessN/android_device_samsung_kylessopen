/*
 * Copyright (c) 2013, Rudolf Tammekivi.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <cutils/properties.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <private/android_filesystem_config.h>

#include "oncrpc.h"
#include "nv.h"

#define MAC_SIZE 6
#define MAC_STRING_SIZE 18
#define BT_MAC_PATH_PROPERTY "ro.bt.bdaddr_path"

static void start_rpc_client(bool enable);
static bool is_modem_available(void);

static void handle_bt_mac(void);
static bool get_bt_mac(unsigned char *buffer);

int main()
{
	start_rpc_client(true);

	if (!is_modem_available()) {
		printf("Modem is not available\n");
		goto exit;
	}

	handle_bt_mac();

exit:
	start_rpc_client(false);
	return 0;
}

static bool is_modem_available(void)
{
	return nv_null() ? true : false;
}

static void start_rpc_client(bool enable)
{
	if (enable) {
		oncrpc_init();
		oncrpc_task_start();
	} else {
		oncrpc_task_stop();
		oncrpc_deinit();
	}
}

static void handle_bt_mac(void)
{
	unsigned char btmac[MAC_SIZE];
	char bt_path_property[PROPERTY_VALUE_MAX];
	char bt_mac_address[MAC_STRING_SIZE];
	int fd;
	ssize_t count;

	/* Bluetooth MAC address is stored in a file. If the file path is set,
	 * write the MAC address. */
	if (property_get(BT_MAC_PATH_PROPERTY, bt_path_property, NULL)) {
		/* Set same chmod permissions as bt_config.xml */
		fd = open(bt_path_property, O_RDWR | O_CREAT,
			S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
		if (fd < 0) {
			printf("Failed to open %s\n", bt_path_property);
			return;
		}

		/* In case there is something written, return. */
		count = read(fd, bt_mac_address, MAC_STRING_SIZE);
		if (count != 0) {
			printf(count > 0 ? "MAC address already set\n" :
				"Failed to read MAC address file\n");
			close(fd);
			return;
		}

		if (!get_bt_mac(btmac)) {
			close(fd);
			return;
		}

		snprintf(bt_mac_address, MAC_STRING_SIZE,
			"%.2X:%.2X:%.2X:%.2X:%.2X:%.2X",
			btmac[0], btmac[1], btmac[2],
			btmac[3], btmac[4], btmac[5]);
		if (write(fd, bt_mac_address, MAC_STRING_SIZE) != MAC_STRING_SIZE) {
			printf("Failed to write MAC address file\n");
			/* Leave an empty file so the next invocation can retry. */
			ftruncate(fd, 0);
			close(fd);
			return;
		}

		/* Set same chown permissions as bt_config.xml */
		fchown(fd, AID_BLUETOOTH, AID_NET_BT_STACK);

		close(fd);
	}
}

static bool get_bt_mac(unsigned char *buffer)
{
	nv_item_type nv_item = { { 0 } };
	int i;
	bool nonzero = false;

	/* Read the BT MAC NV Item */
	if (nv_cmd_remote(NV_READ_F, NV_BT_MAC_ADDRESS_I, &nv_item) != NV_DONE_S) {
		printf("Failed to read Bluetooth address from modem NV\n");
		return false;
	}

	/* Convert endianness (reverse the order). */
	for (i = 0; i < MAC_SIZE; i++)
		buffer[(MAC_SIZE - 1) - i] = nv_item.mac_address[i];
	for (i = 0; i < MAC_SIZE; i++)
		nonzero |= buffer[i] != 0;
	if (!nonzero || (buffer[0] & 1)) {
		printf("Invalid Bluetooth address from modem NV\n");
		return false;
	}
	return true;
}
