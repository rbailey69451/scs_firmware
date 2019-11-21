/*
 * HMAC.c
 *
 *  Created on: Aug 15, 2019
 *      Author: jcrannell-ash
 */

#include <stdint.h>
#include <string.h>
#include "MD5.h"



#define KEY_SIZE 64

/* This could become a struct. But for now
 * we can only handle a single HMAC at a time
 */
uint8_t paddedKey[KEY_SIZE];
MD5_CTX ctx;
uint8_t buf[MD5_BLOCK_SIZE];
uint8_t o_key_pad[KEY_SIZE];
uint8_t i_key_pad[KEY_SIZE];

void hmac_init(unsigned char *key, int keyLength)
{
	/* If the keyLength is too large we need
	 * to hash it to make it fit within the
	 * KEY_SIZE size.
	 */
	if(keyLength > KEY_SIZE)
	{
		md5_init(&ctx);
		md5_update(&ctx, key, keyLength);
		md5_final(&ctx, buf);
		memcpy(key,buf,MD5_BLOCK_SIZE);
		keyLength = MD5_BLOCK_SIZE;
	}

	memset(paddedKey, 0, KEY_SIZE);
	memcpy(paddedKey, key, keyLength);

	for(int i=0; i< KEY_SIZE;i++)
	{
		o_key_pad[i] = paddedKey[i] ^ 0x5c;
		i_key_pad[i] = paddedKey[i] ^ 0x36;
	}

	md5_init(&ctx);
	md5_update(&ctx, i_key_pad, KEY_SIZE);
}


void hmac_addData(unsigned char *data, int dataLength)
{
	md5_update(&ctx, data, dataLength);
}

void hmac_finished(unsigned char *HMAC_out)
{
	md5_final(&ctx, buf);

	/*Outter Key */
	md5_init(&ctx);
	md5_update(&ctx, o_key_pad, KEY_SIZE);
	md5_update(&ctx, buf, MD5_BLOCK_SIZE);
	md5_final(&ctx, buf);


	memcpy(HMAC_out, buf, MD5_BLOCK_SIZE);
}
