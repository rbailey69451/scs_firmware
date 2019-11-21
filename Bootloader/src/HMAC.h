/*
 * HMAC.h
 *
 *  Created on: Aug 15, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_HMAC_H_
#define SRC_HMAC_H_


void hmac_init(unsigned char *key, int keyLength);
void hmac_addData(unsigned char *data, int dataLength);
void hmac_finished(unsigned char *HMAC_out);


#endif /* SRC_HMAC_H_ */
