/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar. */
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <mender/f1-records.h>
#define K_FOREVER -1
static int f1_nvs_owner_lock,mender_storage_nvs_handle,depth,calls,read_result,write_result;
static bool f1_nvs_mounted;
static unsigned observed_key;
static size_t observed_length;
static int k_mutex_lock(int *p,int timeout)
{assert(p==&f1_nvs_owner_lock && timeout==K_FOREVER && !depth);++depth;return 0;}
static void k_mutex_unlock(int *p){assert(p==&f1_nvs_owner_lock && depth==1);--depth;}
static int nvs_read(int *p,unsigned key,void *out,size_t n)
{assert(p==&mender_storage_nvs_handle && depth==1);++calls;observed_key=key;observed_length=n;memset(out,0x55,n);return read_result;}
static int nvs_write(int *p,unsigned key,const void *data,size_t n)
{assert(p==&mender_storage_nvs_handle && depth==1 && data);++calls;observed_key=key;observed_length=n;return write_result;}
#include "../../src/platform/storage/zephyr/nvs/f1-records.inc"
static bool zero(const uint8_t *p,size_t n){while(n--)if(*p++)return false;return true;}
int main(void)
{
    uint8_t data[MENDER_F1_BOARD_RECORD_MAX];memset(data,0xa5,sizeof(data));
    assert(mender_storage_f1_board_read(0,data,sizeof(data))==-ENODEV);
    assert(zero(data,sizeof(data)) && !calls && !depth);
    assert(mender_storage_f1_board_write(0,data,sizeof(data))==-ENODEV && !calls);
    f1_nvs_mounted=true;read_result=144;write_result=144;
    for(unsigned i=0;i<MENDER_F1_BOARD_KEYS;i++) {
        assert(mender_storage_f1_board_read(i,data,144)==144);
        assert(observed_key==0xf200+i && observed_length==144 && !depth);
        assert(mender_storage_f1_board_write(i,data,144)==0);
        assert(observed_key==0xf200+i && observed_length==144 && !depth);
    }
    int saved_calls=calls;
    assert(mender_storage_f1_board_read(128,data,144)==-EINVAL);
    assert(mender_storage_f1_board_write(128,data,144)==-EINVAL);
    assert(mender_storage_f1_board_read(0,NULL,144)==-EINVAL);
    assert(mender_storage_f1_board_write(0,NULL,144)==-EINVAL);
    assert(mender_storage_f1_board_read(0,data,0)==-EINVAL);
    assert(mender_storage_f1_board_write(0,data,0)==-EINVAL);
    assert(mender_storage_f1_board_read(0,data,1025)==-EINVAL);
    assert(mender_storage_f1_board_write(0,data,1025)==-EINVAL);
    assert(calls==saved_calls);
    int failures[]={-ENOENT,-EIO,-ENOSPC};
    for(unsigned i=0;i<sizeof(failures)/sizeof(failures[0]);i++) {
        read_result=write_result=failures[i];memset(data,0xa5,sizeof(data));
        assert(mender_storage_f1_board_read(5,data,sizeof(data))==failures[i]);
        assert(zero(data,sizeof(data)) && !depth);
        assert(mender_storage_f1_board_write(5,data,144)==failures[i] && !depth);
    }
    read_result=1025;assert(mender_storage_f1_board_read(1,data,1024)==-EOVERFLOW);
    assert(zero(data,sizeof(data)));
    read_result=0;assert(mender_storage_f1_board_read(1,data,1024)==-EBADMSG);
    write_result=0;assert(!mender_storage_f1_board_write(1,data,144));
    write_result=143;assert(mender_storage_f1_board_write(1,data,144)==-EIO);
    puts("PASS existing-owner F1 namespace: all128 keys, bounds, locking, unavailable owner, unknown/oversized records, exhaustion and uncertain writes");
    return 0;
}
